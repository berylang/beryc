#include "oop.h"

namespace codegen::oop {
std::string ClassRegistry::destructor(const ClassLayout& layout,std::ostream& body) const {
    if (!layout.hasDestructor) {return "null";}
    const auto& owner=module.classLayouts.at(layout.destructorOwner);
    const auto& signature=module.functions.at(llvm.__mangleDestructor(owner.name));
    if (signature.returnType!="void"||signature.parameterTypes.size()!=1||signature.parameterTypes.front()!=llvm.__pointerType(owner.name)) {throw std::logic_error("Invalid destructor signature: "+owner.name);}
    return llvm.__emitDestructorBitcast(owner.llvmStructType,owner.name,body);
}

IRValue Objects::destroy(const ASTNode& target) {
    const auto release=[&]() {
        std::optional<StorageLocation> slot;
        if (target.type!=NodeType::CALL_EXPR) {slot=expressions.location(target);}
        const auto value=slot?core.loadValue(*slot):expressions.emit(target);
        if (value.type.kind!=TypeKind::Class) {throw std::invalid_argument("delete requires a class object");}
        const auto nonnull=llvm.__emitBinaryOp("!=",value.type.llvmType,false,value.reg,"null",out);
        const auto destroyValue=llvm.__uniqueLabel("delete_object");
        const auto done=llvm.__uniqueLabel("delete_done");
        core.branchIf({nonnull,core.resolveType("bool")},destroyValue,done);
        core.beginBlock(destroyValue);
        if (slot) {
            core.enterScope();
            core.declareParameter(llvm.__uniqueLabel("$delete"),value);
            core.clearStorage(*slot);
            core.leaveScope();
        }
        const auto raw=llvm.__emitBitcast(value.type.llvmType,value.reg,"i8*",out);
        core.callRuntime(RuntimeFunction::ObjectDestroy,{{"i8*",raw}});
        core.branch(done);
        core.beginBlock(done);
        return core.defaultValue(core.resolveType("void"));
    };
    return scoped(release);
}
}
