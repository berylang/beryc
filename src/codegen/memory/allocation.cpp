#include "memory.h"
#include <algorithm>
#include <limits>

namespace codegen::memory {
IRValue allocateObject(LLVMHelper& llvm,Core& core,std::ostream& out,const TypeInfo& type,const ClassLayout& layout) {
    if (type.kind!=TypeKind::Class||type.beryType!=layout.name) {throw std::invalid_argument("Invalid class allocation: "+type.beryType);}
    if (!layout.instanceSize||layout.llvmStructType.empty()||type.llvmType!=layout.llvmStructType+"*") {throw std::logic_error("Invalid class layout: "+layout.name);}
    const auto id=llvm.__emitLoad("i32",llvm.__globalRef(layout.name,"_typeid"),out);
    const auto raw=core.callRuntime(RuntimeFunction::Alloc,{{"i64",std::to_string(layout.instanceSize)},{"i32",id}});
    return {llvm.__emitBitcast("i8*",raw,type.llvmType,out),type};
}

IRValue allocateArray(Core& core,const TypeInfo& type,std::size_t count) {
    if (type.kind!=TypeKind::DynamicArray||type.llvmType!="i8*"||!type.size) {throw std::invalid_argument("Expected a dynamic array");}
    if (count>std::numeric_limits<std::size_t>::max()/type.size) {throw std::overflow_error("Array capacity overflow");}
    const auto capacity=std::to_string(std::max<std::size_t>(4,count));
    return {core.callRuntime(RuntimeFunction::ArrayNew,{{"i64",capacity}}),type};
}

namespace {
std::string boxElement(LLVMHelper& llvm,std::ostream& out,const IRValue& value) {
    if (!value.type.isHeapTracked) {return llvm.__emitBoxValue(value.type.llvmType,value.reg,out);}
    const auto raw=value.type.llvmType=="i8*"?value.reg:llvm.__emitBitcast(value.type.llvmType,value.reg,"i8*",out);
    llvm.__declareExternFn("i8*","bery_array_box_pointer",{"i8*"});
    return llvm.__emitCall("i8*","bery_array_box_pointer",{{"i8*",raw}},out);
}
}

void writeElement(LLVMHelper& llvm,Core& core,std::ostream& out,RuntimeFunction operation,const std::string& array,const std::string& index,const IRValue& value) {
    const bool push=operation==RuntimeFunction::ArrayPush;
    if (!push&&operation!=RuntimeFunction::ArrayInsert&&operation!=RuntimeFunction::ArraySet) {throw std::invalid_argument("Invalid array write");}
    if (array.empty()||push!=index.empty()||value.reg.empty()||!value.type.size||value.type.size>8||value.type.kind==TypeKind::FixedArray) {throw std::invalid_argument("Invalid boxed array element");}
    const bool indexed=operation==RuntimeFunction::ArraySet;
    if (indexed) {
        const auto type=core.arrayType(value.type.beryType,{-1});
        core.enterScope();
        pin(llvm,core,{array,type});
    }
    const auto box=boxElement(llvm,out,value);
    if (push) {core.callRuntime(operation,{{"i8*",array},{"i8*",box}});}
    else {core.callRuntime(operation,{{"i8*",array},{"i64",index},{"i8*",box}});}
    if (indexed) {core.leaveScope();}
}
}
