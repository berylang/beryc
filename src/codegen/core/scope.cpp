#include "core.h"

namespace codegen {

void Core::requireOpenBlock() const {
    if (fn.blockTerminated) {throw std::logic_error("instruction after block terminator");}
}

void Core::enterScope() {
    requireOpenBlock();
    fn.scopes.emplace_back();
}

void Core::leaveScope() {
    if (fn.scopes.empty()) {throw std::logic_error("no active scope");}
    if (!fn.blockTerminated) {popRoots(fn.scopes.back().gcRootCount);}
    fn.scopes.pop_back();
}

void Core::pushLoopTargets(const std::string& end, const std::string& next) {
    if (end.empty() || next.empty()) {throw std::invalid_argument("missing loop label");}
    fn.control.breakTargets.push_back({end, fn.scopes.size()});
    fn.control.continueTargets.push_back({next, fn.scopes.size()});
}

void Core::popLoopTargets() {
    if (fn.control.breakTargets.empty() || fn.control.continueTargets.empty()) {throw std::logic_error("no active loop");}
    fn.control.breakTargets.pop_back();
    fn.control.continueTargets.pop_back();
}

void Core::pushSwitchTarget(const std::string& end) {
    if (end.empty()) {throw std::invalid_argument("missing switch label");}
    fn.control.breakTargets.push_back({end, fn.scopes.size()});
}

void Core::popSwitchTarget() {
    if (fn.control.breakTargets.size() <= fn.control.continueTargets.size()) {throw std::logic_error("no active switch");}
    fn.control.breakTargets.pop_back();
}

void Core::jumpTo(const ControlTarget& target) {
    emitCleanupUntil(target.scopeDepth);
    branch(target.label);
}

void Core::emitBreak() {
    if (fn.control.breakTargets.empty()) {throw std::logic_error("break outside loop or switch");}
    jumpTo(fn.control.breakTargets.back());
}

void Core::emitContinue() {
    if (fn.control.continueTargets.empty()) {throw std::logic_error("continue outside loop");}
    jumpTo(fn.control.continueTargets.back());
}

void Core::emitReturn(const std::optional<IRValue>& value) {
    requireOpenBlock();
    if (!fn.function) {throw std::logic_error("missing active function signature");}
    const auto& name = fn.function->returnType;
    const auto result = resolveType(name.empty() ? "void" : name);
    if (value.has_value() != (result.kind != TypeKind::Void)) {throw std::invalid_argument("return value does not match function signature");}
    const auto reg = value ? convertValue(*value, result).reg : std::string{};
    emitCleanupUntil(0);
    llvm.__emitReturn(result.llvmType, reg, out);
    fn.blockTerminated = true;
}

void Core::beginBlock(const std::string& label) {
    if (!fn.blockTerminated || label.empty()) {throw std::logic_error("expected a terminated predecessor and a new label");}
    llvm.__emitLabel(label, out);
    fn.blockTerminated = false;
}

void Core::branch(const std::string& label) {
    requireOpenBlock();
    if (label.empty()) {throw std::invalid_argument("missing branch label");}
    llvm.__emitBr(label, out);
    fn.blockTerminated = true;
}

void Core::branchIf(const IRValue& condition, const std::string& yes, const std::string& no) {
    requireOpenBlock();
    if (condition.type.kind != TypeKind::Bool || condition.reg.empty() || yes.empty() || no.empty()) {throw std::invalid_argument("conditional branch needs a bool and two labels");}
    llvm.__emitCondBr(condition.reg, yes, no, out);
    fn.blockTerminated = true;
}

}
