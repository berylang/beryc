#include "expressions.h"

namespace codegen {
IRValue Expressions::assignment(const AssignmentExprNode& node) {
    if (!node.target||!node.value) {throw std::invalid_argument("Incomplete assignment");}
    const auto target=location(*node.target);
    const auto& type=target.type;
    if (type.kind==TypeKind::FixedArray) {throw std::invalid_argument("Cannot assign a whole fixed array");}
    IRValue result;
    if (node.op=="=") {
        result=valueFor(*node.value,type);
        if (type.kind==TypeKind::String) {result=copyString(result);}
    } else {
        if (node.op.size()<2||node.op.back()!='=') {throw std::invalid_argument("Invalid assignment: "+node.op);}
        const auto previous=keep(core.loadValue(target));
        const auto incoming=emit(*node.value,type);
        const auto op=node.op.substr(0,node.op.size()-1);
        result=convert(operation(op,previous,incoming),type);
    }
    core.storeValue(target,result);
    return result;
}
}
