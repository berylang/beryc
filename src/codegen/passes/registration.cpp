#include "passes.h"

namespace codegen {
void Passes::reserveName(const std::string& name) {
    if (name.empty()||!names.insert(llvm.__safeName(name)).second) {throw std::invalid_argument("Duplicate or empty LLVM symbol: "+name);}
}

void Passes::registerProgram() {
    reserveName("main");
    module.functions.emplace("main",CodeGenFunctionSignature{"int",{}});
    classes.registerClasses(program,[this](const std::string& name) {reserveName(name);});
    for (const auto& node:program.globals) {
        if (node->type==NodeType::FUNC_DEF) {registerFunction(static_cast<FunctionDefNode&>(*node));}
        if (node->type==NodeType::EXTERN_DECL) {registerExtern(static_cast<ExternDeclNode&>(*node));}
    }
}

void Passes::registerFunction(FunctionDefNode& node) {
    if (!node.body) {throw std::invalid_argument("Missing body: "+node.name);}
    auto sig=Declarations::signature(node.returnType,node.parameters);
    core.resolveType(sig.returnType);
    const auto name=llvm.__mangleOverload(node.name,sig.parameterTypes);
    reserveName(name);
    module.functions.emplace(name,std::move(sig));
    definitions.emplace_back(&node,name);
}

void Passes::registerExtern(const ExternDeclNode& node) {
    auto sig=Declarations::signature(node.returnType,node.parameters);
    const auto result=core.resolveType(sig.returnType);
    std::vector<std::string> params;
    for (const auto& param:sig.parameterTypes) {params.push_back(core.resolveType(param).llvmType);}
    reserveName(node.name);
    module.functions.emplace(node.name,std::move(sig));
    llvm.__declareExternFn(result.llvmType,node.name,params);
}
}
