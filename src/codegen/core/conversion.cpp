#include "core.h"

namespace codegen {

IRValue Core::toString(const IRValue& value) {
    RuntimeFunction id;
    switch (value.type.kind) {
        case TypeKind::Int:    id = RuntimeFunction::ToStringInt; break;
        case TypeKind::BigInt: id = RuntimeFunction::ToStringBigInt; break;
        case TypeKind::Float:  id = RuntimeFunction::ToStringFloat; break;
        case TypeKind::Double: id = RuntimeFunction::ToStringDouble; break;
        case TypeKind::Char:   id = RuntimeFunction::ToStringChar; break;
        case TypeKind::Bool:   id = RuntimeFunction::ToStringBool; break;
        default: throw std::invalid_argument("cannot stringify " + value.type.beryType);
    }
    return {callRuntime(id, {{value.type.llvmType, value.reg}}), resolveType("string")};
}

IRValue Core::convertValue(const IRValue& value, const TypeInfo& target) {
    requireOpenBlock();
    const auto& src = value.type;
    if (value.reg.empty() || src.kind == TypeKind::Unknown || target.kind == TypeKind::Unknown ||
        src.kind == TypeKind::Void || target.kind == TypeKind::Void)
        throw std::invalid_argument("conversion requires concrete non-void types");

    if (src.beryType == target.beryType && src.llvmType == target.llvmType)
        return {value.reg, target};
    if (target.kind == TypeKind::String) return toString(value);

    const auto& from = src.llvmType;
    const auto& to = target.llvmType;
    if (src.kind == TypeKind::Class && target.kind == TypeKind::Class) {
        std::string owner = src.beryType;
        for (std::size_t n = 0; !owner.empty() && n < mod.classLayouts.size(); ++n) {
            owner = mod.classLayouts.at(owner).parentName;
            if (owner == target.beryType)
                return {llvm.__emitBitcast(from, value.reg, to, out), target};
        }
    }

    const bool fromBool = src.kind == TypeKind::Bool;
    const bool toBool = target.kind == TypeKind::Bool;
    if ((!isNumericType(src.kind) && !fromBool) || (!isNumericType(target.kind) && !toBool))
        throw std::invalid_argument("invalid conversion from " + src.beryType + " to " + target.beryType);

    if (from == to) return {value.reg, target}; 
    const bool fromFP = isFloatingType(src.kind);
    const bool toFP = isFloatingType(target.kind);
    if (toBool) {
        const auto reg = llvm.__uniqueReg();
        out << "    " << reg << " = " << (fromFP ? "fcmp une " : "icmp ne ") << from << " " << value.reg << (fromFP ? ", 0.0\n" : ", 0\n");
        return {reg, target};
    }

    const bool unsignedSource = fromBool || src.kind == TypeKind::Char;
    std::string instruction;
    if (fromFP && toFP) instruction = src.size < target.size ? "fpext" : "fptrunc";
    else if (fromFP) instruction = target.kind == TypeKind::Char ? "fptoui" : "fptosi";
    else if (toFP) instruction = unsignedSource ? "uitofp" : "sitofp";
    else if (src.size < target.size) instruction = unsignedSource ? "zext" : "sext";
    else instruction = "trunc";

    return {llvm.__emitConvert(instruction, from, value.reg, to, out), target};
}

IRValue Core::convertIndex(const IRValue& index) {
    if (!isIntegerType(index.type.kind)) throw std::invalid_argument("array index must be an integer");
    return convertValue(index, resolveType("bigint"));
}

std::pair<IRValue, IRValue> Core::promoteOperands(const IRValue& a, const IRValue& b) {
    const auto x = a.type.kind;
    const auto y = b.type.kind;
    if (!isNumericType(x) || !isNumericType(y))
        throw std::invalid_argument("numeric promotion requires two numbers");
    const auto target = resolveType(
        x == TypeKind::Double || y == TypeKind::Double ? "double" :
        x == TypeKind::Float  || y == TypeKind::Float  ? "float" :
        x == TypeKind::BigInt || y == TypeKind::BigInt ? "bigint" :
        x == TypeKind::Char && y == TypeKind::Char ? "char" : "int");
    return {convertValue(a, target), convertValue(b, target)};
}

}
