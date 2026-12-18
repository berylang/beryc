#include "memory.h"

namespace codegen::memory {
namespace {
IRValue copyObject(LLVMHelper& llvm,Core& core,std::ostream& out,const ClassLayout& layout,const IRValue& source) {
    const auto result=allocateObject(llvm,core,out,source.type,layout);
    const auto from=llvm.__emitBitcast(source.type.llvmType,source.reg,"i8*",out);
    const auto to=llvm.__emitBitcast(result.type.llvmType,result.reg,"i8*",out);
    llvm.__declareExternFn("i8*","memcpy",{"i8*","i8*","i64"});
    llvm.__emitCall("i8*","memcpy",{{"i8*",to},{"i8*",from},{"i64",std::to_string(layout.instanceSize)}},out);
    return result;
}
}

IRValue copy(LLVMHelper& llvm,Core& core,std::ostream& out,const ModuleContext& module,const IRValue& value) {
    const auto& type=value.type;
    if (type.kind!=TypeKind::Class&&type.kind!=TypeKind::String) {throw std::invalid_argument("Expected a class or string for copy");}
    if (value.reg=="null") {return value;}
    const auto duplicate=llvm.__uniqueLabel("copy_value");
    const auto done=llvm.__uniqueLabel("copy_done");
    core.enterScope();
    const auto slot=pin(llvm,core,value);
    const auto valid=llvm.__emitBinaryOp("!=",type.llvmType,false,value.reg,"null",out);
    core.branchIf({valid,core.resolveType("bool")},duplicate,done);
    core.beginBlock(duplicate);
    if (type.kind==TypeKind::String) {core.storeValue(slot,{core.callRuntime(RuntimeFunction::StringCopy,{{"i8*",value.reg}}),type});}
    else {core.storeValue(slot,copyObject(llvm,core,out,module.classLayouts.at(type.beryType),value));}
    core.branch(done);
    core.beginBlock(done);
    const auto result=core.loadValue(slot);
    core.leaveScope();
    return result;
}
}
