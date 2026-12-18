#include "core.h"

#include <unordered_map>

namespace codegen {
namespace {

struct Signature {
    std::string name;
    std::string result;
    std::vector<std::string> parameters;
};

using Fn = RuntimeFunction;

const Signature& signature(Fn id) {
    static const std::unordered_map<Fn, Signature> table = {
        {Fn::Startup,         {"bery_runtime_startup", "void", {}}},
        {Fn::Shutdown,        {"bery_runtime_shutdown", "void", {}}},
        {Fn::SetGC,           {"bery_runtime_set_gc", "void", {"i1"}}},
        {Fn::Alloc,           {"bery_alloc", "i8*", {"i64", "i32"}}},
        {Fn::ObjectDestroy,   {"bery_object_destroy", "void", {"i8*"}}},
        {Fn::TypeRegister,    {"bery_type_register", "i32", {"i8*", "i64", "i8*", "i64", "i8*"}}},
        {Fn::PushRoot,        {"bery_gc_push_root", "void", {"i8**"}}},
        {Fn::PopRoot,         {"bery_gc_pop_root", "void", {}}},
        {Fn::ArrayNew,        {"bery_array_new", "i8*", {"i64"}}},
        {Fn::ArrayLength,     {"bery_array_length", "i64", {"i8*"}}},
        {Fn::ArrayGet,        {"bery_array_get", "i8*", {"i8*", "i64"}}},
        {Fn::ArraySet,        {"bery_array_set", "void", {"i8*", "i64", "i8*"}}},
        {Fn::ArrayPush,       {"bery_array_push", "void", {"i8*", "i8*"}}},
        {Fn::ArrayPop,        {"bery_array_pop", "i8*", {"i8*"}}},
        {Fn::ArrayInsert,     {"bery_array_insert", "void", {"i8*", "i64", "i8*"}}},
        {Fn::ArrayRemove,     {"bery_array_remove", "void", {"i8*", "i64"}}},
        {Fn::StringLiteral,   {"bery_string_from_literal", "i8*", {"i8*"}}},
        {Fn::StringCopy,      {"bery_string_copy", "i8*", {"i8*"}}},
        {Fn::StringConcat,    {"bery_string_concat", "i8*", {"i8*", "i8*"}}},
        {Fn::StringEquals,    {"bery_string_equals", "i1", {"i8*", "i8*"}}},
        {Fn::StringLength,    {"bery_string_length", "i64", {"i8*"}}},
        {Fn::StringCharAt,    {"bery_string_char_at", "i32", {"i8*", "i64"}}},
        {Fn::StringSubstring, {"bery_string_substring", "i8*", {"i8*", "i64", "i64"}}},
        {Fn::ToStringInt,     {"bery_to_string_int", "i8*", {"i32"}}},
        {Fn::ToStringBigInt,  {"bery_to_string_bigint", "i8*", {"i64"}}},
        {Fn::ToStringFloat,   {"bery_to_string_float", "i8*", {"float"}}},
        {Fn::ToStringDouble,  {"bery_to_string_double", "i8*", {"double"}}},
        {Fn::ToStringChar,    {"bery_to_string_char", "i8*", {"i32"}}},
        {Fn::ToStringBool,    {"bery_to_string_bool", "i8*", {"i1"}}},
        {Fn::Trap,            {"llvm.trap", "void", {}}}
    };
    return table.at(id);
}

}

std::string Core::callRuntime(RuntimeFunction id, const std::vector<Operand>& args) {
    requireOpenBlock();
    const auto& sig = signature(id);
    if (args.size() != sig.parameters.size())
        throw std::invalid_argument("wrong argument count for " + sig.name);
    for (std::size_t i = 0; i < args.size(); ++i) {
        if (args[i].first != sig.parameters[i] || args[i].second.empty())
            throw std::invalid_argument(sig.name + ": invalid argument " + std::to_string(i));
    }
    llvm.__declareExternFn(sig.result, sig.name, sig.parameters);
    return llvm.__emitCall(sig.result, sig.name, args, out);
}

void Core::trapIf(const std::string& condition) {
    const auto fail = llvm.__uniqueLabel("check_failed");
    const auto pass = llvm.__uniqueLabel("check_ok");
    branchIf({condition, resolveType("bool")}, fail, pass);
    beginBlock(fail);
    callRuntime(RuntimeFunction::Trap);
    out << "    unreachable\n";
    fn.blockTerminated = true;
    beginBlock(pass);
}

void Core::requirePointer(const std::string& type, const std::string& value) {
    requireOpenBlock();
    if (type.empty() || type.back() != '*' || value.empty()) throw std::invalid_argument("expected pointer operand");
    trapIf(llvm.__emitBinaryOp("==", type, false, value, "null", out));
}

}