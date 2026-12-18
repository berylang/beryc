#include "statements.h"

namespace codegen {
IRValue StatementEmitter::condition(const ASTNode& node) {
    return expressions.emit(node,core.resolveType("bool"));
}

void StatementEmitter::conditional(const IfStmtNode& node) {
    if (!node.conditions||!node.ifBranch) {throw std::invalid_argument("Incomplete if statement");}
    const auto yes=llvm.__uniqueLabel("if_then");
    const auto end=llvm.__uniqueLabel("if_end");
    const auto no=node.elseBranch?llvm.__uniqueLabel("if_else"):end;
    core.branchIf(condition(*node.conditions),yes,no);
    core.beginBlock(yes);
    block(node.ifBranch->statements);
    const bool fromYes=fallThrough(end);
    bool fromNo=true;
    if (node.elseBranch) {
        core.beginBlock(no);
        emit(*node.elseBranch);
        fromNo=fallThrough(end);
    }
    if (fromYes||fromNo) {core.beginBlock(end);}
}
}
