#include "statements.h"

namespace codegen {
void StatementEmitter::selection(const SwitchStmtNode& node) {
    if (!node.condition) {throw std::invalid_argument("Missing switch condition");}
    const auto value=expressions.emit(*node.condition);
    if (!isIntegerType(value.type.kind)) {throw std::invalid_argument("Switch requires int, bigint or char");}
    const auto end=llvm.__uniqueLabel("switch_end");
    const auto fallback=node.hasDefault?llvm.__uniqueLabel("switch_default"):end;
    std::vector<std::string> bodies;
    bodies.reserve(node.cases.size());
    for (std::size_t i=0;i<node.cases.size();++i) {bodies.push_back(llvm.__uniqueLabel("switch_case"));}
    for (std::size_t i=0;i<node.cases.size();++i) {
        const auto& item=node.cases[i];
        if (!item.value) {throw std::invalid_argument("Missing case value");}
        const auto candidate=expressions.emit(*item.value,value.type);
        const bool last=i+1==node.cases.size();
        const auto next=last?fallback:llvm.__uniqueLabel("switch_test");
        core.branchIf(compare("==",value,candidate),bodies[i],next);
        if (!last) {core.beginBlock(next);}
    }
    if (node.cases.empty()) {core.branch(fallback);}
    core.pushSwitchTarget(end);
    bool reachesEnd=!node.hasDefault;
    try {
        for (std::size_t i=0;i<node.cases.size();++i) {
            core.beginBlock(bodies[i]);
            block(node.cases[i].statements);
            fallThrough(i+1<bodies.size()?bodies[i+1]:fallback);
        }
        if (node.hasDefault) {
            core.beginBlock(fallback);
            block(node.defaultBlock);
            reachesEnd=fallThrough(end);
        }
    } catch (...) {
        core.popSwitchTarget();
        throw;
    }
    core.popSwitchTarget();
    beginTarget(end,reachesEnd);
}
}
