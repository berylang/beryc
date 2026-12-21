#include "statements.h"

namespace codegen {
void StatementEmitter::loop(const BlockNode& body,const Test& test,const Action& prepare,const Update& update,bool post) {
    const auto check=llvm.__uniqueLabel("loop_test");
    const auto start=llvm.__uniqueLabel("loop_body");
    const auto next=update?llvm.__uniqueLabel("loop_update"):check;
    const auto end=llvm.__uniqueLabel("loop_end");
    core.branch(post?start:check);
    if (!post) {
        core.beginBlock(check);
        if (test) {core.branchIf(test(),start,end);}
        else {core.branch(start);}
    }
    core.beginBlock(start);
    if (prepare) {prepare();}
    core.pushLoopTargets(end,next);
    try {
        block(body.statements);
    } catch (...) {
        core.popLoopTargets();
        throw;
    }
    core.popLoopTargets();
    const bool fromBody=fallThrough(next);
    bool reachesEnd=!post&&static_cast<bool>(test);
    if (post||update) {
        beginTarget(next,fromBody);
        if (!fn.blockTerminated) {
            if (post) {
                core.branchIf(test(),start,end);
                reachesEnd=true;
            } else {update(check,end);}
        }
    } else {jumps.erase(next);}
    beginTarget(end,reachesEnd);
}

void StatementEmitter::whileLoop(const ASTNode& test,const BlockNode& body,bool post) {
    loop(body,[&]() {return condition(test);},{},{},post);
}

void StatementEmitter::forLoop(const ForStmtNode& node) {
    if (!node.body) {throw std::invalid_argument("Missing for body");}
    const auto generate=[&]() {
        emit(node.init);
        if (fn.blockTerminated) {return;}
        Test test;
        Update update;
        if (node.condition) {test=[&]() {return condition(*node.condition);};}
        if (!node.update.empty()) {
            update=[&](const std::string& check,const std::string&) {
                emit(node.update);
                fallThrough(check);
            };
        }
        loop(*node.body,test,{},update,false);
    };
    scoped(generate);
}

IRValue StatementEmitter::compare(const std::string& op,const IRValue& left,const IRValue& right) {
    if (left.type.llvmType!=right.type.llvmType) {throw std::logic_error("Mismatched comparison types");}
    const auto reg=llvm.__emitBinaryOp(op,left.type.llvmType,isFloatingType(left.type.kind),left.reg,right.reg,out);
    return {reg,core.resolveType("bool")};
}
}
