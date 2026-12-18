#include "declarations.h"
#include "../oop/oop.h"
#include "../statements/statements.h"
#include <unordered_set>

namespace codegen {
CodeGenFunctionSignature Declarations::signature(const std::string& result,const std::vector<Operand>& parameters) {
    CodeGenFunctionSignature sig;
    sig.returnType=result.empty()?"void":result;
    sig.parameterTypes.reserve(parameters.size());
    for (const auto& param:parameters) {
        if (param.first.empty()||param.first=="void") {throw std::invalid_argument("Invalid parameter type: "+param.second);}
        sig.parameterTypes.push_back(param.first);
    }
    return sig;
}

std::vector<Operand> Declarations::parameters(const FunctionDefNode& node,const ClassDefNode* owner,const CodeGenFunctionSignature& registered) {
    auto expected=signature(node.returnType,node.parameters);
    if (owner) {expected.parameterTypes.insert(expected.parameterTypes.begin(),llvm.__pointerType(owner->name));}
    if (expected.parameterTypes!=registered.parameterTypes||expected.returnType!=registered.returnType) {throw std::invalid_argument("Signature mismatch: "+node.name);}
    std::vector<Operand> params;
    std::unordered_set<std::string> names;
    if (owner) {
        const auto receiver=llvm.__arguementRegName("$receiver");
        params.emplace_back(core.resolveType(owner->name).llvmType,receiver);
        names.insert(receiver);
    }
    for (const auto& param:node.parameters) {
        const auto name=llvm.__arguementRegName(param.second);
        if (param.second.empty()||!names.insert(name).second) {throw std::invalid_argument("Invalid or duplicate parameter: "+param.second);}
        params.emplace_back(core.resolveType(param.first).llvmType,name);
    }
    return params;
}

void Declarations::beginFunction(const std::string& name,const std::vector<Operand>& parameters) {
    if (!fn.scopes.empty()||!fn.control.breakTargets.empty()||!fn.control.continueTargets.empty()) {throw std::logic_error("Cannot start a nested function: "+name);}
    const auto& sig=module.functions.at(name);
    if (parameters.size()!=sig.parameterTypes.size()) {throw std::invalid_argument("Invalid parameter count: "+name);}
    const auto result=core.resolveType(sig.returnType);
    fn=FunctionContext{};
    fn.irName=name;
    fn.function=&sig;
    fn.stackSlots=&target;
    llvm.__emitFunctionHeader(result.llvmType,name,parameters,target);
    core.enterScope();
}

void Declarations::bindReceiver(const ClassDefNode& owner,const std::string& receiver) {
    fn.currentClass=owner.name;
    fn.selfRef=owner.attributes?owner.attributes->selfRef:"self";
    const auto& layout=module.classLayouts.at(owner.name);
    core.declareParameter(fn.selfRef,{receiver,core.resolveType(owner.name)});
    auto& bindings=fn.scopes.back().locals;
    for (std::size_t i=0;i<layout.fields.size();++i) {
        const auto& name=layout.fields[i].second;
        if (name==fn.selfRef) {throw std::invalid_argument("Field shadows receiver: "+name);}
        const auto address=llvm.__emitFieldGEP(layout.llvmStructType,receiver,static_cast<int>(i),out);
        bindings[name]={StorageKind::Field,oop::fieldType(layout,i,core),address,{},{}};
    }
}

void Declarations::function(const FunctionDefNode& node,const std::string& irName,const ClassDefNode* owner,const BodyEmitter& emitBody) {
    if (!node.body) {throw std::invalid_argument("Missing function body: "+irName);}
    const auto params=parameters(node,owner,module.functions.at(irName));
    beginFunction(irName,params);
    if (owner) {
        bindReceiver(*owner,params.front().second);
        core.enterScope();
    }
    for (std::size_t i=0;i<node.parameters.size();++i) {
        const auto& param=node.parameters[i];
        if (owner&&param.second==fn.selfRef) {throw std::invalid_argument("Parameter shadows receiver: "+param.second);}
        core.declareParameter(param.second,{params[i+(owner?1:0)].second,core.resolveType(param.first)});
    }
    if (emitBody) {emitBody(node.body->statements,fn,core,out);}
    else {
        StatementEmitter statements(llvm,module,fn,out);
        statements.emit(node.body->statements);
    }
    if (owner) {core.leaveScope();}
    endFunction();
}

void Declarations::endFunction() {
    if (!fn.function||fn.scopes.size()!=1||!fn.control.breakTargets.empty()||!fn.control.continueTargets.empty()) {throw std::logic_error("Unbalanced function: "+fn.irName);}
    if (!fn.blockTerminated) {
        const auto result=core.resolveType(fn.function->returnType);
        if (result.kind==TypeKind::Void) {core.emitReturn();}
        else {core.emitReturn(core.defaultValue(result));}
    }
    core.leaveScope();
    if (buffer) {
        if (!*buffer) {throw std::runtime_error("Failed to emit function: "+fn.irName);}
        target<<buffer->str();
        buffer->str({});
    }
    llvm.__emitFunctionFooter(target);
    fn.stackSlots=nullptr;
}
}
