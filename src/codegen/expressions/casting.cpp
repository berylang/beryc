#include "expressions.h"
#include "../oop/oop.h"

namespace codegen {
IRValue Expressions::convert(const IRValue& value,const TypeInfo& target) {
    if (value.type.kind==TypeKind::Void&&target.kind==TypeKind::Void) {return value;}
    if (value.reg=="null"&&target.isPointer) {return {"null",target};}
    return core.convertValue(value,target);
}

IRValue Expressions::cast(const CastExprNode& node) {
    if (!node.expr) {throw std::invalid_argument("Missing cast operand");}
    const auto target=core.resolveType(node.targetType);
    const auto source=emit(*node.expr);
    return convert(source,target);
}

IRValue Expressions::clone(const IRValue& value) {
    return objects().clone(value);
}
}
