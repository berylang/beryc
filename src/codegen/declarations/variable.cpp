#include "declarations.h"

namespace codegen {
Declarations::Declarations(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& target,std::ostringstream* buffer):llvm(llvm),module(module),fn(function),target(target),buffer(buffer),out(buffer?*buffer:target),core(llvm,module,function,out),expressions(llvm,module,function,out) {}

IRValue Declarations::initialValue(const ASTNode& node,const TypeInfo& type) {
    const auto constant=core.extractConstant(node,type);
    if (constant) {return *constant;}
    return expressions.valueFor(node,type);
}

void Declarations::variable(const VarDeclNode& node) {
    const auto type=core.resolveType(node.varType);
    if (type.kind==TypeKind::Void||node.name.empty()) {throw std::invalid_argument("Invalid variable: "+node.name);}
    if (node.isConst&&!node.value) {throw std::invalid_argument("Missing constant initializer: "+node.name);}
    if (node.value) {
        const auto value=initialValue(*node.value,type);
        const auto slot=core.declareLocal(node.name,type);
        core.storeValue(slot,value);
        return;
    }
    const auto slot=core.declareLocal(node.name,type);
    if (!type.isHeapTracked) {core.clearStorage(slot);}
}
}
