#pragma once
#include "../core/core.h"

namespace codegen::memory {
StorageLocation pin(LLVMHelper& llvm,Core& core,const IRValue& value);
IRValue allocateObject(LLVMHelper& llvm,Core& core,std::ostream& out,const TypeInfo& type,const ClassLayout& layout);
IRValue allocateArray(Core& core,const TypeInfo& type,std::size_t count);
void writeElement(LLVMHelper& llvm,Core& core,std::ostream& out,RuntimeFunction operation,const std::string& array,const std::string& index,const IRValue& value);
IRValue copy(LLVMHelper& llvm,Core& core,std::ostream& out,const ModuleContext& module,const IRValue& value);
}
