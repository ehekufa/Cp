#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <vector>

enum class Type { Integer, String };
struct Value { std::string code; Type type; };

static bool identifier(const std::string& value) {
    if (value.empty() || !(std::isalpha(static_cast<unsigned char>(value[0])) || value[0] == '_')) return false;
    for (unsigned char ch : value) if (!(std::isalnum(ch) || ch == '_')) return false;
    return true;
}
static std::vector<std::string> split(const std::string& value, char separator) {
    std::vector<std::string> fields;
    std::stringstream stream(value);
    std::string field;
    while (std::getline(stream, field, separator)) fields.push_back(field);
    return fields;
}
static std::string c_string(const std::string& bytes) {
    std::ostringstream out;
    out << '"';
    for (unsigned char ch : bytes) {
        if (ch >= 32 && ch <= 126 && ch != '"' && ch != '\\') out << static_cast<char>(ch);
        else if (ch == '"') out << "\\\"";
        else if (ch == '\\') out << "\\\\";
        else out << '\\' << std::oct << std::setw(3) << std::setfill('0') << static_cast<unsigned int>(ch) << std::dec;
    }
    out << '"';
    return out.str();
}
static std::string decode_hex(const std::string& hex) {
    if (hex.size() % 2 != 0) throw std::runtime_error("нечётная длина hex-строки в IR");
    std::string bytes;
    for (std::size_t i = 0; i < hex.size(); i += 2) {
        if (!std::isxdigit(static_cast<unsigned char>(hex[i])) || !std::isxdigit(static_cast<unsigned char>(hex[i + 1])))
            throw std::runtime_error("неверная hex-строка в IR");
        bytes.push_back(static_cast<char>(std::stoi(hex.substr(i, 2), nullptr, 16)));
    }
    return bytes;
}
static Value expression(const std::string& postfix, const std::map<std::string, Type>& variables) {
    std::istringstream input(postfix);
    std::string token;
    std::stack<Value> values;
    while (input >> token) {
        if (token.size() > 1 && token[0] == 'N') {
            for (std::size_t i = 1; i < token.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(token[i]))) throw std::runtime_error("неверное целое в IR");
            values.push({token.substr(1), Type::Integer});
        } else if (!token.empty() && token[0] == 'S') {
            values.push({c_string(decode_hex(token.substr(1))), Type::String});
        } else if (token.size() > 1 && token[0] == 'V') {
            const std::string name = token.substr(1);
            auto found = variables.find(name);
            if (!identifier(name) || found == variables.end()) throw std::runtime_error("неизвестная переменная в IR: " + name);
            values.push({name, found->second});
        } else if (token == "+" || token == "-" || token == "*" || token == "/") {
            if (values.size() < 2) throw std::runtime_error("неполное арифметическое выражение в IR");
            Value right = values.top(); values.pop();
            Value left = values.top(); values.pop();
            if (left.type != Type::Integer || right.type != Type::Integer) throw std::runtime_error("арифметика поддерживает только целые числа");
            values.push({"(" + left.code + " " + token + " " + right.code + ")", Type::Integer});
        } else {
            throw std::runtime_error("неизвестный токен в IR: " + token);
        }
    }
    if (values.size() != 1) throw std::runtime_error("некорректное выражение в IR");
    return values.top();
}

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Использование: cplus-backend <input.ir> <output.c>\n";
        return 2;
    }
    try {
        std::ifstream input(argv[1]);
        if (!input) throw std::runtime_error("не удалось открыть IR-файл");
        std::string line;
        if (!std::getline(input, line) || line != "CPLUS_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");

        std::map<std::string, Type> variables;
        std::ostringstream main_body;
        std::ostringstream task_body;
        std::vector<std::string> task_bodies;
        int active_task = -1;
        bool saw_return = false;
        std::size_t line_number = 1;

        while (std::getline(input, line)) {
            ++line_number;
            if (line.empty()) continue;
            const auto fields = split(line, '\t');
            if (fields[0] == "TASK_BEGIN" && fields.size() == 2) {
                if (active_task != -1 || fields[1] != std::to_string(task_bodies.size())) throw std::runtime_error("неверный TASK_BEGIN в IR");
                active_task = static_cast<int>(task_bodies.size());
                task_bodies.emplace_back();
                main_body << "    if (cp_spawn(&cplus_task_" << active_task << ", cplus_worker_" << active_task
                          << ") != 0) { cplus_exit_code = 1; goto cplus_join; }\n";
                task_body.str(""); task_body.clear();
            } else if (fields[0] == "TASK_END" && fields.size() == 2) {
                if (active_task < 0 || fields[1] != std::to_string(active_task)) throw std::runtime_error("неверный TASK_END в IR");
                task_bodies[static_cast<std::size_t>(active_task)] = task_body.str();
                active_task = -1;
            } else if (fields[0] == "RETURN" && fields.size() == 1) {
                if (active_task >= 0) throw std::runtime_error("return внутри фоновой задачи запрещён");
                saw_return = true;
                if (task_bodies.empty()) main_body << "    return 0;\n";
                else main_body << "    goto cplus_join;\n";
            } else if ((fields[0] == "LET_I" || fields[0] == "LET_S") && fields.size() == 3) {
                if (active_task >= 0) throw std::runtime_error("локальные переменные в фоновой задаче пока запрещены");
                const std::string& name = fields[1];
                if (!identifier(name) || variables.count(name)) throw std::runtime_error("неверное или повторное имя переменной в IR: " + name);
                const Type expected = fields[0] == "LET_I" ? Type::Integer : Type::String;
                Value value = expression(fields[2], variables);
                if (value.type != expected) throw std::runtime_error("тип значения не соответствует объявлению " + name);
                variables.emplace(name, expected);
                main_body << "    " << (expected == Type::Integer ? "int64_t " : "const char *") << name << " = " << value.code << ";\n";
            } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_S") && fields.size() == 2) {
                const Type expected = fields[0] == "PRINT_I" ? Type::Integer : Type::String;
                const std::map<std::string, Type> no_captures;
                Value value = expression(fields[1], active_task >= 0 ? no_captures : variables);
                if (value.type != expected) throw std::runtime_error("тип print не соответствует значению");
                std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(main_body);
                destination << (expected == Type::Integer ? "    cp_print_i64(" : "    cp_print_str(") << value.code << ");\n";
            } else {
                throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number));
            }
        }
        if (active_task >= 0) throw std::runtime_error("для TASK_BEGIN не найден TASK_END");
        if (saw_return && !task_bodies.empty()) throw std::runtime_error("return при наличии spawn-задач не поддерживается");

        std::ofstream output(argv[2]);
        if (!output) throw std::runtime_error("не удалось создать C-файл");
        output << "#include <stdint.h>\n#include \"cplus_runtime.h\"\n\n";
        for (std::size_t i = 0; i < task_bodies.size(); ++i) {
            output << "static void *cplus_worker_" << i << "(void *arg) {\n    (void)arg;\n";
            output << task_bodies[i] << "    return NULL;\n}\n\n";
        }
        output << "int main(void) {\n";
        for (std::size_t i = 0; i < task_bodies.size(); ++i) output << "    cp_task cplus_task_" << i << " = {0};\n";
        if (!task_bodies.empty()) output << "    int cplus_exit_code = 0;\n";
        output << main_body.str();
        if (!task_bodies.empty()) {
            output << "cplus_join: ;\n";
            for (std::size_t i = 0; i < task_bodies.size(); ++i)
                output << "    if (cp_await(&cplus_task_" << i << ") != 0) cplus_exit_code = 1;\n";
            output << "    return cplus_exit_code;\n";
        } else if (!saw_return) {
            output << "    return 0;\n";
        }
        output << "}\n";
        if (!output) throw std::runtime_error("ошибка записи C-кода");
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "C++ backend: " << error.what() << '\n';
        return 1;
    }
}
