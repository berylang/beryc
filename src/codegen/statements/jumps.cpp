#include "statements.h"

namespace codegen {
void StatementEmitter::jump(const ASTNode& node) {
    switch (node.type) {
        case NodeType::BREAK_STMT:
            core.emitBreak();
            jumps.insert(fn.control.breakTargets.back().label);
            return;
        case NodeType::CONTINUE_STMT:
            core.emitContinue();
            jumps.insert(fn.control.continueTargets.back().label);
            return;
        case NodeType::RETURN_STMT: return returnValue(static_cast<const ReturnStmtNode&>(node));
        default: throw std::invalid_argument("Invalid jump statement");
    }
}

void StatementEmitter::returnValue(const ReturnStmtNode& node) {
    if (!fn.function) {throw std::logic_error("Return outside a function");}
    if (!node.value) {return core.emitReturn();}
    const auto& name=fn.function->returnType;
    if (name.empty()||name=="void") {throw std::invalid_argument("Unexpected return value in "+fn.irName);}
    const auto result=expressions.valueFor(*node.value,core.resolveType(name));
    core.emitReturn(result);
}
}
