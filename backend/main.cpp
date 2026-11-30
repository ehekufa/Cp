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
struct CScope {
    std::vector<std::string> names;
    std::map<std::string, std::optional<Type>> previous;
    std::map<std::string, Type> declared_types;
    std::set<std::string> borrowed_names;
};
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
// Text and byte I/O are implemented by the portable C runtime.
struct ByteBuiltin {
    std::vector<Type> params;
    Type result;
    std::vector<std::size_t> buffers;
};
static const std::map<std::string, ByteBuiltin> byte_builtins = {
    {"unicode_class", {{Type::Integer}, Type::Integer, {}}},
    {"text_byte_len", {{Type::String}, Type::Integer, {}}},
    {"text_copy_bytes", {{Type::IntArray, Type::Integer, Type::String}, Type::Integer, {0}}},
    {"read_source_into", {{Type::IntArray, Type::Integer, Type::IntArray, Type::Integer}, Type::Integer, {0, 2}}},
    {"source_parent_length", {{Type::IntArray, Type::Integer}, Type::Integer, {0}}},
    {"read_project_into", {{Type::IntArray, Type::Integer, Type::IntArray, Type::Integer, Type::IntArray, Type::Integer}, Type::Integer, {0, 2, 4}}},
    {"argument_into", {{Type::Integer, Type::IntArray}, Type::Integer, {1}}},
    {"read_bytes_into", {{Type::String, Type::IntArray}, Type::Integer, {1}}},
    {"write_bytes", {{Type::String, Type::IntArray, Type::Integer}, Type::Boolean, {1}}},
};

static std::string decode_c_text(const std::string& hex) {
    auto text = decode_hex(hex);
    if (text.find('\0') != std::string::npos) throw std::runtime_error("C backend: строки str с NUL не поддерживаются");
    return text;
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
            values.push_back({"ran_f64_from_bits(UINT64_C(0x" + token.substr(1) + "))", Type::F64});
        } else if (token.size() > 1 && token[0] == 'A' && std::all_of(token.begin() + 1, token.end(), [](unsigned char ch) { return std::isdigit(ch); })) {
            std::size_t used = 0;
            const auto count = std::stoull(token.substr(1), &used);
            if (used != token.size() - 1 || count > 4096 || values.size() < count) throw std::runtime_error("недопустимый размер массива в IR");
            std::vector<Value> items(count);
            for (std::size_t i = static_cast<std::size_t>(count); i > 0; --i) {
                items[i - 1] = pop_value(values, "литерал массива");
                if (items[i - 1].type != Type::Integer) throw std::runtime_error("массивы Ran содержат только целые числа");
            }
            std::ostringstream literal;
            literal << "rn_array_literal(" << count << ", ";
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
            values.push_back({"rn_array_alloc(" + length.code + ")", Type::IntArray, true});
        } else if (token == "ARRAY_LEN") {
            Value array = pop_value(values, "array_len");
            if (array.type != Type::IntArray) throw std::runtime_error("array_len ожидает массив [i64]");
            values.push_back({"rn_array_len(" + array.code + ")", Type::Integer});
        } else if (token.size() > 2 && token.compare(0, 2, "IX") == 0) {
            Value index = pop_value(values, "индекс массива");
            const std::string name = token.substr(2);
            auto found = variables.find(name);
            if (index.type != Type::Integer || !identifier(name) || found == variables.end() || found->second != Type::IntArray)
                throw std::runtime_error("неверное обращение к массиву в IR: " + token);
            values.push_back({"rn_array_get(" + name + ", " + index.code + ")", Type::Integer});
        } else if (token == "Btrue" || token == "Bfalse") {
            values.push_back({token == "Btrue" ? "true" : "false", Type::Boolean});
        } else if (!token.empty() && token[0] == 'S') {
            values.push_back({c_string(decode_c_text(token.substr(1))), Type::String});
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
            if (const auto found = byte_builtins.find(name); found != byte_builtins.end()) {
                const auto& signature = found->second;
                if (count != signature.params.size()) throw std::runtime_error("неверное число аргументов для " + name);
                std::ostringstream call;
                call << "rn_" << name << '(';
                for (std::size_t i = 0; i < count; ++i) {
                    if (args[i].type != signature.params[i]) throw std::runtime_error("неверный тип аргумента для " + name);
                    if (i) call << ", ";
                    call << args[i].code;
                }
                if (!signature.buffers.empty()) {
                    unsigned release_mask = 0;
                    for (std::size_t i = 0; i < signature.buffers.size(); ++i)
                        if (args[signature.buffers[i]].owns_array) release_mask |= 1u << i;
                    call << ", " << release_mask;
                }
                call << ')';
                values.push_back({call.str(), signature.result});
                continue;
            }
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
                else if (name == "rand") function_name = "rn_random_f64";
                else if (name == "now_ms") function_name = "rn_now_ms";
                else if (name == "elapsed_ms") function_name = "rn_elapsed_ms";
                else function_name = "rn_delta_seconds";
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
            if (token == "UNARY_NEG" && value.type == Type::Integer)
                values.push_back({"rn_i64_neg(" + value.code + ")", Type::Integer});
            else values.push_back({std::string("(") + (token == "UNARY_NEG" ? "-" : "!") + value.code + ")", expected});
        } else if (token == "+" || token == "-" || token == "*" || token == "/" || token == "==" || token == "!=" || token == "<" || token == "<=" || token == ">" || token == ">=" || token == "&&" || token == "||") {
            Value right = pop_value(values, token);
            Value left = pop_value(values, token);
            if (token == "&&" || token == "||") {
                if (left.type != Type::Boolean || right.type != Type::Boolean) throw std::runtime_error("логический оператор требует bool");
                values.push_back({"(" + left.code + " " + token + " " + right.code + ")", Type::Boolean});
            } else if (token == "+" || token == "-" || token == "*" || token == "/") {
                if (left.type != right.type || (left.type != Type::Integer && left.type != Type::F64))
                    throw std::runtime_error("арифметика требует два значения одного числового типа");
                if (left.type == Type::Integer) {
                    const std::string operation = token == "+" ? "add" : token == "-" ? "sub" : token == "*" ? "mul" : "div";
                    values.push_back({"rn_i64_" + operation + "(" + left.code + ", " + right.code + ")", left.type});
                } else values.push_back({"(" + left.code + " " + token + " " + right.code + ")", left.type});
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
        } else if (token.size() == 17 && token[0] == 'D') {
            if (!std::all_of(token.begin() + 1, token.end(), [](unsigned char c) { return std::isxdigit(c); }))
                throw std::runtime_error("неверный f64 в IR: " + token);
            code << "    movabsq $0x" << token.substr(1) << ", %rax\n    pushq %rax\n";
            stack.push_back(Type::F64);
        } else if (token == "ARRAY_LEN" || token == "ALLOC_ARRAY" || token.rfind("IX", 0) == 0 ||
                   (token.size() > 1 && token[0] == 'A' && std::isdigit(static_cast<unsigned char>(token[1]))) ||
                   (!token.empty() && token[0] == 'Q') || token.rfind("JX", 0) == 0 || token.rfind("JY", 0) == 0 || token.rfind("JA", 0) == 0) {
            throw Unsupported("выражение " + token + " не поддерживается нативным генератором");
        } else if (token == "Btrue" || token == "Bfalse") {
            code << "    movq $" << (token == "Btrue" ? 1 : 0) << ", %rax\n    pushq %rax\n";
            stack.push_back(Type::Boolean);
        } else if (!token.empty() && token[0] == 'S') {
            const std::string value = decode_c_text(token.substr(1));
            const std::size_t index = strings.size();
            strings.push_back(value);
            code << "    leaq .LRan_" << index << "(%rip), %rax\n    pushq %rax\n";
            stack.push_back(Type::String);
        } else if (token.size() > 1 && token[0] == 'V') {
            auto found = variables.find(token.substr(1));
            if (!identifier(token.substr(1)) || found == variables.end()) throw std::runtime_error("неизвестная переменная в IR: " + token.substr(1));
            code << "    movq " << found->second.offset << "(%rbp), %rax\n    pushq %rax\n";
            stack.push_back(found->second.type);
        } else if (token.size() > 1 && token[0] == 'C') {
            auto [name, count] = parse_call(token.substr(1));
            static const std::set<std::string> library_calls = {
                "sin", "cos", "sqrt", "abs_f64", "atan2", "rand", "now_ms", "elapsed_ms", "delta_seconds",
                "read_file", "write_file", "file_exists", "json_get_raw", "json_get_string", "json_get_i64",
                "json_get_bool", "json_has", "json_quote", "json_number", "json_boolean",
            };
            if (byte_builtins.count(name) || library_calls.count(name))
                throw Unsupported("вызов " + name + " не поддерживается нативным генератором");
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
            const Type type = stack.back();
            code << "    popq %rax\n";
            if (token == "LOGICAL_NOT" && type == Type::Boolean) code << "    xorq $1, %rax\n";
            else if (token == "UNARY_NEG" && type == Type::Integer) code << "    negq %rax\n    jo .LRan_i64_overflow\n";
            else if (token == "UNARY_NEG" && type == Type::F64) code << "    btcq $63, %rax\n";
            else throw std::runtime_error("неверный тип унарного оператора " + token);
            code << "    pushq %rax\n";
        } else if (token == "+" || token == "-" || token == "*" || token == "/") {
            if (stack.size() < 2) throw std::runtime_error("неполное арифметическое выражение в IR");
            const Type right = stack.back(); stack.pop_back();
            const Type left = stack.back(); stack.pop_back();
            if (token == "+" && left == Type::String && right == Type::String)
                throw Unsupported("конкатенация строк не поддерживается нативным генератором");
            if (left != right || (left != Type::Integer && left != Type::F64))
                throw std::runtime_error("арифметика требует два числа одного типа");
            code << "    popq %rcx\n    popq %rax\n";
            if (left == Type::F64) {
                const char* instruction = token == "+" ? "addsd" : token == "-" ? "subsd" : token == "*" ? "mulsd" : "divsd";
                code << "    movq %rax, %xmm0\n    movq %rcx, %xmm1\n    " << instruction
                     << " %xmm1, %xmm0\n    movq %xmm0, %rax\n";
            } else if (token == "/") {
                code << "    testq %rcx, %rcx\n    jz .LRan_i64_div_zero\n"
                     << "    cmpq $-1, %rcx\n    jne 1f\n    movabsq $0x8000000000000000, %rdx\n"
                     << "    cmpq %rdx, %rax\n    je .LRan_i64_overflow\n1:\n    cqto\n    idivq %rcx\n";
            } else {
                const char* instruction = token == "+" ? "addq" : token == "-" ? "subq" : "imulq";
                code << "    " << instruction << " %rcx, %rax\n    jo .LRan_i64_overflow\n";
            }
            code << "    pushq %rax\n";
            stack.push_back(left);
        } else if (token == "==" || token == "!=" || token == "<" || token == "<=" || token == ">" || token == ">=" || token == "&&" || token == "||") {
            if (stack.size() < 2) throw std::runtime_error("неполное сравнение в IR");
            const Type right = stack.back(); stack.pop_back();
            const Type left = stack.back(); stack.pop_back();
            if (token == "&&" || token == "||") {
                if (left != Type::Boolean || right != Type::Boolean) throw std::runtime_error("логический оператор требует bool");
                code << "    popq %rcx\n    popq %rax\n    " << (token == "&&" ? "andq" : "orq") << " %rcx, %rax\n    andq $1, %rax\n    pushq %rax\n";
            } else if (left != right || ((token == "<" || token == "<=" || token == ">" || token == ">=") && left != Type::Integer && left != Type::F64)) {
                throw std::runtime_error("неподдерживаемые типы для сравнения " + token);
            } else if (left == Type::String) {
                if (token != "==" && token != "!=") throw std::runtime_error("строки можно сравнивать только через == и !=");
                code << "    popq %rsi\n    popq %rdi\n";
                emit_aligned_call(code, "strcmp", stack.size());
                code << "    testq %rax, %rax\n    " << (token == "==" ? "sete" : "setne") << " %al\n    movzbq %al, %rax\n    pushq %rax\n";
            } else if (left == Type::F64) {
                const char* condition = token == "==" ? "sete" : token == "!=" ? "setne" : token == "<" ? "setb" :
                                        token == "<=" ? "setbe" : token == ">" ? "seta" : "setae";
                code << "    popq %rcx\n    popq %rax\n    movq %rax, %xmm0\n    movq %rcx, %xmm1\n"
                     << "    ucomisd %xmm1, %xmm0\n    " << condition << " %al\n";
                // Unordered (NaN) is false for ordered comparisons and equality.
                if (token == "!=") code << "    setp %dl\n    orb %dl, %al\n";
                else code << "    setnp %dl\n    andb %dl, %al\n";
                code << "    movzbq %al, %rax\n    pushq %rax\n";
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
    if (!std::getline(input, line) || line != "RAN_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");
    std::vector<std::string> lines;
    while (std::getline(input, line)) if (!line.empty()) lines.push_back(line);
    const FfiMap ffi = read_ffi_declarations(lines);
    for (const auto& [name, function] : ffi) {
        if (!function.library.empty()) throw Unsupported("загрузка FFI из пользовательских библиотек не поддерживается нативным генератором: " + name);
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
        if (fields[0] == "GAME") throw std::runtime_error("game: legacy VM host removed; graphical programs need a native host");
        if ((fields[0] == "MAIN_BEGIN" || fields[0] == "MAIN_END") && fields.size() == 1) continue;
        if (fields[0] == "FFI_DECL" && (fields.size() == 3 || fields.size() == 4)) continue;
        if (fields[0] == "TASK_BEGIN" || fields[0] == "TASK_END") throw Unsupported("spawn не поддерживается нативным генератором");
        if (fields[0] == "FUNC_BEGIN" || fields[0] == "FUNC_END" || fields[0] == "CALL" || fields[0].rfind("CALL_RET_", 0) == 0 ||
            fields[0].rfind("GLOBAL_", 0) == 0 || fields[0] == "SCOPE_UNWIND" || fields[0] == "LET_A" ||
            fields[0] == "SET_A" || fields[0] == "ARRAY_SET" || fields[0] == "FREE_ARRAY" || fields[0].rfind("UI_", 0) == 0 ||
            fields[0].rfind("NEW_YEAR_", 0) == 0) {
            throw Unsupported("инструкция " + fields[0] + " не поддерживается нативным генератором");
        }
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
        } else if ((fields[0] == "LET_I" || fields[0] == "LET_F" || fields[0] == "LET_S" || fields[0] == "LET_B") && fields.size() == 3) {
            const std::string& name = fields[1];
            if (!identifier(name) || variables.count(name)) throw std::runtime_error("неверное или повторное имя переменной в IR: " + name);
            const Type expected = fields[0] == "LET_I" ? Type::Integer : fields[0] == "LET_F" ? Type::F64 : fields[0] == "LET_S" ? Type::String : Type::Boolean;
            if (assembly_expression(fields[2], variables, ffi, code, strings) != expected) throw std::runtime_error("несовпадение типа переменной " + name);
            const int offset = -8 * (++next_slot);
            variables.emplace(name, Slot{expected, offset});
            scopes.back().push_back(name);
            code << "    popq %rax\n    movq %rax, " << offset << "(%rbp)\n";
        } else if ((fields[0] == "SET_I" || fields[0] == "SET_F" || fields[0] == "SET_S" || fields[0] == "SET_B") && fields.size() == 3) {
            auto found = variables.find(fields[1]);
            if (found == variables.end() || !identifier(fields[1])) throw std::runtime_error("неизвестная переменная в IR: " + fields[1]);
            const Type expected = fields[0] == "SET_I" ? Type::Integer : fields[0] == "SET_F" ? Type::F64 : fields[0] == "SET_S" ? Type::String : Type::Boolean;
            if (found->second.type != expected || assembly_expression(fields[2], variables, ffi, code, strings) != expected) throw std::runtime_error("тип присваивания не соответствует " + fields[1]);
            code << "    popq %rax\n    movq %rax, " << found->second.offset << "(%rbp)\n";
        } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_F" || fields[0] == "PRINT_S" || fields[0] == "PRINT_B") && fields.size() == 2) {
            const Type expected = fields[0] == "PRINT_I" ? Type::Integer : fields[0] == "PRINT_F" ? Type::F64 : fields[0] == "PRINT_S" ? Type::String : Type::Boolean;
            if (assembly_expression(fields[1], variables, ffi, code, strings) != expected) throw std::runtime_error("тип print не соответствует значению");
            if (expected == Type::F64) code << "    popq %rax\n    movq %rax, %xmm0\n    call rn_print_f64@PLT\n";
            else code << "    popq %rdi\n    call " << (expected == Type::Integer ? "rn_print_i64" : expected == Type::String ? "rn_print_str" : "rn_print_bool") << "@PLT\n";
        } else {
            throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number) + ": " + current);
        }
    }
    if (scopes.size() != 1) throw std::runtime_error("незакрытая область видимости в IR");

    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("не удалось создать assembly-файл");
    output << ".section .rodata\n";
    for (std::size_t i = 0; i < strings.size(); ++i) {
        output << ".LRan_" << i << ":\n    .byte ";
        for (unsigned char byte : strings[i]) output << static_cast<unsigned int>(byte) << ',';
        output << "0\n";
    }
    output << ".text\n.globl main\n.type main,@function\nmain:\n"
           << "    pushq %rbp\n    movq %rsp, %rbp\n    subq $" << ((next_slot * 8 + 15) & ~15) << ", %rsp\n"
           << code.str() << "    xorl %eax, %eax\n    leave\n    ret\n"
           << ".LRan_i64_overflow:\n    movq %rbp, %rsp\n    call rn_i64_overflow@PLT\n    ud2\n"
           << ".LRan_i64_div_zero:\n    movq %rbp, %rsp\n    call rn_i64_div_zero@PLT\n    ud2\n.size main, .-main\n"
           << ".section .note.GNU-stack,\"\",@progbits\n";
    if (!output) throw std::runtime_error("ошибка записи assembly-файла");
#endif
}

static const char* c_type_name(Type type) {
    switch (type) {
        case Type::Integer: return "int64_t";
        case Type::F64: return "double";
        case Type::String: return "const char *";
        case Type::Boolean: return "bool";
        case Type::IntArray: return "rn_i64_array *";
    }
    throw std::runtime_error("неизвестный тип в C backend");
}

static const char* c_default_literal(Type type) {
    switch (type) {
        case Type::Integer: return "0";
        case Type::F64: return "0.0";
        case Type::String: return "\"\"";
        case Type::Boolean: return "false";
        case Type::IntArray: return "NULL";
    }
    throw std::runtime_error("неизвестный тип в C backend");
}

static Type parse_ir_param_type(const std::string& raw) {
    if (raw == "i64") return Type::Integer;
    if (raw == "f64") return Type::F64;
    if (raw == "bool") return Type::Boolean;
    if (raw == "str") return Type::String;
    if (raw == "i64[]") return Type::IntArray;
    throw Unsupported("неподдерживаемый тип параметра функции " + raw);
}

struct CFunctionIR {
    std::string name;
    std::string c_name;
    std::vector<std::pair<std::string, Type>> params;
    std::optional<Type> return_type;
    std::vector<std::string> body;
};

struct CProgramIR {
    std::vector<std::string> global_lines;
    std::vector<CFunctionIR> functions;
    std::map<std::string, std::size_t> function_index;
    std::vector<std::string> main_lines;
};

static CProgramIR parse_c_program(const std::vector<std::string>& source_lines) {
    CProgramIR program;
    std::optional<CFunctionIR> active_function;
    bool in_main = false;
    bool saw_main = false;
    for (const auto& line : source_lines) {
        const auto fields = split(line, '\t');
        if (fields.empty()) continue;
        if (fields[0] == "GAME") throw std::runtime_error("game: legacy VM host removed; graphical programs need a native host");
        if (fields[0] == "FFI_DECL") continue;
        if (fields[0] == "FUNC_BEGIN") {
            if (active_function || in_main || fields.size() != 3 || !identifier(fields[1]))
                throw std::runtime_error("повреждённый FUNC_BEGIN в IR");
            CFunctionIR function;
            function.name = fields[1];
            function.c_name = "ran_fn_" + fields[1];
            if (fields[2] != "-" && !fields[2].empty()) {
                for (const auto& spec : split(fields[2], ',')) {
                    const auto separator = spec.find(':');
                    if (separator == std::string::npos)
                        throw std::runtime_error("повреждённый параметр функции " + function.name);
                    const std::string param_name = spec.substr(0, separator);
                    const std::string param_type = spec.substr(separator + 1);
                    if (!identifier(param_name))
                        throw std::runtime_error("неверное имя параметра функции " + function.name);
                    function.params.emplace_back(param_name, parse_ir_param_type(param_type));
                }
            }
            active_function = std::move(function);
        } else if (fields[0] == "FUNC_END") {
            if (!active_function || fields.size() != 2 || active_function->name != fields[1])
                throw std::runtime_error("повреждённый FUNC_END в IR");
            std::optional<Type> inferred;
            for (const auto& body_line : active_function->body) {
                const auto body_fields = split(body_line, '\t');
                if (body_fields.size() == 2 && (body_fields[0] == "RETURN_I" || body_fields[0] == "RETURN_F" ||
                                                body_fields[0] == "RETURN_B" || body_fields[0] == "RETURN_S")) {
                    const Type found_type = body_fields[0] == "RETURN_I" ? Type::Integer :
                                            body_fields[0] == "RETURN_F" ? Type::F64 :
                                            body_fields[0] == "RETURN_B" ? Type::Boolean : Type::String;
                    if (inferred && *inferred != found_type)
                        throw std::runtime_error("несогласованный тип return в функции " + active_function->name);
                    inferred = found_type;
                }
            }
            active_function->return_type = inferred;
            const std::size_t idx = program.functions.size();
            if (!program.function_index.emplace(active_function->name, idx).second)
                throw std::runtime_error("повторная функция в IR: " + active_function->name);
            program.functions.push_back(std::move(*active_function));
            active_function.reset();
        } else if (line == "MAIN_BEGIN") {
            if (in_main || active_function || saw_main) throw std::runtime_error("неверный MAIN_BEGIN в IR");
            in_main = true;
            saw_main = true;
        } else if (line == "MAIN_END") {
            if (!in_main) throw std::runtime_error("MAIN_END без MAIN_BEGIN в IR");
            in_main = false;
        } else if (active_function) {
            active_function->body.push_back(line);
        } else if (in_main) {
            program.main_lines.push_back(line);
        } else if (fields[0].rfind("GLOBAL_", 0) == 0) {
            program.global_lines.push_back(line);
        } else {
            program.main_lines.push_back(line);
        }
    }
    if (active_function || in_main) throw std::runtime_error("незакрытое объявление функции в IR");
    auto infer_from_calls = [&](const std::vector<std::string>& stmts) {
        for (const auto& stmt : stmts) {
            const auto fields = split(stmt, '\t');
            if (fields.size() >= 3 && fields[0].rfind("CALL_RET_", 0) == 0) {
                auto found = program.function_index.find(fields[1]);
                if (found == program.function_index.end()) continue;
                auto& fn = program.functions[found->second];
                if (fn.return_type) continue;
                if (fields[0] == "CALL_RET_I") fn.return_type = Type::Integer;
                else if (fields[0] == "CALL_RET_F") fn.return_type = Type::F64;
                else if (fields[0] == "CALL_RET_B") fn.return_type = Type::Boolean;
                else if (fields[0] == "CALL_RET_S") fn.return_type = Type::String;
            }
        }
    };
    infer_from_calls(program.main_lines);
    for (const auto& fn : program.functions) infer_from_calls(fn.body);
    return program;
}

static void emit_release_local_arrays(std::ostream& out, const std::vector<CScope>& scopes, const char* indent) {
    std::set<std::string> seen;
    for (std::size_t s = scopes.size(); s-- > 1;) {
        for (const auto& name : scopes[s].names) {
            if (!seen.insert(name).second) continue;
            if (scopes[s].borrowed_names.count(name)) continue;
            if (scopes[s].declared_types.at(name) == Type::IntArray)
                out << indent << "rn_array_release(" << name << ");\n";
        }
    }
}

static void emit_c_statements(
    const std::vector<std::string>& stmts,
    const CProgramIR& program,
    const FfiMap& ffi,
    const std::map<std::string, std::string>& ffi_c_names,
    std::map<std::string, Type> variables,
    std::vector<CScope> scopes,
    bool is_main,
    const std::string& current_fn_name,
    std::optional<Type> current_return_type,
    const std::vector<std::string>& global_array_names,
    std::ostringstream& body_out,
    std::vector<std::string>& task_bodies,
    bool& saw_main_return
) {
    std::ostringstream task_body;
    int active_task = -1;
    std::size_t line_number = 0;
    const std::size_t base_scope_count = scopes.size();
    for (const auto& current : stmts) {
        ++line_number;
        const auto fields = split(current, '\t');
        if (fields.empty()) continue;
        if (fields[0] == "GAME") throw std::runtime_error("game: legacy VM host removed; graphical programs need a native host");
        if (fields[0] == "FFI_DECL" && (fields.size() == 3 || fields.size() == 4)) continue;
        if (fields[0] == "TASK_BEGIN" && fields.size() == 2) {
            if (!is_main) throw std::runtime_error("spawn допускается только в main");
            if (active_task != -1 || fields[1] != std::to_string(task_bodies.size())) throw std::runtime_error("неверный TASK_BEGIN в IR");
            active_task = static_cast<int>(task_bodies.size());
            task_bodies.emplace_back();
            body_out << "    if (rn_spawn(&ran_task_" << active_task << ", ran_worker_" << active_task << ") != 0) { ran_exit_code = 1; goto ran_join; }\n";
            task_body.str(""); task_body.clear();
        } else if (fields[0] == "TASK_END" && fields.size() == 2) {
            if (active_task < 0 || fields[1] != std::to_string(active_task)) throw std::runtime_error("неверный TASK_END в IR");
            task_bodies[static_cast<std::size_t>(active_task)] = task_body.str();
            active_task = -1;
        } else if (fields[0] == "SCOPE_BEGIN" && fields.size() == 1) {
            (active_task >= 0 ? task_body : body_out) << "    {\n";
            scopes.emplace_back();
        } else if (fields[0] == "SCOPE_END" && fields.size() == 1) {
            if (scopes.size() <= base_scope_count) throw std::runtime_error("SCOPE_END без SCOPE_BEGIN");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(body_out);
            for (const auto& name : scopes.back().names) {
                if (!scopes.back().borrowed_names.count(name) && scopes.back().declared_types.at(name) == Type::IntArray)
                    destination << "        rn_array_release(" << name << ");\n";
            }
            destination << "    }\n";
            for (const auto& name : scopes.back().names) {
                const auto previous = scopes.back().previous.at(name);
                if (previous) variables[name] = *previous;
                else variables.erase(name);
            }
            scopes.pop_back();
        } else if (fields[0] == "SCOPE_UNWIND" && fields.size() == 2) {
            std::size_t count = 0;
            try { count = static_cast<std::size_t>(std::stoull(fields[1])); }
            catch (...) { throw std::runtime_error("неверный SCOPE_UNWIND в IR: " + fields[1]); }
            if (count > scopes.size() - base_scope_count)
                throw std::runtime_error("SCOPE_UNWIND выходит за пределы активных областей видимости");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(body_out);
            std::set<std::string> seen;
            for (std::size_t i = 0; i < count; ++i) {
                const auto& scope = scopes[scopes.size() - 1 - i];
                for (const auto& name : scope.names) {
                    if (seen.insert(name).second && !scope.borrowed_names.count(name) && scope.declared_types.at(name) == Type::IntArray)
                        destination << "    rn_array_release(" << name << ");\n";
                }
            }
        } else if (fields[0] == "LABEL" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            (active_task >= 0 ? task_body : body_out) << fields[1] << ": ;\n";
        } else if (fields[0] == "JUMP" && fields.size() == 2) {
            if (!label_name(fields[1])) throw std::runtime_error("неверная метка в IR: " + fields[1]);
            (active_task >= 0 ? task_body : body_out) << "    goto " << fields[1] << ";\n";
        } else if (fields[0] == "JUMP_IF_FALSE" && fields.size() == 3) {
            if (!label_name(fields[2])) throw std::runtime_error("неверная метка в IR: " + fields[2]);
            const std::map<std::string, Type> no_variables;
            Value condition = expression(fields[1], active_task >= 0 ? no_variables : variables, ffi, ffi_c_names);
            if (condition.type != Type::Boolean) throw std::runtime_error("условие перехода должно быть bool");
            (active_task >= 0 ? task_body : body_out) << "    if (!(" << condition.code << ")) goto " << fields[2] << ";\n";
        } else if (fields[0] == "RETURN" && fields.size() == 1) {
            if (active_task >= 0) throw std::runtime_error("return внутри фоновой задачи запрещён");
            if (is_main) {
                saw_main_return = true;
                emit_release_local_arrays(body_out, scopes, "    ");
                if (task_bodies.empty()) {
                    for (const auto& global_arr : global_array_names)
                        body_out << "    rn_array_release(" << global_arr << ");\n";
                    body_out << "    return 0;\n";
                } else {
                    body_out << "    goto ran_join;\n";
                }
            } else {
                if (current_return_type.has_value())
                    throw std::runtime_error("функция с типом возврата выполнила пустой RETURN: " + current_fn_name);
                emit_release_local_arrays(body_out, scopes, "    ");
                body_out << "    return;\n";
            }
        } else if ((fields[0] == "RETURN_I" || fields[0] == "RETURN_F" || fields[0] == "RETURN_B" || fields[0] == "RETURN_S") && fields.size() == 2) {
            if (is_main || active_task >= 0) throw std::runtime_error("RETURN со значением допустим только в функции");
            const Type expected = fields[0] == "RETURN_I" ? Type::Integer : fields[0] == "RETURN_F" ? Type::F64 :
                                  fields[0] == "RETURN_B" ? Type::Boolean : Type::String;
            if (!current_return_type || *current_return_type != expected)
                throw std::runtime_error("неверный тип RETURN в функции " + current_fn_name);
            Value value = expression(fields[1], variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип выражения в RETURN не совпадает с функцией " + current_fn_name);
            body_out << "    {\n        " << c_type_name(expected) << " ran_ret = " << value.code << ";\n";
            emit_release_local_arrays(body_out, scopes, "        ");
            body_out << "        return ran_ret;\n    }\n";
        } else if (fields[0] == "MISSING_RETURN" && fields.size() == 1) {
            if (is_main) throw std::runtime_error("MISSING_RETURN вне функции");
            body_out << "    rn_missing_return(" << c_string(current_fn_name) << ");\n";
            if (current_return_type) body_out << "    return " << c_default_literal(*current_return_type) << ";\n";
        } else if ((fields[0] == "CALL" && fields.size() >= 2) ||
                   (fields[0].rfind("CALL_RET_", 0) == 0 && fields.size() >= 3)) {
            if (active_task >= 0) throw std::runtime_error("вызов функций в spawn пока запрещён");
            const bool returns_value = fields[0].rfind("CALL_RET_", 0) == 0;
            const std::string& callee_name = fields[1];
            const std::string return_target = returns_value ? fields[2] : "";
            const std::size_t first_arg = returns_value ? 3 : 2;
            auto found = program.function_index.find(callee_name);
            if (found == program.function_index.end()) throw std::runtime_error("неизвестная функция в IR: " + callee_name);
            const CFunctionIR& callee = program.functions[found->second];
            std::vector<std::string> arg_exprs(fields.begin() + static_cast<std::ptrdiff_t>(first_arg), fields.end());
            if (returns_value && !arg_exprs.empty() && arg_exprs.back().empty()) arg_exprs.pop_back();
            if (arg_exprs.size() != callee.params.size())
                throw std::runtime_error("неверное число аргументов вызова " + callee_name);
            std::optional<Type> expected_ret;
            if (returns_value) {
                if (fields[0] == "CALL_RET_I") expected_ret = Type::Integer;
                else if (fields[0] == "CALL_RET_F") expected_ret = Type::F64;
                else if (fields[0] == "CALL_RET_B") expected_ret = Type::Boolean;
                else if (fields[0] == "CALL_RET_S") expected_ret = Type::String;
                else throw std::runtime_error("неизвестный тип CALL_RET: " + fields[0]);
                if (!callee.return_type || *callee.return_type != *expected_ret)
                    throw std::runtime_error("тип возврата функции не совпадает с CALL_RET: " + callee_name);
                auto target_found = variables.find(return_target);
                if (target_found == variables.end() || target_found->second != *expected_ret)
                    throw std::runtime_error("неизвестная или несовместимая переменная для CALL_RET: " + return_target);
            }
            std::vector<Value> evaluated;
            evaluated.reserve(arg_exprs.size());
            bool has_owned_array_arg = false;
            for (std::size_t i = 0; i < arg_exprs.size(); ++i) {
                Value arg = expression(arg_exprs[i], variables, ffi, ffi_c_names);
                if (arg.type != callee.params[i].second)
                    throw std::runtime_error("неверный тип аргумента при вызове " + callee_name);
                if (arg.type == Type::IntArray && arg.owns_array) has_owned_array_arg = true;
                evaluated.push_back(std::move(arg));
            }
            if (has_owned_array_arg) body_out << "    {\n";
            const char* indent = has_owned_array_arg ? "        " : "    ";
            std::vector<std::string> call_args;
            std::vector<std::string> owned_tmps;
            call_args.reserve(evaluated.size());
            for (std::size_t i = 0; i < evaluated.size(); ++i) {
                if (evaluated[i].type == Type::IntArray && evaluated[i].owns_array) {
                    const std::string tmp = "ran_arg_tmp_" + std::to_string(i);
                    body_out << indent << "rn_i64_array *" << tmp << " = " << evaluated[i].code << ";\n";
                    call_args.push_back(tmp);
                    owned_tmps.push_back(tmp);
                } else {
                    call_args.push_back(evaluated[i].code);
                }
            }
            body_out << indent;
            if (returns_value) body_out << return_target << " = ";
            else if (callee.return_type.has_value()) body_out << "(void)";
            body_out << callee.c_name << '(';
            for (std::size_t i = 0; i < call_args.size(); ++i) {
                if (i) body_out << ", ";
                body_out << call_args[i];
            }
            body_out << ");\n";
            for (const auto& tmp : owned_tmps) body_out << indent << "rn_array_release(" << tmp << ");\n";
            if (has_owned_array_arg) body_out << "    }\n";
        } else if ((fields[0] == "LET_I" || fields[0] == "LET_F" || fields[0] == "LET_S" || fields[0] == "LET_B" || fields[0] == "LET_A") && fields.size() == 3) {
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
                body_out << "    rn_i64_array *" << name << " = NULL;\n    rn_array_assign(&" << name << ", " << value.code << ");\n";
            else {
                body_out << "    " << c_type_name(expected) << ' ' << name << " = " << value.code << ";\n";
            }
        } else if ((fields[0] == "SET_I" || fields[0] == "SET_F" || fields[0] == "SET_S" || fields[0] == "SET_B" || fields[0] == "SET_A") && fields.size() == 3) {
            if (active_task >= 0) throw std::runtime_error("присваивание в spawn пока запрещено");
            auto found = variables.find(fields[1]);
            if (found == variables.end() || !identifier(fields[1])) throw std::runtime_error("неизвестная переменная в IR: " + fields[1]);
            const Type expected = fields[0] == "SET_I" ? Type::Integer : fields[0] == "SET_F" ? Type::F64 : fields[0] == "SET_S" ? Type::String : fields[0] == "SET_A" ? Type::IntArray : Type::Boolean;
            Value value = expression(fields[2], variables, ffi, ffi_c_names);
            if (found->second != expected || value.type != expected) throw std::runtime_error("тип присваивания не соответствует " + fields[1]);
            if (expected == Type::IntArray)
                body_out << "    " << (value.owns_array ? "rn_array_take_assign(" : "rn_array_assign(") << "&" << fields[1] << ", " << value.code << ");\n";
            else body_out << "    " << fields[1] << " = " << value.code << ";\n";
        } else if (fields[0] == "ARRAY_SET" && fields.size() == 4) {
            if (active_task >= 0) throw std::runtime_error("изменение массива в spawn пока запрещено");
            auto found = variables.find(fields[1]);
            if (!identifier(fields[1]) || found == variables.end() || found->second != Type::IntArray)
                throw std::runtime_error("неизвестный массив в ARRAY_SET: " + fields[1]);
            Value index = expression(fields[2], variables, ffi, ffi_c_names);
            Value value = expression(fields[3], variables, ffi, ffi_c_names);
            if (index.type != Type::Integer || value.type != Type::Integer) throw std::runtime_error("ARRAY_SET требует целые индекс и значение");
            body_out << "    rn_array_set(" << fields[1] << ", " << index.code << ", " << value.code << ");\n";
        } else if (fields[0] == "FREE_ARRAY" && fields.size() == 2) {
            if (active_task >= 0) throw std::runtime_error("free в spawn пока запрещён");
            Value array = expression(fields[1], variables, ffi, ffi_c_names);
            if (array.type != Type::IntArray) throw std::runtime_error("FREE_ARRAY ожидает [i64]");
            body_out << "    " << (array.owns_array ? "rn_array_free_owned(" : "rn_array_free(") << array.code << ");\n";
        } else if ((fields[0] == "PRINT_I" || fields[0] == "PRINT_F" || fields[0] == "PRINT_S" || fields[0] == "PRINT_B") && fields.size() == 2) {
            const Type expected = fields[0] == "PRINT_I" ? Type::Integer : fields[0] == "PRINT_F" ? Type::F64 : fields[0] == "PRINT_S" ? Type::String : Type::Boolean;
            const std::map<std::string, Type> no_captures;
            Value value = expression(fields[1], active_task >= 0 ? no_captures : variables, ffi, ffi_c_names);
            if (value.type != expected) throw std::runtime_error("тип print не соответствует значению");
            std::ostream& destination = active_task >= 0 ? static_cast<std::ostream&>(task_body) : static_cast<std::ostream&>(body_out);
            const char* print_fn = expected == Type::Integer ? "rn_print_i64(" : expected == Type::F64 ? "rn_print_f64(" : expected == Type::String ? "rn_print_str(" : "rn_print_bool(";
            destination << "    " << print_fn << value.code << ");\n";
        } else {
            throw std::runtime_error("неизвестная инструкция IR в строке " + std::to_string(line_number) + ": " + current);
        }
    }
    if (active_task >= 0) throw std::runtime_error("для TASK_BEGIN не найден TASK_END");
    if (scopes.size() != base_scope_count) throw std::runtime_error("незакрытая область видимости в IR");
    if (is_main || !current_return_type.has_value()) {
        emit_release_local_arrays(body_out, scopes, "    ");
    }
}

static int compile_c(const char* ir_path, const char* output_path) {
    std::ifstream input(ir_path);
    if (!input) throw std::runtime_error("не удалось открыть IR-файл");
    std::string line;
    if (!std::getline(input, line) || line != "RAN_IR_V1") throw std::runtime_error("неподдерживаемый формат IR");
    std::vector<std::string> lines;
    while (std::getline(input, line)) if (!line.empty()) lines.push_back(line);
    const FfiMap ffi = read_ffi_declarations(lines);
    const CProgramIR program = parse_c_program(lines);
    std::map<std::string, std::string> ffi_c_names;
    std::size_t ffi_index = 0;
    for (const auto& [name, function] : ffi) {
        (void)function;
        ffi_c_names.emplace(name, "ran_ffi_" + std::to_string(ffi_index++));
    }

    std::map<std::string, Type> global_vars;
    std::vector<std::pair<std::string, Type>> global_decls;
    std::vector<std::string> global_array_names;
    std::ostringstream global_inits;
    for (const auto& gline : program.global_lines) {
        const auto fields = split(gline, '\t');
        if (fields.size() != 3 || !identifier(fields[1]))
            throw std::runtime_error("повреждённое объявление глобальной переменной в IR: " + gline);
        const std::string& name = fields[1];
        if (global_vars.count(name)) throw std::runtime_error("повторная глобальная переменная в IR: " + name);
        const std::string kind = fields[0].substr(fields[0].find('_') + 1);
        const Type expected = kind == "I" ? Type::Integer : kind == "F" ? Type::F64 :
                              kind == "S" ? Type::String : kind == "A" ? Type::IntArray : Type::Boolean;
        Value value = expression(fields[2], global_vars, ffi, ffi_c_names);
        if (value.type != expected) throw std::runtime_error("тип глобальной переменной не соответствует " + name);
        global_vars.emplace(name, expected);
        global_decls.emplace_back(name, expected);
        if (expected == Type::IntArray) {
            global_array_names.push_back(name);
            global_inits << "    " << (value.owns_array ? "rn_array_take_assign(" : "rn_array_assign(") << "&" << name << ", " << value.code << ");\n";
        } else {
            global_inits << "    " << name << " = " << value.code << ";\n";
        }
    }

    std::vector<std::string> function_defs;
    function_defs.reserve(program.functions.size());
    for (const auto& fn : program.functions) {
        std::map<std::string, Type> fn_vars = global_vars;
        std::vector<CScope> fn_scopes(2); // scope 0 = globals, scope 1 = params + function locals
        for (const auto& [pname, ptype] : fn.params) {
            if (fn_scopes[1].declared_types.count(pname))
                throw std::runtime_error("повторное имя параметра в функции " + fn.name);
            auto previous = fn_vars.find(pname);
            fn_scopes[1].previous.emplace(pname, previous == fn_vars.end() ? std::optional<Type>{} : std::optional<Type>{previous->second});
            fn_scopes[1].names.push_back(pname);
            fn_scopes[1].declared_types[pname] = ptype;
            fn_scopes[1].borrowed_names.insert(pname);
            fn_vars[pname] = ptype;
        }
        std::ostringstream fn_body;
        std::vector<std::string> unused_tasks;
        bool unused_main_return = false;
        emit_c_statements(fn.body, program, ffi, ffi_c_names, std::move(fn_vars), std::move(fn_scopes),
                          false, fn.name, fn.return_type, global_array_names, fn_body, unused_tasks, unused_main_return);
        function_defs.push_back(fn_body.str());
    }

    std::ostringstream main_body;
    std::vector<std::string> task_bodies;
    bool saw_return = false;
    {
        std::vector<CScope> main_scopes(2); // scope 0 = globals, scope 1 = main locals
        emit_c_statements(program.main_lines, program, ffi, ffi_c_names, global_vars, std::move(main_scopes),
                          true, "main", std::nullopt, global_array_names, main_body, task_bodies, saw_return);
    }
    if (saw_return && !task_bodies.empty()) throw std::runtime_error("return при наличии spawn-задач не поддерживается");

    std::ofstream output(output_path);
    if (!output) throw std::runtime_error("не удалось создать C-файл");
    output << "#include <stdbool.h>\n#include <stdint.h>\n#include <string.h>\n#include <math.h>\n#include \"ran_runtime.h\"\n\n"
           << "static inline double ran_f64_from_bits(uint64_t bits) { double value; memcpy(&value, &bits, sizeof(value)); return value; }\n\n";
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
            output << (function.params[i] == Type::Integer ? "int64_t" : "const char *") << " ran_arg" << i;
        }
        output << ") {\n    void *ran_symbol = rn_ffi_resolve(" << c_string(function.library) << ", " << c_string(name) << ");\n"
               << "    if (ran_symbol == NULL) rn_ffi_abort();\n    typedef int64_t (*ran_fn_type)(";
        if (function.params.empty()) output << "void";
        for (std::size_t i = 0; i < function.params.size(); ++i) {
            if (i) output << ", ";
            output << (function.params[i] == Type::Integer ? "int64_t" : "const char *");
        }
        output << ");\n    _Static_assert(sizeof(ran_fn_type) == sizeof(ran_symbol), \"C function/data pointer size mismatch\");\n"
               << "    ran_fn_type ran_fn;\n    memcpy(&ran_fn, &ran_symbol, sizeof(ran_fn));\n    return ran_fn(";
        for (std::size_t i = 0; i < function.params.size(); ++i) {
            if (i) output << ", ";
            output << "ran_arg" << i;
        }
        output << ");\n}\n";
    }
    if (!ffi.empty()) output << '\n';
    for (const auto& [name, type] : global_decls) {
        output << "static " << c_type_name(type) << ' ' << name << " = " << c_default_literal(type) << ";\n";
    }
    if (!global_decls.empty()) output << '\n';
    for (const auto& fn : program.functions) {
        output << "static " << (fn.return_type ? c_type_name(*fn.return_type) : "void") << ' ' << fn.c_name << '(';
        if (fn.params.empty()) output << "void";
        for (std::size_t i = 0; i < fn.params.size(); ++i) {
            if (i) output << ", ";
            output << c_type_name(fn.params[i].second) << ' ' << fn.params[i].first;
        }
        output << ");\n";
    }
    if (!program.functions.empty()) output << '\n';
    for (std::size_t idx = 0; idx < program.functions.size(); ++idx) {
        const auto& fn = program.functions[idx];
        output << "static " << (fn.return_type ? c_type_name(*fn.return_type) : "void") << ' ' << fn.c_name << '(';
        if (fn.params.empty()) output << "void";
        for (std::size_t i = 0; i < fn.params.size(); ++i) {
            if (i) output << ", ";
            output << c_type_name(fn.params[i].second) << ' ' << fn.params[i].first;
        }
        output << ") {\n" << function_defs[idx] << "}\n\n";
    }
    for (std::size_t i = 0; i < task_bodies.size(); ++i) {
        output << "static void *ran_worker_" << i << "(void *arg) {\n    (void)arg;\n";
        output << task_bodies[i] << "    return NULL;\n}\n\n";
    }
    output << "int main(int argc, char **argv) {\n    rn_set_arguments(argc, argv);\n";
    for (std::size_t i = 0; i < task_bodies.size(); ++i) output << "    rn_task ran_task_" << i << " = {0};\n";
    if (!task_bodies.empty()) output << "    int ran_exit_code = 0;\n";
    output << global_inits.str();
    output << main_body.str();
    if (!task_bodies.empty()) {
        output << "ran_join: ;\n";
        for (std::size_t i = 0; i < task_bodies.size(); ++i)
            output << "    if (rn_await(&ran_task_" << i << ") != 0) ran_exit_code = 1;\n";
        for (const auto& global_arr : global_array_names)
            output << "    rn_array_release(" << global_arr << ");\n";
        output << "    return ran_exit_code;\n";
    } else {
        for (const auto& global_arr : global_array_names)
            output << "    rn_array_release(" << global_arr << ");\n";
        output << "    return 0;\n";
    }
    output << "}\n";
    if (!output) throw std::runtime_error("ошибка записи C-кода");
    return 0;
}

int main(int argc, char** argv) {
    if (argc != 4) {
        std::cerr << "Использование: singularity --singularity <input.ir> <output.s> | --c <input.ir> <output.c>\n";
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
