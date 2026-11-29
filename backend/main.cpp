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
#include <utility>
#include <vector>

enum class Type { Integer, String, Boolean };
struct Value { std::string code; Type type; };
struct Slot { Type type; int offset; };
struct FfiFunction { std::vector<Type> params; std::string library; };
class Unsupported : public std::runtime_error { public: using std::runtime_error::runtime_error; };
using FfiMap = std::map<std::string, FfiFunction>;

static bool identifier(const std::string& value) {
    if (value.empty() || !(std::isalpha(static_cast<unsigned char>(value[0])) || value[0] == '_')) return false;
    for (unsigned char ch : value) if (!(std::isalnum(ch) || ch == '_')) return false;
    return true;
}
static bool label_name(const std::string& value) {
    if (value.size() < 2 || value[0] != 'L') return false;
    for (std::size_t i = 1; i < value.size(); ++i) if (!std::isdigit(static_cast<unsigned char>(value[i]))) return false;
    return true;
}
static std::string c_asm_symbol(const std::string& name) {
#if defined(__APPLE__)
    return "_" + name; // Mach-O external symbols use a leading underscore.
#else
    return name;
#endif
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
static Type ffi_type(const std::string& value) {
    if (value == "i64") return Type::Integer;
    if (value == "cstr") return Type::String;
    throw std::runtime_error("неподдерживаемый тип в FFI_DECL: " + value);
}
static FfiMap read_ffi_declarations(const std::vector<std::string>& lines) {
    FfiMap functions;
    for (const auto& line : lines) {
        const auto fields = split(line, '\t');
        if (fields.empty() || fields[0] != "FFI_DECL") continue;
        if ((fields.size() != 3 && fields.size() != 4) || !identifier(fields[1])) throw std::runtime_error("повреждённый FFI_DECL в IR");
        FfiFunction function;
        if (fields[2] != "-") {
            for (const auto& item : split(fields[2], ',')) function.params.push_back(ffi_type(item));
        }
        if (fields.size() == 4 && fields[3] != "-") function.library = decode_hex(fields[3]);
        if (function.params.size() > 6) throw std::runtime_error("FFI поддерживает максимум шесть аргументов");
        if (!functions.emplace(fields[1], std::move(function)).second) throw std::runtime_error("повторное FFI имя в IR: " + fields[1]);
    }
    return functions;
}
static std::pair<std::string, std::size_t> parse_call(const std::string& token) {
    const auto colon = token.rfind(':');
    if (colon == std::string::npos) throw std::runtime_error("неверный CALL в IR: " + token);
    const std::string name = token.substr(0, colon);
    if (!identifier(name)) throw std::runtime_error("неверное имя CALL в IR: " + name);
    std::size_t used = 0;
    const auto count = std::stoull(token.substr(colon + 1), &used);
    if (used != token.size() - colon - 1 || count > 6) throw std::runtime_error("неверное число аргументов в CALL: " + token);
    return {name, static_cast<std::size_t>(count)};
}
static Value pop_value(std::vector<Value>& values, const std::string& what) {
    if (values.empty()) throw std::runtime_error("неполное выражение в IR: " + what);
    Value result = values.back();
    values.pop_back();
    return result;
}
static Value expression(const std::string& postfix, const std::map<std::string, Type>& variables, const FfiMap& ffi,
                        const std::map<std::string, std::string>& ffi_c_names) {
    std::istringstream input(postfix);
    std::string token;
    std::vector<Value> values;
    while (input >> token) {
        if (token.size() > 1 && token[0] == 'N') {
            std::size_t used = 0;
            std::stoll(token.substr(1), &used);
            if (used != token.size() - 1) throw std::runtime_error("неверное целое в IR: " + token);
            values.push_back({"((int64_t)" + token.substr(1) + ")", Type::Integer});
        } else if (token == "Btrue" || token == "Bfalse") {
            values.push_back({token == "Btrue" ? "true" : "false", Type::Boolean});
        } else if (!token.empty() && token[0] == 'S') {
            values.push_back({c_string(decode_hex(token.substr(1))), Type::String});
        } else if (token.size() > 1 && token[0] == 'V') {
            const std::string name = token.substr(1);
            auto found = variables.find(name);
            if (!identifier(name) || found == variables.end()) throw std::runtime_error("неизвестная переменная в IR: " + name);
            values.push_back({name, found->second});
        } else if (token.size() > 1 && token[0] == 'C') {
            auto [name, count] = parse_call(token.substr(1));
            auto function = ffi.find(name);
            if (function == ffi.end()) throw std::runtime_error("необъявленная внешняя функция в IR: " + name);
            if (count != function->second.params.size() || values.size() < count) throw std::runtime_error("неверное число аргументов для " + name);
            std::vector<Value> args(count);
            for (std::size_t i = count; i > 0; --i) args[i - 1] = pop_value(values, name);
            auto c_name = ffi_c_names.find(name);
            if (c_name == ffi_c_names.end()) throw std::runtime_error("неизвестная C-обёртка FFI: " + name);
            std::ostringstream call;
            call << c_name->second << '(';
            for (std::size_t i = 0; i < count; ++i) {
                if (args[i].type != function->second.params[i]) throw std::runtime_error("тип аргумента не соответствует FFI-сигнатуре " + name);
                if (i) call << ", ";
                call << args[i].code;
            }
            call << ')';
            values.push_back({call.str(), Type::Integer});
        } else if (token == "UNARY_NEG" || token == "LOGICAL_NOT") {
            Value value = pop_value(values, "унарный оператор");
            const Type expected = token == "UNARY_NEG" ? Type::Integer : Type::Boolean;
            if (value.type != expected) throw std::runtime_error("неверный тип унарного оператора " + token);
            values.push_back({std::string("(") + (token == "UNARY_NEG" ? "-" : "!") + value.code + ")", expected});
        } else if (token == "+" || token == "-" || token == "*" || token == "/" || token == "==" || token == "!=" || token == "<" || token == "<=" || token == ">" || token == ">=" || token == "&&" || token == "||") {
            Value right = pop_value(values, token);
            Value left = pop_value(values, token);
            if (token == "&&" || token == "||") {
                if (left.type != Type::Boolean || right.type != Type::Boolean) throw std::runtime_error("логический оператор требует bool");
                values.push_back({"(" + left.code + " " + token + " " + right.code + ")", Type::Boolean});
            } else if (token == "+" || token == "-" || token == "*" || token == "/") {
                if (left.type != Type::Integer || right.type != Type::Integer) throw std::runtime_error("арифметика поддерживает только целые числа");
                values.push_back({"(" + left.code + " " + token + " " + right.code + ")", Type::Integer});
            } else {
                if (left.type != right.type) throw std::runtime_error("оператор сравнения получил разные типы");
                if ((token == "<" || token == "<=" || token == ">" || token == ">=") && left.type != Type::Integer)
                    throw std::runtime_error("упорядоченное сравнение поддерживает только целые числа");
                std::string compare;
                if (left.type == Type::String) {
                    if (token != "==" && token != "!=") throw std::runtime_error("строки можно сравнивать только через == и !=");
                    compare = "(strcmp(" + left.code + ", " + right.code + ") " + (token == "==" ? "== 0)" : "!= 0)");
                } else compare = "(" + left.code + " " + token + " " + right.code + ")";
                values.push_back({std::move(compare), Type::Boolean});
            }
        } else {
            throw std::runtime_error("неизвестный токен в IR: " + token);
        }
    }
    if (values.size() != 1) throw std::runtime_error("некорректное выражение в IR");
    return values.back();
}

#if defined(__x86_64__) && defined(__linux__)
static void emit_aligned_call(std::ostringstream& code, const std::string& symbol, std::size_t remaining_stack_values) {
    const bool align = (remaining_stack_values % 2) != 0;
    if (align) code << "    subq $8, %rsp\n";
    code << "    call " << symbol << "@PLT\n";
    if (align) code << "    addq $8, %rsp\n";
}
static Type assembly_expression(const std::string& postfix, const std::map<std::string, Slot>& variables,
                                const FfiMap& ffi, std::ostringstream& code, std::vector<std::string>& strings) {
    static const char* argument_registers[] = {"%rdi", "%rsi", "%rdx", "%rcx", "%r8", "%r9"};
    std::istringstream input(postfix);
    std::string token;
    std::vector<Type> stack;
    while (input >> token) {
        if (token.size() > 1 && token[0] == 'N') {
            std::size_t used = 0;
            const long long number = std::stoll(token.substr(1), &used);
            if (used != token.size() - 1) throw std::runtime_error("неверное целое в IR: " + token);
            code << "    movabsq $" << number << ", %rax\n    pushq %rax\n";
            stack.push_back(Type::Integer);
        } else if (token == "Btrue" || token == "Bfalse") {
            code << "    movq $" << (token == "Btrue" ? 1 : 0) << ", %rax\n    pushq %rax\n";
            stack.push_back(Type::Boolean);
        } else if (!token.empty() && token[0] == 'S') {
            const std::string value = decode_hex(token.substr(1));
            const std::size_t index = strings.size();
            strings.push_back(value);
            code << "    leaq .LCplus_" << index << "(%rip), %rax\n    pushq %rax\n";
            stack.push_back(Type::String);
        } else if (token.size() > 1 && token[0] == 'V') {
            auto found = variables.find(token.substr(1));
            if (!identifier(token.substr(1)) || found == variables.end()) throw std::runtime_error("неизвестная переменная в IR: " + token.substr(1));
            code << "    movq " << found->second.offset << "(%rbp), %rax\n    pushq %rax\n";
            stack.push_back(found->second.type);
        } else if (token.size() > 1 && token[0] == 'C') {
            auto [name, count] = parse_call(token.substr(1));
            auto function = ffi.find(name);
            if (function == ffi.end()) throw std::runtime_error("необъявленная внешняя функция в IR: " + name);
            if (count != function->second.params.size() || stack.size() < count) throw std::runtime_error("неверное число аргументов для " + name);
            const std::size_t remaining = stack.size() - count;
            for (std::size_t i = count; i > 0; --i) {
                if (stack[remaining + i - 1] != function->second.params[i - 1]) throw std::runtime_error("тип аргумента не соответствует FFI-сигнатуре " + name);
                code << "    popq " << argument_registers[i - 1] << "\n";
            }
            stack.resize(remaining);
            emit_aligned_call(code, name, remaining);
            code << "    pushq %rax\n";
            stack.push_back(Type::Integer);
        } else if (token == "UNARY_NEG" || token == "LOGICAL_NOT") {
            if (stack.empty()) throw std::runtime_error("неполное унарное выражение в IR");
            const Type expected = token == "UNARY_NEG" ? Type::Integer : Type::Boolean;
            if (stack.back() != expected) throw std::runtime_error("неверный тип унарного оператора " + token);
            code << "    popq %rax\n" << (token == "UNARY_NEG" ? "    negq %rax\n" : "    xorq $1, %rax\n") << "    pushq %rax\n";
        } else if (token == "+" || token == "-" || token == "*" || token == "/") {
            if (stack.size() < 2) throw std::runtime_error("неполное арифметическое выражение в IR");
            const Type right = stack.back(); stack.pop_back();
            const Type left = stack.back(); stack.pop_back();
            if (left != Type::Integer || right != Type::Integer) throw std::runtime_error("арифметика поддерживает только целые числа");
            code << "    popq %rcx\n    popq %rax\n";
            if (token == "+") code << "    addq %rcx, %rax\n";
            else if (token == "-") code << "    subq %rcx, %rax\n";
            else if (token == "*") code << "    imulq %rcx, %rax\n";
            else code << "    cqto\n    idivq %rcx\n";
            code << "    pushq %rax\n";
            stack.push_back(Type::Integer);
        } else if (token == "==" || token == "!=" || token == "<" || token == "<=" || token == ">" || token == ">=" || token == "&&" || token == "||") {
            if (stack.size() < 2) throw std::runtime_error("неполное сравнение в IR");
            const Type right = stack.back(); stack.pop_back();
            const Type left = stack.back(); stack.pop_back();
            if (token == "&&" || token == "||") {
                if (left != Type::Boolean || right != Type::Boolean) throw std::runtime_error("логический оператор требует bool");
                code << "    popq %rcx\n    popq %rax\n    " << (token == "&&" ? "andq" : "orq") << " %rcx, %rax\n    andq $1, %rax\n    pushq %rax\n";
            } else if (left != right || ((token == "<" || token == "<=" || token == ">" || token == ">=") && left != Type::Integer)) {
                throw std::runtime_error("неподдерживаемые типы для сравнения " + token);
            } else if (left == Type::String) {
                if (token != "==" && token != "!=") throw std::runtime_error("строки можно сравнивать только через == и !=");
                code << "    popq %rsi\n    popq %rdi\n";
                emit_aligned_call(code, "strcmp", stack.size());
                code << "    testq %rax, %rax\n    " << (token == "==" ? "sete" : "setne") << " %al\n    movzbq %al, %rax\n    pushq %rax\n";
            } else {
                const char* condition = token == "==" ? "sete" : token == "!=" ? "setne" : token == "<" ? "setl" : token == "<=" ? "setle" : token == ">" ? "setg" : "setge";
                code << "    popq %rcx\n    popq %rax\n    cmpq %rcx, %rax\n    " << condition << " %al\n    movzbq %al, %rax\n    pushq %rax\n";
            }
            stack.push_back(Type::Boolean);
        } else {
            throw std::runtime_error("неизвестный токен в IR: " + token);
        }
    }
    if (stack.size() != 1) throw std::runtime_error("некорректное выражение в IR");
    return stack.back();
}
#endif

static void compile_singularity(const char* ir_path, const char* output_path) {
#if !defined(__x86_64__) || !defined(__linux__)
    (void)ir_path; (void)output_path;
    throw Unsupported("Singularity native codegen пока поддерживает только Linux x86-64");
#else
    std::ifstream input(ir_path);
    if (!input) throw std::runtime_error("не удалось открыть IR-файл");
    std::string line;
    if (!std::getline(input, line) || line != "CPLUS_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");
    std::vector<std::string> lines;
    while (std::getline(input, line)) if (!line.empty()) lines.push_back(line);
    const FfiMap ffi = read_ffi_declarations(lines);
    for (const auto& [name, function] : ffi) {
        if (!function.library.empty()) throw Unsupported("загрузка FFI из пользовательских библиотек выполняется через C fallback: " + name);
    }

    std::map<std::string, Slot> variables;
    std::vector<std::vector<std::string>> scopes(1);
    std::vector<std::string> strings;
    std::ostringstream code;
    std::size_t line_number = 1;
    int next_slot = 0;
    for (const auto& current : lines) {
        ++line_number;
        const auto fields = split(current, '\t');
        if (fields.empty()) continue;
        if (fields[0] == "GAME" && fields.size() == 3) continue;
        if ((fields[0] == "MAIN_BEGIN" || fields[0] == "MAIN_END") && fields.size() == 1) continue;
        if (fields[0] == "FFI_DECL" && (fields.size() == 3 || fields.size() == 4)) continue;
        if (fields[0] == "TASK_BEGIN" || fields[0] == "TASK_END") throw Unsupported("spawn-задачи переключают сборку на C backend");
        if (fields[0] == "SCOPE_BEGIN" && fields.size() == 1) { scopes.emplace_back(); continue; }
        if (fields[0] == "SCOPE_END" && fields.size() == 1) {
            if (scopes.size() <= 1) throw std::runtime_error("SCOPE_END без SCOPE_BEGIN");
            for (const auto& name : scopes.back()) variables.erase(name);
            scopes.pop_back();
            continue;
        }
        if (fields[0] == "LABEL" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            code << fields[1] << ":\n";
        } else if (fields[0] == "JUMP" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            code << "    jmp " << fields[1] << "\n";
        } else if (fields[0] == "JUMP_IF_FALSE" && fields.size() == 3) {
            if (!label_name(fields[2])) throw std::runtime_error("неверная метка в IR: " + fields[2]);
            if (assembly_expression(fields[1], variables, ffi, code, strings) != Type::Boolean) throw std::runtime_error("условие перехода должно быть bool");
            code << "    popq %rax\n    testq %rax, %rax\n    je " << fields[2] << "\n";
        } else if (fields[0] == "RETURN" && fields.size() == 1) {
            code << "    xorl %eax, %eax\n    leave\n    ret\n";
        } else if ((fields[0] == "LET_I" || fields[0] == "LET_S" || fields[0] == "LET_B") && fields.size() == 3) {
            const std::string& name = fields[1];
            if (!identifier(name) || variables.count(name)) throw std::runtime_error("неверное или повторное имя переменной в IR: " + name);
            if (next_slot >= 32) throw Unsupported("Singularity native backend ограничен 32 слотами; переключаюсь на C backend");
            const Type expected = fields[0] == "LET_I" ? Type::Integer : fields[0] == "LET_S" ? Type::String : Type::Boolean;
            if (assembly_expression(fields[2], variables, ffi, code, strings) != expected) throw std::runtime_error("несовпадение типа переменной " + name);
            const int offset = -8 * (++next_slot);
            variables.emplace(name, Slot{expected, offset});
            scopes.back().push_back(name);
            code << "    popq %rax\n    movq %rax, " << offset << "(%rbp)\n";
        } else if ((fields[0] == "SET_I" || fields[0] == "SET_S" || fields[0] == "SET_B") && fields.size() == 3) {
            auto found = variables.find(fields[1]);
            if (found == variables.end() || !identifier(fields[1])) throw std::runtime_error("неизвестная переменная в IR: " + fields[1]);
            const Type expected = fields[0] == "SET_I" ? Type::Integer : fields[0] == "SET_S" ? Type::String : Type::Boolean;
            if (found->second.type != expected || assembly_expression(fields[2], variables, ffi, code, strings) != expected) throw std::runtime_error("тип присваивания не соответствует " + fields[1]);
            code << "    popq %rax\n    movq %rax, " << found->second.offset << "(%rbp)\n";
        } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_S" || fields[0] == "PRINT_B") && fields.size() == 2) {
            const Type expected = fields[0] == "PRINT_I" ? Type::Integer : fields[0] == "PRINT_S" ? Type::String : Type::Boolean;
            if (assembly_expression(fields[1], variables, ffi, code, strings) != expected) throw std::runtime_error("тип print не соответствует значению");
            code << "    popq %rdi\n    call " << (expected == Type::Integer ? "cp_print_i64" : expected == Type::String ? "cp_print_str" : "cp_print_bool") << "@PLT\n";
        } else {
            throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number) + ": " + current);
        }
    }
    if (scopes.size() != 1) throw std::runtime_error("незакрытая область видимости в IR");

    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("не удалось создать assembly-файл");
    output << ".section .rodata\n";
    for (std::size_t i = 0; i < strings.size(); ++i) {
        output << ".LCplus_" << i << ":\n    .byte ";
        for (unsigned char byte : strings[i]) output << static_cast<unsigned int>(byte) << ',';
        output << "0\n";
    }
    output << ".text\n.globl main\n.type main,@function\nmain:\n"
           << "    pushq %rbp\n    movq %rsp, %rbp\n    subq $256, %rsp\n"
           << code.str() << "    xorl %eax, %eax\n    leave\n    ret\n.size main, .-main\n"
           << ".section .note.GNU-stack,\"\",@progbits\n";
    if (!output) throw std::runtime_error("ошибка записи assembly-файла");
#endif
}

static int compile_c(const char* ir_path, const char* output_path) {
    std::ifstream input(ir_path);
    if (!input) throw std::runtime_error("не удалось открыть IR-файл");
    std::string line;
    if (!std::getline(input, line) || line != "CPLUS_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");
    std::vector<std::string> lines;
    while (std::getline(input, line)) if (!line.empty()) lines.push_back(line);
    const FfiMap ffi = read_ffi_declarations(lines);
    std::map<std::string, std::string> ffi_c_names;
    std::size_t ffi_index = 0;
    for (const auto& [name, function] : ffi) {
        (void)function;
        ffi_c_names.emplace(name, "cplus_ffi_" + std::to_string(ffi_index++));
    }

    std::map<std::string, Type> variables;
    std::vector<std::vector<std::string>> scopes(1);
    std::ostringstream main_body;
    std::ostringstream task_body;
    std::vector<std::string> task_bodies;
    int active_task = -1;
    bool saw_return = false;
    std::size_t line_number = 1;
    for (const auto& current : lines) {
        ++line_number;
        const auto fields = split(current, '\t');
        if (fields.empty()) continue;
        if (fields[0] == "GAME" && fields.size() == 3) continue;
        if ((fields[0] == "MAIN_BEGIN" || fields[0] == "MAIN_END") && fields.size() == 1) continue;
        if (fields[0] == "FFI_DECL" && (fields.size() == 3 || fields.size() == 4)) continue;
        if (fields[0] == "TASK_BEGIN" && fields.size() == 2) {
            if (active_task != -1 || fields[1] != std::to_string(task_bodies.size())) throw std::runtime_error("неверный TASK_BEGIN в IR");
            active_task = static_cast<int>(task_bodies.size());
            task_bodies.emplace_back();
            main_body << "    if (cp_spawn(&cplus_task_" << active_task << ", cplus_worker_" << active_task << ") != 0) { cplus_exit_code = 1; goto cplus_join; }\n";
            task_body.str(""); task_body.clear();
        } else if (fields[0] == "TASK_END" && fields.size() == 2) {
            if (active_task < 0 || fields[1] != std::to_string(active_task)) throw std::runtime_error("неверный TASK_END в IR");
            task_bodies[static_cast<std::size_t>(active_task)] = task_body.str();
            active_task = -1;
        } else if (fields[0] == "SCOPE_BEGIN" && fields.size() == 1) {
            (active_task >= 0 ? task_body : main_body) << "    {\n";
            scopes.emplace_back();
        } else if (fields[0] == "SCOPE_END" && fields.size() == 1) {
            if (scopes.size() <= 1) throw std::runtime_error("SCOPE_END без SCOPE_BEGIN");
            (active_task >= 0 ? task_body : main_body) << "    }\n";
            for (const auto& name : scopes.back()) variables.erase(name);
            scopes.pop_back();
        } else if (fields[0] == "LABEL" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            (active_task >= 0 ? task_body : main_body) << fields[1] << ": ;\n";
        } else if (fields[0] == "JUMP" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            (active_task >= 0 ? task_body : main_body) << "    goto " << fields[1] << ";\n";
        } else if (fields[0] == "JUMP_IF_FALSE" && fields.size() == 3) {
            if (!label_name(fields[2])) throw std::runtime_error("неверная метка в IR: " + fields[2]);
            const std::map<std::string, Type> no_variables;
            Value condition = expression(fields[1], active_task >= 0 ? no_variables : variables, ffi, ffi_c_names);
            if (condition.type != Type::Boolean) throw std::runtime_error("условие перехода должно быть bool");
            (active_task >= 0 ? task_body : main_body) << "    if (!(" << condition.code << ")) goto " << fields[2] << ";\n";
        } else if (fields[0] == "RETURN" && fields.size() == 1) {
            if (active_task >= 0) throw std::runtime_error("return внутри фоновой задачи запрещён");
            saw_return = true;
            if (task_bodies.empty()) main_body << "    return 0;\n";
            else main_body << "    goto cplus_join;\n";
        } else if ((fields[0] == "LET_I" || fields[0] == "LET_S" || fields[0] == "LET_B") && fields.size() == 3) {
            if (active_task >= 0) throw std::runtime_error("локальные переменные в spawn пока запрещены");
            const std::string& name = fields[1];
            if (!identifier(name) || variables.count(name)) throw std::runtime_error("неверное или повторное имя переменной в IR: " + name);
            const Type expected = fields[0] == "LET_I" ? Type::Integer : fields[0] == "LET_S" ? Type::String : Type::Boolean;
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип значения не соответствует объявлению " + name);
            variables.emplace(name, expected);
            scopes.back().push_back(name);
            main_body << "    " << (expected == Type::Integer ? "int64_t " : expected == Type::String ? "const char *" : "bool ") << name << " = " << value.code << ";\n";
        } else if ((fields[0] == "SET_I" || fields[0] == "SET_S" || fields[0] == "SET_B") && fields.size() == 3) {
            if (active_task >= 0) throw std::runtime_error("присваивание в spawn пока запрещено");
            auto found = variables.find(fields[1]);
            if (found == variables.end() || !identifier(fields[1])) throw std::runtime_error("неизвестная переменная в IR: " + fields[1]);
            const Type expected = fields[0] == "SET_I" ? Type::Integer : fields[0] == "SET_S" ? Type::String : Type::Boolean;
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (found->second != expected || value.type != expected) throw std::runtime_error("тип присваивания не соответствует " + fields[1]);
            main_body << "    " << fields[1] << " = " << value.code << ";\n";
        } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_S" || fields[0] == "PRINT_B") && fields.size() == 2) {
            const Type expected = fields[0] == "PRINT_I" ? Type::Integer : fields[0] == "PRINT_S" ? Type::String : Type::Boolean;
            const std::map<std::string, Type> no_captures;
            Value value = expression(fields[1], active_task >= 0 ? no_captures : variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип print не соответствует значению");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(main_body);
            destination << "    " << (expected == Type::Integer ? "cp_print_i64(" : expected == Type::String ? "cp_print_str(" : "cp_print_bool(") << value.code << ");\n";
        } else {
            throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number) + ": " + current);
        }
    }
    if (active_task >= 0) throw std::runtime_error("для TASK_BEGIN не найден TASK_END");
    if (scopes.size() != 1) throw std::runtime_error("незакрытая область видимости в IR");
    if (saw_return && !task_bodies.empty()) throw std::runtime_error("return при наличии spawn-задач не поддерживается");

    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("не удалось создать C-файл");
    output << "#include <stdbool.h>\n#include <stdint.h>\n#include <string.h>\n#include \"cplus_runtime.h\"\n\n";
    for (const auto& [name, function] : ffi) {
        const std::string& alias = ffi_c_names.at(name);
        if (function.library.empty()) {
            output << "extern int64_t " << alias << '(';
            if (function.params.empty()) output << "void";
            for (std::size_t i = 0; i < function.params.size(); ++i) {
                if (i) output << ", ";
                output << (function.params[i] == Type::Integer ? "int64_t" : "const char *");
            }
            output << ") __asm__(\"" << c_asm_symbol(name) << "\");\n";
            continue;
        }
        output << "static int64_t " << alias << '(';
        if (function.params.empty()) output << "void";
        for (std::size_t i = 0; i < function.params.size(); ++i) {
            if (i) output << ", ";
            output << (function.params[i] == Type::Integer ? "int64_t" : "const char *") << " cplus_arg" << i;
        }
        output << ") {\n    void *cplus_symbol = cp_ffi_resolve(" << c_string(function.library) << ", " << c_string(name) << ");\n"
               << "    if (cplus_symbol == NULL) cp_ffi_abort();\n    typedef int64_t (*cplus_fn_type)(";
        if (function.params.empty()) output << "void";
        for (std::size_t i = 0; i < function.params.size(); ++i) {
            if (i) output << ", ";
            output << (function.params[i] == Type::Integer ? "int64_t" : "const char *");
        }
        output << ");\n    _Static_assert(sizeof(cplus_fn_type) == sizeof(cplus_symbol), \"C function/data pointer size mismatch\");\n"
               << "    cplus_fn_type cplus_fn;\n    memcpy(&cplus_fn, &cplus_symbol, sizeof(cplus_fn));\n    return cplus_fn(";
        for (std::size_t i = 0; i < function.params.size(); ++i) {
            if (i) output << ", ";
            output << "cplus_arg" << i;
        }
        output << ");\n}\n";
    }
    if (!ffi.empty()) output << '\n';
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
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Использование: cplus-backend --singularity <input.ir> <output.s> | --c <input.ir> <output.c>\n";
        return 2;
    }
    const std::string mode = argv[1];
    if (mode == "--singularity") {
        try { compile_singularity(argv[2], argv[3]); return 0; }
        catch (const Unsupported& error) { std::cerr << "Singularity backend: " << error.what() << '\n'; return 2; }
        catch (const std::exception& error) { std::cerr << "Singularity backend error: " << error.what() << '\n'; return 1; }
    }
    if (mode != "--c") { std::cerr << "Неизвестный backend mode: " << mode << '\n'; return 2; }
    try { return compile_c(argv[2], argv[3]); }
    catch (const std::exception& error) { std::cerr << "C backend: " << error.what() << '\n'; return 1; }
}
