#include "oop.h"
#include "../memory/memory.h"

namespace codegen::oop {
Objects::Objects(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,Core& core,Expressions& expressions,std::ostream& out,Invoke invoke):llvm(llvm),module(module),fn(function),core(core),expressions(expressions),out(out),invoke(std::move(invoke)) {}

IRValue Objects::scoped(const std::function<IRValue()>& action) {
    const auto depth=fn.scopes.size();
    core.enterScope();
    try {
        const auto result=action();
        core.leaveScope();
        return result;
    } catch (...) {
        fn.scopes.resize(depth);
        throw;
    }
}

IRValue Objects::allocate(const TypeInfo& type) {
    if (type.kind!=TypeKind::Class) {throw std::invalid_argument("Expected a class: "+type.beryType);}
    return memory::allocateObject(llvm,core,out,type,module.classLayouts.at(type.beryType));
}

IRValue Objects::clone(const IRValue& value) {
    if (value.type.kind!=TypeKind::Class) {throw std::invalid_argument("Expected class for copy");}
    return memory::copy(llvm,core,out,module,value);
}
}
