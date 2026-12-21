#include "memory.h"

namespace codegen {
StorageLocation memory::pin(LLVMHelper& llvm,Core& core,const IRValue& value) {
    const auto& type=value.type;
    if (!type.isHeapTracked||!type.isPointer||value.reg.empty()) {throw std::invalid_argument("Expected a managed pointer");}
    return core.declareParameter(llvm.__uniqueLabel("$pin"),value);
}

void Core::pushRoot(const std::string& type,const std::string& address) {
    requireOpenBlock();
    if (type.empty()||type.back()!='*'||address.empty()) {throw std::invalid_argument("Root requires a pointer slot");}
    const auto slot=type=="i8*"?address:llvm.__emitBitcast(type+"*",address,"i8**",out);
    callRuntime(RuntimeFunction::PushRoot,{{"i8**",slot}});
}

void Core::repeat(std::size_t count,const std::function<void(const std::string&)>& body) {
    if (count<=8) {
        for (std::size_t i=0;i<count;++i) {body(std::to_string(i));}
        return;
    }
    const auto pre=llvm.__uniqueLabel("roots_pre");
    const auto loop=llvm.__uniqueLabel("roots_loop");
    const auto done=llvm.__uniqueLabel("roots_done");
    const auto index=llvm.__uniqueReg();
    const auto next=llvm.__uniqueReg();
    branch(pre);
    beginBlock(pre);
    branch(loop);
    beginBlock(loop);
    out<<"    "<<index<<" = phi i64 [ 0, %"<<pre<<" ], [ "<<next<<", %"<<loop<<" ]\n";
    body(index);
    out<<"    "<<next<<" = add i64 "<<index<<", 1\n";
    const auto last=llvm.__emitBinaryOp("==","i64",false,next,std::to_string(count),out);
    branchIf({last,resolveType("bool")},done,loop);
    beginBlock(done);
}

void Core::registerRoot(const StorageLocation& slot) {
    requireOpenBlock();
    if (fn.scopes.empty()||slot.address.empty()) {throw std::logic_error("Root requires a scope and a storage address");}
    const auto& type=slot.type;
    if (type.kind==TypeKind::FixedArray) {
        const auto item=elementType(type);
        if (!item.isHeapTracked) {return;}
        if (!item.size||!type.size||type.size%item.size) {throw std::logic_error("Invalid managed array size");}
        const auto count=type.size/item.size;
        const auto flat=llvm.__emitBitcast(type.llvmType+"*",slot.address,item.llvmType+"*",out);
        const auto rootElement=[&](const std::string& index) {
            const auto ptr=llvm.__emitTypedGEP(item.llvmType,flat,{{"i64",index}},true,out);
            pushRoot(item.llvmType,ptr);
        };
        repeat(count,rootElement);
        fn.scopes.back().gcRootCount+=count;
        return;
    }
    if (!type.isHeapTracked) {throw std::logic_error("Expected managed storage");}
    pushRoot(type.llvmType,slot.address);
    ++fn.scopes.back().gcRootCount;
}

void Core::popRoots(std::size_t count) {
    repeat(count,[&](const std::string&) {callRuntime(RuntimeFunction::PopRoot);});
}

void Core::emitCleanupUntil(std::size_t depth) {
    requireOpenBlock();
    if (depth>fn.scopes.size()) {throw std::logic_error("Invalid cleanup depth");}
    for (auto i=fn.scopes.size();i>depth;--i) {popRoots(fn.scopes[i-1].gcRootCount);}
}
}
