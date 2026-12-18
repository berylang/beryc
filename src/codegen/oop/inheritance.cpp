#include "oop.h"
#include <algorithm>

namespace codegen::oop {
void ClassRegistry::orderClasses(const std::vector<std::string>& names) {
    std::unordered_set<std::string> complete;
    for (const auto& name:names) {
        std::vector<std::string> chain;
        std::unordered_set<std::string> visiting;
        auto current=name;
        while (!current.empty()&&!complete.count(current)) {
            const auto found=classes.find(current);
            if (found==classes.end()) {throw std::invalid_argument("Unknown parent class: "+current);}
            if (!visiting.insert(current).second) {throw std::invalid_argument("Inheritance cycle: "+current);}
            chain.push_back(current);
            current=found->second.node->parentName;
        }
        for (auto it=chain.rbegin();it!=chain.rend();++it) {
            complete.insert(*it);
            order.push_back(*it);
        }
    }
}

void ClassRegistry::inherit(ClassLayout& layout) const {
    if (layout.parentName.empty()) {return;}
    const auto& parent=module.classLayouts.at(layout.parentName);
    if (!parent.instanceSize) {throw std::logic_error("Incomplete parent class: "+parent.name);}
    layout.fields=parent.fields;
    layout.fieldIndex=parent.fieldIndex;
    layout.fieldInitializers=parent.fieldInitializers;
    layout.hasConstructor=parent.hasConstructor;
    layout.constructorOwner=parent.constructorOwner;
    layout.hasDestructor=parent.hasDestructor;
    layout.destructorOwner=parent.destructorOwner;
}

std::string Objects::methodOwner(std::string type,const std::string& name,const std::vector<std::string>& params) const {
    for (std::size_t i=0;!type.empty();++i) {
        if (i>=module.classLayouts.size()) {throw std::logic_error("Invalid inheritance chain: "+type);}
        const auto& layout=module.classLayouts.at(type);
        const auto key=llvm.__mangleOverload(llvm.__mangleMethod(type,name),params);
        const auto match=module.functions.find(key);
        if (match!=module.functions.end()) {
            const auto& types=match->second.parameterTypes;
            if (types.size()==params.size()+1&&types.front()==llvm.__pointerType(type)&&std::equal(params.begin(),params.end(),types.begin()+1)) {return type;}
        }
        type=layout.parentName;
    }
    return {};
}

IRValue Objects::superCall(const IRValue& receiver,const CallExprNode& node) {
    if (fn.currentClass.empty()) {throw std::invalid_argument("super outside a method");}
    const auto& parent=module.classLayouts.at(fn.currentClass).parentName;
    if (parent.empty()) {throw std::invalid_argument("Missing parent class: "+fn.currentClass);}
    if (node.callee=="super") {
        constructor(receiver,parent,node.arguments,node.resolvedParamTypes);
        return core.defaultValue(core.resolveType("void"));
    }
    if (node.callee.rfind("super.",0)!=0||node.callee.size()==6) {throw std::invalid_argument("Invalid parent call");}
    const auto name=node.callee.substr(6);
    return method(receiver,methodOwner(parent,name,node.resolvedParamTypes),name,node);
}
}
