#include "builtins.h"

namespace codegen::builtins {
ElementSlot elementSlot(const TypeInfo& type) {
    if (type.kind==TypeKind::String) {return {type,BERY_ELEM_STRING,"_ptr"};}
    if (type.isPointer) {return {type,BERY_ELEM_POINTER,"_ptr"};}
    if (isFloatingType(type.kind)) {return {type,BERY_ELEM_FLOAT,"_f64"};}
    if (isIntegerType(type.kind)||type.kind==TypeKind::Bool) {return {type,BERY_ELEM_INT,"_i64"};}
    throw std::invalid_argument("Unsupported container element: "+type.beryType);
}

std::string RuntimeType::llvmType() const {
    return value.isPointer?"i8*":storage.llvmType;
}

RuntimeType runtimeType(const std::string& name,const ElementSlot& slot,const Core& core) {
    const bool element=name=="{T}";
    const auto type=element?slot.type:core.resolveType(name.empty()?"void":name);
    if (type.isPointer||type.kind==TypeKind::Void) {return {type,type};}
    if (element) {return {type,core.resolveType(slot.kind==BERY_ELEM_FLOAT?"double":"bigint")};}
    if (type.kind==TypeKind::Int) {return {type,core.resolveType("bigint")};}
    if (type.kind==TypeKind::Bool) {return {type,core.resolveType("int")};}
    return {type,type};
}

Operand encode(const IRValue& value,const RuntimeType& type,Core& core,LLVMHelper& llvm,std::ostream& out) {
    if (value.type.beryType!=type.value.beryType||value.type.kind==TypeKind::Void) {throw std::invalid_argument("Unexpected container argument type: "+value.type.beryType);}
    const auto wire=type.llvmType();
    if (value.type.llvmType==wire||value.reg=="null") {return {wire,value.reg};}
    if (value.type.isPointer) {return {wire,llvm.__emitBitcast(value.type.llvmType,value.reg,wire,out)};}
    return {wire,core.convertValue(value,type.storage).reg};
}

IRValue decode(const std::string& reg,const RuntimeType& type,Core& core,LLVMHelper& llvm,std::ostream& out) {
    if (type.value.kind==TypeKind::Void) {return core.defaultValue(type.value);}
    const auto wire=type.llvmType();
    if (type.value.llvmType==wire) {return {reg,type.value};}
    if (type.value.isPointer) {return {llvm.__emitBitcast(wire,reg,type.value.llvmType,out),type.value};}
    return core.convertValue({reg,type.storage},type.value);
}
}
