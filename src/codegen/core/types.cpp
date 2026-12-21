#include "core.h"
#include "../../sema/builtin_types.h"

#include <limits>

namespace codegen {

bool isIntegerType(TypeKind kind) {
    return kind == TypeKind::Int || kind == TypeKind::BigInt || kind == TypeKind::Char;
}

bool isFloatingType(TypeKind kind) {
    return kind == TypeKind::Float || kind == TypeKind::Double;
}

bool isNumericType(TypeKind kind) {
    return isIntegerType(kind) || isFloatingType(kind);
}

TypeInfo Core::resolveType(const std::string& name) const {
    TypeInfo t;
    t.beryType = name;
    if (name == "void") {
        t.kind = TypeKind::Void;
        t.llvmType = "void";
        return t;
    }

    if (name == "int") t.kind = TypeKind::Int;
    else if (name == "bigint") t.kind = TypeKind::BigInt;
    else if (name == "bool") t.kind = TypeKind::Bool;
    else if (name == "char") t.kind = TypeKind::Char;
    else if (name == "float") t.kind = TypeKind::Float;
    else if (name == "double") t.kind = TypeKind::Double;
    else if (name == "string") t.kind = TypeKind::String;
    else if (name.compare(0, 6, "array<") == 0 && name.back() == '>') {
        t.kind = TypeKind::DynamicArray;
        t.elementType = name.substr(6, name.size() - 7);
        if (resolveType(t.elementType).kind == TypeKind::Void) throw std::invalid_argument("array element cannot be void");
    } else if (mod.classLayouts.count(name)) {
        t.kind = TypeKind::Class;
        const auto& layout = mod.classLayouts.at(name);
        t.llvmType = llvm.__pointerType(layout.llvmStructType.empty() ? llvm.__structTypeName(name) : layout.llvmStructType);
    } else {
        std::string base;
        std::vector<std::string> args;
        if (!parseBuiltinType(name, base, args) || args.size() != BUILTIN_TYPES.at(base).arity) throw std::invalid_argument("unresolved Bery type: " + name);
        for (const auto& arg : args)
            if (resolveType(arg).kind == TypeKind::Void) throw std::invalid_argument("void type argument in " + name);
        t.kind = TypeKind::Builtin;
    }

    if (t.llvmType.empty()) t.llvmType = llvm.__llvmType(name);
    if (t.llvmType.empty()) throw std::logic_error("missing LLVM type for " + name);
    t.isPointer = t.llvmType.back() == '*';
    t.isHeapTracked = t.isPointer;
    t.size = t.isPointer || t.kind == TypeKind::Double || t.kind == TypeKind::BigInt ? 8 : (t.kind == TypeKind::Bool ? 1 : 4);
    t.alignment = static_cast<std::size_t>(llvm.__alignOf(t.llvmType));
    return t;
}

TypeInfo Core::arrayType(const std::string& element, const std::vector<int>& dims) const {
    if (dims.size() == 1 && dims.front() == -1) return resolveType(llvm.__arrayBeryType(element));

    const auto item = resolveType(element);
    if (dims.empty() || item.kind == TypeKind::Void) throw std::invalid_argument("invalid fixed array type");

    TypeInfo t;
    t.kind = TypeKind::FixedArray;
    t.elementType = element;
    t.dimensions = dims;
    t.alignment = item.alignment;
    t.size = item.size;
    for (const int n : dims) {
        if (n <= 0) throw std::invalid_argument("unresolved or invalid array extent");
        const auto extent = static_cast<std::size_t>(n);
        if (t.size > std::numeric_limits<std::size_t>::max() / extent) throw std::overflow_error("fixed array size overflow");
        t.size *= extent;
    }
    t.beryType = llvm.__arrayTypeSignature(element, static_cast<int>(dims.size()));
    t.llvmType = llvm.__nestedArrayType(item.llvmType, dims);
    return t;
}

TypeInfo Core::elementType(const TypeInfo& array) const {
    if (array.kind != TypeKind::FixedArray && array.kind != TypeKind::DynamicArray)
        throw std::invalid_argument("expected array, got " + array.beryType);
    return resolveType(array.elementType);
}

}