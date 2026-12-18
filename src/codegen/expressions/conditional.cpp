#include "expressions.h"

namespace codegen {
IRValue Expressions::select(const IRValue& condition,const TypeInfo& type,const std::function<IRValue()>& yes,const std::function<IRValue()>& no) {
    if (condition.type.kind!=TypeKind::Bool||type.kind==TypeKind::Void) {throw std::invalid_argument("Invalid conditional expression");}
    const auto left=llvm.__uniqueLabel("expr_true");
    const auto right=llvm.__uniqueLabel("expr_false");
    const auto merge=llvm.__uniqueLabel("expr_merge");
    core.branchIf(condition,left,right);
    const auto arm=[&](const std::string& label,const std::function<IRValue()>& evaluateArm) {
        core.beginBlock(label);
        core.enterScope();
        const auto result=convert(evaluateArm(),type);
        core.leaveScope();
        const auto exit=llvm.__uniqueLabel("expr_exit");
        core.branch(exit);
        core.beginBlock(exit);
        core.branch(merge);
        return "[ "+result.reg+", %"+exit+" ]";
    };
    const auto a=arm(left,yes);
    const auto b=arm(right,no);
    core.beginBlock(merge);
    const auto reg=llvm.__uniqueReg();
    out<<"    "<<reg<<" = phi "<<type.llvmType<<" "<<a<<", "<<b<<"\n";
    return {reg,type};
}

IRValue Expressions::logical(const BinaryExprNode& node) {
    const auto type=core.resolveType("bool");
    const auto left=emit(*node.left,type);
    const auto right=[&]() {return emit(*node.right,type);};
    if (node.optr=="&&") {return select(left,type,right,[&]() {return IRValue{"0",type};});}
    return select(left,type,[&]() {return IRValue{"1",type};},right);
}

IRValue Expressions::ternary(const TernaryExprNode& node) {
    if (!node.condition||!node.trueExpr||!node.falseExpr) {throw std::invalid_argument("Incomplete ternary");}
    const auto test=emit(*node.condition,core.resolveType("bool"));
    const auto type=core.resolveType(node.resolvedType);
    return select(test,type,[&]() {return emit(*node.trueExpr,type);},[&]() {return emit(*node.falseExpr,type);});
}

IRValue Expressions::between(const BetweenExprNode& node) {
    if (!node.value||!node.lower||!node.upper) {throw std::invalid_argument("Incomplete range test");}
    const auto type=core.resolveType(node.resolvedType);
    const auto value=emit(*node.value,type);
    const auto lower=emit(*node.lower,type);
    const auto upper=emit(*node.upper,type);
    const auto a=operation(">=",value,lower);
    const auto b=operation("<=",value,upper);
    auto result=llvm.__emitBinaryOp("&","i1",false,a.reg,b.reg,out);
    if (node.isNegated) {result=llvm.__emitBinaryOp("^","i1",false,result,"1",out);}
    return {result,core.resolveType("bool")};
}
}
