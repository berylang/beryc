#include "expressions.h"
#include "../builtins/builtins.h"

namespace codegen {
StorageLocation Expressions::location(const ASTNode& node) {
    if (node.type==NodeType::IDENT) {return resolve(static_cast<const IdentNode&>(node).name);}
    if (node.type!=NodeType::INDEX_EXPR) {throw std::invalid_argument("Expected a writable expression");}
    const auto& item=static_cast<const IndexExprNode&>(node);
    return indexed(resolve(item.name),item);
}

StorageLocation Expressions::indexed(const StorageLocation& base,const IndexExprNode& node) {
    auto target=elementAt(base,node.indices);
    for (const auto& field:node.memberChain) {target=core.resolveField(target,field);}
    return target;
}

IRValue Expressions::index(const IndexExprNode& node) {
    const auto base=resolve(node.name);
    if (base.type.kind!=TypeKind::String) {return core.loadValue(indexed(base,node));}
    checkCount(node.indices,1,"string index");
    if (!node.memberChain.empty()) {throw std::invalid_argument("Invalid character member");}
    const auto value=keep(core.loadValue(base));
    requirePointer(value);
    return builtins::characterAt(core,value,emit(*node.indices.front()));
}
}
