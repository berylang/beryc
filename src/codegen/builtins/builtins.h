#pragma once
#include "../expressions/expressions.h"
#include "../../bre/include/bery_slot.h"

namespace codegen::builtins {
struct ElementSlot {
    TypeInfo type;
    BeryElementKind kind;
    std::string suffix;
};

struct RuntimeType {
    TypeInfo value;
    TypeInfo storage;
    std::string llvmType() const;
};

ElementSlot elementSlot(const TypeInfo& type);
RuntimeType runtimeType(const std::string& name,const ElementSlot& slot,const Core& core);
Operand encode(const IRValue& value,const RuntimeType& type,Core& core,LLVMHelper& llvm,std::ostream& out);
IRValue decode(const std::string& reg,const RuntimeType& type,Core& core,LLVMHelper& llvm,std::ostream& out);
IRValue stringLength(Core& core,const IRValue& text);
IRValue characterAt(Core& core,const IRValue& text,const IRValue& index);
}
