#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

enum class Type { Integer, F64, String, Boolean, IntArray };
struct Value { std::string code; Type type; bool owns_array = false; };
struct Slot { Type type; int offset; };
struct CScope { std::vector<std::string> names; std::map<std::string, std::optional<Type>> previous; std::map<std::string, Type> declared_types; };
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
        } else if (token.size() == 17 && token[0] == 'D') {
            for (std::size_t i = 1; i < token.size(); ++i)
                if (!std::isxdigit(static_cast<unsigned char>(token[i]))) throw std::runtime_error("неверный f64 в IR: " + token);
            values.push_back({"cplus_f64_from_bits(UINT64_C(0x" + token.substr(1) + "))", Type::F64});
        } else if (token.size() > 1 && token[0] == 'A' && std::all_of(token.begin() + 1, token.end(), [](unsigned char ch) { return std::isdigit(ch); })) {
            std::size_t used = 0;
            const auto count = std::stoull(token.substr(1), &used);
            if (used != token.size() - 1 || count > 4096 || values.size() < count) throw std::runtime_error("недопустимый размер массива в IR");
            std::vector<Value> items(count);
            for (std::size_t i = static_cast<std::size_t>(count); i > 0; --i) {
                items[i - 1] = pop_value(values, "литерал массива");
                if (items[i - 1].type != Type::Integer) throw std::runtime_error("массивы C+ содержат только целые числа");
            }
            std::ostringstream literal;
            literal << "cp_array_literal(" << count << ", ";
            if (count == 0) literal << "NULL";
            else {
                literal << "(const int64_t[]){";
                for (std::size_t i = 0; i < items.size(); ++i) { if (i) literal << ", "; literal << items[i].code; }
                literal << '}';
            }
            literal << ')';
            values.push_back({literal.str(), Type::IntArray, true});
        } else if (token == "ALLOC_ARRAY") {
            Value length = pop_value(values, "alloc_array");
            if (length.type != Type::Integer) throw std::runtime_error("alloc_array ожидает целую длину");
            values.push_back({"cp_array_alloc(" + length.code + ")", Type::IntArray, true});
        } else if (token == "ARRAY_LEN") {
            Value array = pop_value(values, "array_len");
            if (array.type != Type::IntArray) throw std::runtime_error("array_len ожидает массив [i64]");
            values.push_back({"cp_array_len(" + array.code + ")", Type::Integer});
        } else if (token.size() > 2 && token.compare(0, 2, "IX") == 0) {
            Value index = pop_value(values, "индекс массива");
            const std::string name = token.substr(2);
            auto found = variables.find(name);
            if (index.type != Type::Integer || !identifier(name) || found == variables.end() || found->second != Type::IntArray)
                throw std::runtime_error("неверное обращение к массиву в IR: " + token);
            values.push_back({"cp_array_get(" + name + ", " + index.code + ")", Type::Integer});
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
            if (values.size() < count) throw std::runtime_error("неверное число аргументов для " + name);
            std::vector<Value> args(count);
            for (std::size_t i = count; i > 0; --i) args[i - 1] = pop_value(values, name);
            const std::map<std::string, std::pair<std::size_t, Type>> unary_f64 = {
                {"sin", {1, Type::F64}}, {"cos", {1, Type::F64}}, {"sqrt", {1, Type::F64}}, {"abs_f64", {1, Type::F64}},
                {"atan2", {2, Type::F64}}, {"rand", {0, Type::F64}}, {"now_ms", {0, Type::Integer}},
                {"elapsed_ms", {1, Type::Integer}}, {"delta_seconds", {1, Type::F64}},
            };
            auto builtin = unary_f64.find(name);
            if (builtin != unary_f64.end()) {
                if (count != builtin->second.first) throw std::runtime_error("неверное число аргументов для " + name);
                const Type argument_type = (name == "elapsed_ms" || name == "delta_seconds") ? Type::Integer : Type::F64;
                for (const auto& arg : args)
                    if (arg.type != argument_type) throw std::runtime_error("тип аргумента не соответствует встроенной функции " + name);
                std::string function_name;
                if (name == "sin" || name == "cos" || name == "sqrt") function_name = name;
                else if (name == "abs_f64") function_name = "fabs";
                else if (name == "atan2") function_name = "atan2";
                else if (name == "rand") function_name = "cp_random_f64";
                else if (name == "now_ms") function_name = "cp_now_ms";
                else if (name == "elapsed_ms") function_name = "cp_elapsed_ms";
                else function_name = "cp_delta_seconds";
                std::ostringstream call;
                call << function_name << '(';
                for (std::size_t i = 0; i < count; ++i) { if (i) call << ", "; call << args[i].code; }
                call << ')';
                values.push_back({call.str(), builtin->second.second});
            } else {
                auto function = ffi.find(name);
                if (function == ffi.end()) throw std::runtime_error("необъявленная внешняя функция в IR: " + name);
                if (count != function->second.params.size()) throw std::runtime_error("неверное число аргументов для " + name);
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
            }
        } else if (token == "UNARY_NEG" || token == "LOGICAL_NOT") {
            Value value = pop_value(values, "унарный оператор");
            const Type expected = token == "UNARY_NEG" ? value.type : Type::Boolean;
            if ((token == "UNARY_NEG" && value.type != Type::Integer && value.type != Type::F64) ||
                (token == "LOGICAL_NOT" && value.type != Type::Boolean))
                throw std::runtime_error("неверный тип унарного оператора " + token);
            values.push_back({std::string("(") + (token == "UNARY_NEG" ? "-" : "!") + value.code + ")", expected});
        } else if (token == "+" || token == "-" || token == "*" || token == "/" || token == "==" || token == "!=" || token == "<" || token == "<=" || token == ">" || token == ">=" || token == "&&" || token == "||") {
            Value right = pop_value(values, token);
            Value left = pop_value(values, token);
            if (token == "&&" || token == "||") {
                if (left.type != Type::Boolean || right.type != Type::Boolean) throw std::runtime_error("логический оператор требует bool");
                values.push_back({"(" + left.code + " " + token + " " + right.code + ")", Type::Boolean});
            } else if (token == "+" || token == "-" || token == "*" || token == "/") {
                if (left.type != right.type || (left.type != Type::Integer && left.type != Type::F64))
                    throw std::runtime_error("арифметика требует два значения одного числового типа");
                values.push_back({"(" + left.code + " " + token + " " + right.code + ")", left.type});
            } else {
                if (left.type != right.type) throw std::runtime_error("оператор сравнения получил разные типы");
                if ((token == "<" || token == "<=" || token == ">" || token == ">=") &&
                    left.type != Type::Integer && left.type != Type::F64)
                    throw std::runtime_error("упорядоченное сравнение требует числовые значения");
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

struct CFunctionIR { std::vector<std::string> params; std::vector<std::string> body; };

static std::vector<std::string> inline_c_function_calls(const std::vector<std::string>& input,
        const std::map<std::string, CFunctionIR>& functions, std::vector<std::string>& active,
        std::size_t& next_label, std::size_t& next_temp, std::set<std::string>& reserved_names) {
    std::vector<std::string> output;
    for (const auto& line : input) {
        const auto fields = split(line, '\t');
        if (fields.empty()) continue;
        bool returns_value = false;
        std::string return_opcode;
        std::string function_name;
        std::string return_target;
        std::size_t first_arg = 0;
        if (fields[0] == "CALL" && fields.size() >= 2) {
            function_name = fields[1];
            first_arg = 2;
        } else if (fields[0].rfind("CALL_RET_", 0) == 0 && fields.size() >= 3) {
            returns_value = true;
            return_opcode = fields[0].substr(std::string("CALL_RET_").size());
            function_name = fields[1];
            return_target = fields[2];
            first_arg = 3;
        } else {
            output.push_back(line);
            continue;
        }
        if (!identifier(function_name)) throw std::runtime_error("неверное имя функции в IR: " + function_name);
        auto found = functions.find(function_name);
        if (found == functions.end()) throw std::runtime_error("неизвестная функция в IR: " + function_name);
        if (active.size() >= 64) throw std::runtime_error("глубина вызовов функций превышает 64");
        if (std::find(active.begin(), active.end(), function_name) != active.end())
            throw Unsupported("рекурсивные функции пока требуют runtime call-frame; переключаюсь на interpreter");
        std::vector<std::string> args(fields.begin() + static_cast<std::ptrdiff_t>(first_arg), fields.end());
        if (args.size() != found->second.params.size()) throw std::runtime_error("неверное число аргументов функции " + function_name);
        std::string return_slot;
        std::string return_set_opcode;
        if (returns_value) {
            const std::string let_opcode = return_opcode == "I" ? "LET_I" : return_opcode == "F" ? "LET_F" : return_opcode == "B" ? "LET_B" : return_opcode == "S" ? "LET_S" : "";
            return_set_opcode = return_opcode == "I" ? "SET_I" : return_opcode == "F" ? "SET_F" : return_opcode == "B" ? "SET_B" : return_opcode == "S" ? "SET_S" : "";
            if (let_opcode.empty()) throw std::runtime_error("неподдерживаемый тип результата функции " + function_name);
            std::string initial = return_opcode == "I" ? "N0" : return_opcode == "F" ? "D0000000000000000" : return_opcode == "B" ? "Bfalse" : "S";
            do { return_slot = "__cplus_backend_ret_" + std::to_string(next_temp++); }
            while (reserved_names.count(return_slot));
            reserved_names.insert(return_slot);
            output.push_back(let_opcode + "\t" + return_slot + "\t" + initial);
        }

        const std::string return_label = "L" + std::to_string(next_label++);
        std::map<std::string, std::string> labels;
        for (const auto& body_line : found->second.body) {
            const auto body_fields = split(body_line, '\t');
            if (body_fields.size() == 2 && body_fields[0] == "LABEL")
                labels.emplace(body_fields[1], "L" + std::to_string(next_label++));
        }
        output.push_back("SCOPE_BEGIN"); // Argument values are evaluated before parameter names can shadow them.
        std::vector<std::string> body;
        body.push_back("FUNCTION_FRAME_BEGIN");
        body.push_back("SCOPE_BEGIN");
        for (std::size_t i = 0; i < args.size(); ++i) {
            const auto separator = found->second.params[i].find(':');
            if (separator == std::string::npos) throw std::runtime_error("повреждённый параметр функции " + function_name);
            const std::string param_name = found->second.params[i].substr(0, separator);
            const std::string param_type = found->second.params[i].substr(separator + 1);
            if (!identifier(param_name)) throw std::runtime_error("неверное имя параметра функции " + function_name);
            const std::string let_opcode = param_type == "i64" ? "LET_I" : param_type == "f64" ? "LET_F" :
                param_type == "bool" ? "LET_B" : param_type == "str" ? "LET_S" : param_type == "i64[]" ? "LET_A" : "";
            if (let_opcode.empty()) throw Unsupported("неподдерживаемый тип параметра функции " + param_type);
            std::string arg_temp;
            do { arg_temp = "__cplus_backend_arg_" + std::to_string(next_temp++); }
            while (reserved_names.count(arg_temp));
            reserved_names.insert(arg_temp);
            output.push_back(let_opcode + "\t" + arg_temp + "\t" + args[i]);
            if (param_type == "i64[]") body.push_back("PARAM_A\t" + param_name + "\tV" + arg_temp);
            else body.push_back(let_opcode + "\t" + param_name + "\tV" + arg_temp);
        }
        for (const auto& body_line : found->second.body) {
            const auto body_fields = split(body_line, '\t');
            if (body_fields.size() == 2 && body_fields[0] == "LABEL") {
                const auto label = labels.find(body_fields[1]);
                body.push_back("LABEL\t" + (label == labels.end() ? body_fields[1] : label->second));
            } else if (body_fields.size() == 2 && body_fields[0] == "JUMP") {
                const auto label = labels.find(body_fields[1]);
                body.push_back("JUMP\t" + (label == labels.end() ? body_fields[1] : label->second));
            } else if (body_fields.size() == 3 && body_fields[0] == "JUMP_IF_FALSE") {
                const auto label = labels.find(body_fields[2]);
                body.push_back("JUMP_IF_FALSE\t" + body_fields[1] + "\t" + (label == labels.end() ? body_fields[2] : label->second));
            } else if (body_fields.size() == 1 && body_fields[0] == "RETURN") {
                body.push_back("FUNCTION_RETURN\t" + return_label);
            } else if (body_fields.size() == 2 && (body_fields[0] == "RETURN_I" || body_fields[0] == "RETURN_F" || body_fields[0] == "RETURN_B" || body_fields[0] == "RETURN_S")) {
                if (!returns_value) throw std::runtime_error("void-вызов получил return со значением: " + function_name);
                const std::string suffix = body_fields[0].substr(std::string("RETURN_").size());
                if (suffix != return_opcode) throw std::runtime_error("тип возврата функции не совпадает с CALL_RET: " + function_name);
                const std::string set_opcode = suffix == "I" ? "SET_I" : suffix == "F" ? "SET_F" : suffix == "B" ? "SET_B" : "SET_S";
                body.push_back(set_opcode + "\t" + return_slot + "\t" + body_fields[1]);
                body.push_back("FUNCTION_RETURN\t" + return_label);
            } else if (body_fields.size() == 1 && body_fields[0] == "MISSING_RETURN") {
                body.push_back("CALL_MISSING_RETURN\t" + function_name);
            } else {
                body.push_back(body_line);
            }
        }
        body.push_back("LABEL\t" + return_label);
        active.push_back(function_name);
        auto expanded_body = inline_c_function_calls(body, functions, active, next_label, next_temp, reserved_names);
        active.pop_back();
        output.insert(output.end(), expanded_body.begin(), expanded_body.end());
        output.push_back("SCOPE_END");
        output.push_back("FUNCTION_FRAME_END");
        output.push_back("SCOPE_END");
        if (returns_value) output.push_back(return_set_opcode + "\t" + return_target + "\tV" + return_slot);
    }
    return output;
}

static std::vector<std::string> prepare_c_ir(const std::vector<std::string>& source_lines) {
    std::map<std::string, CFunctionIR> functions;
    std::vector<std::string> prefix;
    std::vector<std::string> main_lines;
    std::optional<std::pair<std::string, CFunctionIR>> active_function;
    bool in_main = false;
    for (const auto& line : source_lines) {
        const auto fields = split(line, '\t');
        if (!fields.empty() && fields[0] == "FUNC_BEGIN") {
            if (active_function || fields.size() != 3 || !identifier(fields[1])) throw std::runtime_error("повреждённый FUNC_BEGIN в IR");
            CFunctionIR function;
            if (fields[2] != "-" && !fields[2].empty()) function.params = split(fields[2], ',');
            active_function.emplace(fields[1], std::move(function));
        } else if (!fields.empty() && fields[0] == "FUNC_END") {
            if (!active_function || fields.size() != 2 || active_function->first != fields[1]) throw std::runtime_error("повреждённый FUNC_END в IR");
            if (!functions.emplace(active_function->first, std::move(active_function->second)).second) throw std::runtime_error("повторная функция в IR: " + fields[1]);
            active_function.reset();
        } else if (line == "MAIN_BEGIN") {
            if (in_main || active_function) throw std::runtime_error("неверный MAIN_BEGIN в IR");
            in_main = true;
        } else if (line == "MAIN_END") {
            if (!in_main) throw std::runtime_error("MAIN_END без MAIN_BEGIN в IR");
            in_main = false;
        } else if (active_function) {
            active_function->second.body.push_back(line);
        } else if (in_main) {
            main_lines.push_back(line);
        } else if (!line.empty()) {
            prefix.push_back(line);
        }
    }
    if (active_function || in_main) throw std::runtime_error("незакрытое объявление функции в IR");
    std::size_t next_label = 1;
    for (const auto& line : source_lines) {
        const auto fields = split(line, '\t');
        if (fields.size() == 2 && fields[0] == "LABEL" && label_name(fields[1])) {
            try { next_label = std::max(next_label, static_cast<std::size_t>(std::stoull(fields[1].substr(1)) + 1)); }
            catch (...) { throw std::runtime_error("слишком большая метка в IR: " + fields[1]); }
        }
    }
    std::set<std::string> reserved_names;
    for (const auto& line : source_lines) {
        for (std::size_t i = 0; i < line.size();) {
            if (!(std::isalpha(static_cast<unsigned char>(line[i])) || line[i] == '_')) { ++i; continue; }
            const std::size_t start = i++;
            while (i < line.size() && (std::isalnum(static_cast<unsigned char>(line[i])) || line[i] == '_')) ++i;
            reserved_names.insert(line.substr(start, i - start));
        }
    }
    std::vector<std::string> active;
    std::size_t next_temp = 0;
    auto expanded_main = inline_c_function_calls(main_lines, functions, active, next_label, next_temp, reserved_names);
    prefix.push_back("MAIN_BEGIN");
    prefix.insert(prefix.end(), expanded_main.begin(), expanded_main.end());
    prefix.push_back("MAIN_END");
    return prefix;
}

static int compile_c(const char* ir_path, const char* output_path) {
    std::ifstream input(ir_path);
    if (!input) throw std::runtime_error("не удалось открыть IR-файл");
    std::string line;
    if (!std::getline(input, line) || line != "CPLUS_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");
    std::vector<std::string> lines;
    while (std::getline(input, line)) if (!line.empty()) lines.push_back(line);
    const FfiMap ffi = read_ffi_declarations(lines);
    lines = prepare_c_ir(lines);
    std::map<std::string, std::string> ffi_c_names;
    std::size_t ffi_index = 0;
    for (const auto& [name, function] : ffi) {
        (void)function;
        ffi_c_names.emplace(name, "cplus_ffi_" + std::to_string(ffi_index++));
    }

    std::map<std::string, Type> variables;
    std::vector<CScope> scopes(1);
    std::vector<std::size_t> function_frame_depths;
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
        } else if (fields[0] == "FUNCTION_FRAME_BEGIN" && fields.size() == 1) {
            function_frame_depths.push_back(scopes.size());
        } else if (fields[0] == "FUNCTION_FRAME_END" && fields.size() == 1) {
            if (function_frame_depths.empty() || scopes.size() != function_frame_depths.back())
                throw std::runtime_error("повреждённая граница call-frame в IR");
            function_frame_depths.pop_back();
        } else if (fields[0] == "FUNCTION_RETURN" && fields.size() == 2) {
            if (function_frame_depths.empty() || !label_name(fields[1])) throw std::runtime_error("FUNCTION_RETURN вне call-frame");
            const std::size_t frame_depth = function_frame_depths.back();
            std::set<std::string> hidden_names;
            for (std::size_t scope = scopes.size(); scope-- > frame_depth + 1;)
                for (const auto& name : scopes[scope].names)
                    if (hidden_names.insert(name).second && scopes[scope].declared_types.at(name) == Type::IntArray)
                        main_body << "        cp_array_release(" << name << ");\n";
            main_body << "        goto " << fields[1] << ";\n";
        } else if (fields[0] == "SCOPE_BEGIN" && fields.size() == 1) {
            (active_task >= 0 ? task_body : main_body) << "    {\n";
            scopes.emplace_back();
        } else if (fields[0] == "SCOPE_END" && fields.size() == 1) {
            if (scopes.size() <= 1) throw std::runtime_error("SCOPE_END без SCOPE_BEGIN");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(main_body);
            for (const auto& name : scopes.back().names)
                if (scopes.back().declared_types.at(name) == Type::IntArray) destination << "        cp_array_release(" << name << ");\n";
            destination << "    }\n";
            for (const auto& name : scopes.back().names) {
                const auto previous = scopes.back().previous.at(name);
                if (previous) variables[name] = *previous;
                else variables.erase(name);
            }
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
        } else if (fields[0] == "PARAM_A" && fields.size() == 3) {
            const std::string& name = fields[1];
            const auto& names_in_scope = scopes.back().names;
            if (!identifier(name) || std::find(names_in_scope.begin(), names_in_scope.end(), name) != names_in_scope.end())
                throw std::runtime_error("неверное или повторное имя параметра в IR: " + name);
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (value.type != Type::IntArray) throw std::runtime_error("параметр [i64] получил значение неверного типа");
            auto previous = variables.find(name);
            scopes.back().previous.emplace(name, previous == variables.end() ? std::optional<Type>{} : std::optional<Type>{previous->second});
            scopes.back().names.push_back(name);
            scopes.back().declared_types[name] = Type::IntArray;
            variables[name] = Type::IntArray;
            main_body << "    cp_i64_array *" << name << " = NULL;\n    cp_array_assign(&" << name << ", " << value.code << ");\n";
        } else if ((fields[0] == "LET_I" || fields[0] == "LET_F" || fields[0] == "LET_S" || fields[0] == "LET_B" || fields[0] == "LET_A" ||
                    fields[0] == "GLOBAL_I" || fields[0] == "GLOBAL_F" || fields[0] == "GLOBAL_S" || fields[0] == "GLOBAL_B" || fields[0] == "GLOBAL_A") && fields.size() == 3) {
            if (active_task >= 0) throw std::runtime_error("локальные переменные в spawn пока запрещены");
            const std::string& name = fields[1];
            const auto& names_in_scope = scopes.back().names;
            if (!identifier(name) || std::find(names_in_scope.begin(), names_in_scope.end(), name) != names_in_scope.end())
                throw std::runtime_error("неверное или повторное имя переменной в IR: " + name);
            const std::string kind = fields[0].substr(fields[0].find('_') + 1);
            const Type expected = kind == "I" ? Type::Integer : kind == "F" ? Type::F64 : kind == "S" ? Type::String : kind == "A" ? Type::IntArray : Type::Boolean;
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип значения не соответствует объявлению " + name);
            auto previous = variables.find(name);
            scopes.back().previous.emplace(name, previous == variables.end() ? std::optional<Type>{} : std::optional<Type>{previous->second});
            scopes.back().names.push_back(name);
            scopes.back().declared_types[name] = expected;
            variables[name] = expected;
            if (expected == Type::IntArray && !value.owns_array)
                main_body << "    cp_i64_array *" << name << " = NULL;\n    cp_array_assign(&" << name << ", " << value.code << ");\n";
            else {
                const char* c_type = expected == Type::Integer ? "int64_t " : expected == Type::F64 ? "double " : expected == Type::String ? "const char *" : expected == Type::IntArray ? "cp_i64_array *" : "bool ";
                main_body << "    " << c_type << name << " = " << value.code << ";\n";
            }
        } else if ((fields[0] == "SET_I" || fields[0] == "SET_F" || fields[0] == "SET_S" || fields[0] == "SET_B" || fields[0] == "SET_A") && fields.size() == 3) {
            if (active_task >= 0) throw std::runtime_error("присваивание в spawn пока запрещено");
            auto found = variables.find(fields[1]);
            if (found == variables.end() || !identifier(fields[1])) throw std::runtime_error("неизвестная переменная в IR: " + fields[1]);
            const Type expected = fields[0] == "SET_I" ? Type::Integer : fields[0] == "SET_F" ? Type::F64 : fields[0] == "SET_S" ? Type::String : fields[0] == "SET_A" ? Type::IntArray : Type::Boolean;
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (found->second != expected || value.type != expected) throw std::runtime_error("тип присваивания не соответствует " + fields[1]);
            if (expected == Type::IntArray)
                main_body << "    " << (value.owns_array ? "cp_array_take_assign(" : "cp_array_assign(") << "&" << fields[1] << ", " << value.code << ");\n";
            else main_body << "    " << fields[1] << " = " << value.code << ";\n";
        } else if (fields[0] == "CALL_MISSING_RETURN" && fields.size() == 2) {
            main_body << "    cp_missing_return(" << c_string(fields[1]) << ");\n";
        } else if (fields[0] == "ARRAY_SET" && fields.size() == 4) {
            if (active_task >= 0) throw std::runtime_error("изменение массива в spawn пока запрещено");
            auto found = variables.find(fields[1]);
            if (!identifier(fields[1]) || found == variables.end() || found->second != Type::IntArray)
                throw std::runtime_error("неизвестный массив в ARRAY_SET: " + fields[1]);
            Value index = expression(fields[2], variables, ffi, ffi_c_names);
            Value value = expression(fields[3], variables, ffi, ffi_c_names);
            if (index.type != Type::Integer || value.type != Type::Integer) throw std::runtime_error("ARRAY_SET требует целые индекс и значение");
            main_body << "    cp_array_set(" << fields[1] << ", " << index.code << ", " << value.code << ");\n";
        } else if (fields[0] == "FREE_ARRAY" && fields.size() == 2) {
            if (active_task >= 0) throw std::runtime_error("free в spawn пока запрещён");
            Value array = expression(fields[1], variables, ffi, ffi_c_names);
            if (array.type != Type::IntArray) throw std::runtime_error("FREE_ARRAY ожидает [i64]");
            main_body << "    " << (array.owns_array ? "cp_array_free_owned(" : "cp_array_free(") << array.code << ");\n";
        } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_F" || fields[0] == "PRINT_S" || fields[0] == "PRINT_B") && fields.size() == 2) {
            const Type expected = fields[0] == "PRINT_I" ? Type::Integer : fields[0] == "PRINT_F" ? Type::F64 : fields[0] == "PRINT_S" ? Type::String : Type::Boolean;
            const std::map<std::string, Type> no_captures;
            Value value = expression(fields[1], active_task >= 0 ? no_captures : variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип print не соответствует значению");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(main_body);
            const char* print_fn = expected == Type::Integer ? "cp_print_i64(" : expected == Type::F64 ? "cp_print_f64(" : expected == Type::String ? "cp_print_str(" : "cp_print_bool(";
            destination << "    " << print_fn << value.code << ");\n";
        } else {
            throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number) + ": " + current);
        }
    }
    if (active_task >= 0) throw std::runtime_error("для TASK_BEGIN не найден TASK_END");
    if (!function_frame_depths.empty()) throw std::runtime_error("незакрытый call-frame в IR");
    if (scopes.size() != 1) throw std::runtime_error("незакрытая область видимости в IR");
    if (saw_return && !task_bodies.empty()) throw std::runtime_error("return при наличии spawn-задач не поддерживается");

    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("не удалось создать C-файл");
    output << "#include <stdbool.h>\n#include <stdint.h>\n#include <string.h>\n#include <math.h>\n#include \"cplus_runtime.h\"\n\n"
           << "static inline double cplus_f64_from_bits(uint64_t bits) { double value; memcpy(&value, &bits, sizeof(value)); return value; }\n\n";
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
