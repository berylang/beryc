#include "statements.h"

namespace codegen {
void StatementEmitter::emit(const List& statements) {
    for (const auto& statement:statements) {
        if (fn.blockTerminated) {break;}
        if (!statement) {throw std::invalid_argument("Missing statement in "+fn.irName);}
        emit(*statement);
    }
}

void StatementEmitter::scoped(const Action& action) {
    const auto depth=fn.scopes.size();
    const auto breaks=fn.control.breakTargets.size();
    const auto continues=fn.control.continueTargets.size();
    core.enterScope();
    try {
        action();
        core.leaveScope();
    } catch (...) {
        fn.scopes.resize(depth);
        fn.control.breakTargets.resize(breaks);
        fn.control.continueTargets.resize(continues);
        throw;
    }
}

void StatementEmitter::block(const List& statements) {
    scoped([&]() {emit(statements);});
}

bool StatementEmitter::fallThrough(const std::string& label) {
    if (fn.blockTerminated) {return false;}
    core.branch(label);
    return true;
}

void StatementEmitter::beginTarget(const std::string& label,bool incoming) {
    const bool targeted=jumps.erase(label)!=0;
    if (incoming||targeted) {core.beginBlock(label);}
}
}
