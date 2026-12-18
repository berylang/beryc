#include "oop.h"

namespace codegen::oop {
void ClassRegistry::registerMethods(const ClassDefNode& owner,const Reserve& reserve) {
    if (!owner.methods) {return;}
    for (const auto& method:owner.methods->methods) {
        if (!method||method->type!=NodeType::FUNC_DEF) {throw std::invalid_argument("Invalid method in "+owner.name);}
        registerMethod(owner,static_cast<const FunctionDefNode&>(*method),reserve);
    }
}

void ClassRegistry::registerMethod(const ClassDefNode& owner,const FunctionDefNode& node,const Reserve& reserve) {
    if (!node.body||node.name.empty()) {throw std::invalid_argument("Missing method name or body in "+owner.name);}
    if (node.isConstructor&&node.isDestructor) {throw std::invalid_argument("Conflicting method flags in "+owner.name);}
    auto signature=Declarations::signature(node.returnType,node.parameters);
    const auto result=core.resolveType(signature.returnType);
    if ((node.isConstructor||node.isDestructor)&&result.kind!=TypeKind::Void) {throw std::invalid_argument("Invalid special method return type in "+owner.name);}
    for (const auto& type:signature.parameterTypes) {core.resolveType(type);}
    auto& layout=module.classLayouts.at(owner.name);
    std::string key;
    if (node.isDestructor) {
        if (!node.parameters.empty()||layout.destructorOwner==owner.name) {throw std::invalid_argument("Invalid destructor in "+owner.name);}
        layout.hasDestructor=true;
        layout.destructorOwner=owner.name;
        key=llvm.__mangleDestructor(owner.name);
    } else {
        const auto base=node.isConstructor?llvm.__mangleConstructor(owner.name):llvm.__mangleMethod(owner.name,node.name);
        key=llvm.__mangleOverload(base,signature.parameterTypes);
        if (node.isConstructor) {
            layout.hasConstructor=true;
            layout.constructorOwner=owner.name;
        }
    }
    reserve(key);
    signature.parameterTypes.insert(signature.parameterTypes.begin(),llvm.__pointerType(owner.name));
    if (!module.functions.emplace(key,std::move(signature)).second) {throw std::invalid_argument("Duplicate method: "+key);}
    methods.push_back({&node,&owner,key});
}

void ClassRegistry::emitMethods(Declarations& declarations,const Declarations::BodyEmitter& emitBody) const {
    if (!registered) {throw std::logic_error("Methods are not registered");}
    for (const auto& method:methods) {declarations.function(*method.node,method.name,method.owner,emitBody);}
}

IRValue Objects::callMember(const IRValue& receiver,const std::string& owner,const std::string& key,const Arguments& args) {
    if (receiver.type.kind!=TypeKind::Class||!invoke) {throw std::invalid_argument("Invalid receiver or emitter for "+key);}
    const auto& signature=module.functions.at(key);
    if (signature.parameterTypes.size()!=args.size()+1||signature.parameterTypes.front()!=llvm.__pointerType(owner)) {throw std::invalid_argument("Invalid receiver or argument count for "+key);}
    const auto self=core.convertValue(receiver,core.resolveType(owner));
    return invoke(key,args,self);
}

IRValue Objects::method(const IRValue& receiver,const std::string& owner,const std::string& name,const CallExprNode& node) {
    if (owner.empty()) {throw std::invalid_argument("Unresolved method: "+node.callee);}
    const auto key=llvm.__mangleOverload(llvm.__mangleMethod(owner,name),node.resolvedParamTypes);
    return callMember(receiver,owner,key,node.arguments);
}
}
