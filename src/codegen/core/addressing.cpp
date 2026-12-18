#include "core.h"
#include "../../parser/ast/accessSpecifier.h"
#include "../../parser/ast/arraydeclare.h"
#include "../../parser/ast/expressions.h"
#include "../../parser/ast/literals.h"

namespace codegen {

StorageLocation Core::resolveIdentifier(const std::string& name) {
    auto stop = name.size();
    while (true) {
        auto prefix = name.substr(0, stop);
        if (prefix == "super" && !fn.selfRef.empty()) prefix = fn.selfRef;
        if (const auto* slot = findStorage(prefix)) {
            auto result = *slot;
            while (stop < name.size()) {
                const auto start = stop + 1;
                stop = name.find('.', start);
                result = resolveField(result, name.substr(start, stop - start));
            }
            return result;
        }
        if (stop == 0) break;
        stop = name.rfind('.', stop - 1);
        if (stop == std::string::npos) break;
    }
    throw std::invalid_argument("unknown storage: " + name);
}

StorageLocation Core::resolveField(const StorageLocation& base, const std::string& field) {
    if (base.type.kind != TypeKind::Class) throw std::invalid_argument("cannot select field " + field + " on " + base.type.beryType);
    const auto& layout = mod.classLayouts.at(base.type.beryType);
    auto found = layout.fieldIndex.find(field);
    if (found == layout.fieldIndex.end() || found->second < 0 || layout.llvmStructType.empty())
        throw std::invalid_argument("unresolved class field: " + base.type.beryType + "." + field);

    const auto index = static_cast<std::size_t>(found->second);
    const auto& info = layout.fields.at(index);
    const auto* decl = index < layout.fieldInitializers.size()? layout.fieldInitializers[index] : nullptr;
    TypeInfo type;
    if (decl && decl->type == NodeType::ARRAY_DECL) {
        const auto& array = static_cast<const ArrayDeclNode&>(*decl);
        type = arrayType(array.elementType, array.dimensions);
    } else {
        type = resolveType(info.first);
    }

    const auto object = loadValue(base);
    requirePointer(object.type.llvmType, object.reg);
    const auto ptr = llvm.__emitFieldGEP(layout.llvmStructType, object.reg, found->second, out);
    return {StorageKind::Field, type, ptr, {}, {}};
}

StorageLocation Core::resolveArrayElement(const StorageLocation& base, const std::vector<IRValue>& indices) {
    requireOpenBlock();
    const auto& type = base.type;
    const auto element = elementType(type);
    if (type.kind == TypeKind::DynamicArray) {
        if (indices.size() != 1) throw std::invalid_argument("dynamic array requires one index");
        const auto array = loadValue(base);
        requirePointer("i8*", array.reg);
        const auto index = convertIndex(indices.front());
        trapIf(llvm.__emitBinaryOp("<", "i64", false, index.reg, "0", out));
        return {StorageKind::DynamicArrayElement, element, {}, array.reg, index.reg};
    }

    if (base.address.empty() || indices.empty() || indices.size() != type.dimensions.size())
        throw std::invalid_argument("fixed array rank mismatch");
    std::vector<Operand> path = {{"i32", "0"}};
    for (std::size_t i = 0; i < indices.size(); ++i) {
        const auto index = convertIndex(indices[i]);
        const auto invalid = llvm.__uniqueReg();
        out << "    " << invalid << " = icmp uge i64 " << index.reg << ", " << type.dimensions[i] << "\n";
        trapIf(invalid);
        path.emplace_back("i64", index.reg);
    }
    const auto ptr = llvm.__emitTypedGEP(type.llvmType, base.address, path, true, out);
    return {StorageKind::FixedArrayElement, element, ptr, {}, {}};
}

StorageLocation Core::resolveLocation(const ASTNode& node, const IndexEmitter& evaluate) {
    if (node.type == NodeType::IDENT)
        return resolveIdentifier(static_cast<const IdentNode&>(node).name);
    if (node.type != NodeType::INDEX_EXPR || !evaluate)
        throw std::invalid_argument("expected a writable identifier or an index with an emitter");

    const auto& indexed = static_cast<const IndexExprNode&>(node);
    const auto base = resolveIdentifier(indexed.name);
    std::vector<IRValue> indices;
    indices.reserve(indexed.indices.size());
    for (const auto& expr : indexed.indices) {
        if (!expr) throw std::invalid_argument("missing index expression");
        indices.push_back(evaluate(expr.get()));
    }
    auto result = resolveArrayElement(base, indices);
    for (const auto& field : indexed.memberChain) result = resolveField(result, field);
    return result;
}

}
