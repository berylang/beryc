#include "expressions.h"
#include "../oop/oop.h"

namespace codegen {
void Expressions::checkCount(const Arguments& args,std::size_t expected,const std::string& name) const {
    if (args.size()!=expected) {throw std::invalid_argument(name+" expects "+std::to_string(expected)+" arguments");}
    for (const auto& arg:args) {
        if (!arg) {throw std::invalid_argument("Missing argument for "+name);}
    }
}

IRValue Expressions::invoke(const std::string& name,const Arguments& args,const std::optional<IRValue>& receiver) {
    const auto found=module.functions.find(name);
    if (found==module.functions.end()) {throw std::invalid_argument("Unknown function: "+name);}
    const auto& sig=found->second;
    const std::size_t offset=receiver?1:0;
    if (sig.parameterTypes.size()<offset) {throw std::logic_error("Missing receiver parameter for "+name);}
    checkCount(args,sig.parameterTypes.size()-offset,name);
    std::vector<Operand> operands;
    if (receiver) {
        requirePointer(*receiver);
        keep(*receiver);
        operands.emplace_back(receiver->type.llvmType,receiver->reg);
    }
    for (std::size_t i=0;i<args.size();++i) {
        const auto target=core.resolveType(sig.parameterTypes.at(i+offset));
        const auto arg=keep(valueFor(*args[i],target));
        operands.emplace_back(target.llvmType,arg.reg);
    }
    const auto result=core.resolveType(sig.returnType.empty()?"void":sig.returnType);
    return {llvm.__emitCall(result.llvmType,name,operands,out),result};
}

IRValue Expressions::call(const CallExprNode& node) {
    const auto& name=node.callee;
    const auto& params=node.resolvedParamTypes;
    const auto key=llvm.__mangleOverload(name,params);
    const auto dot=name.rfind('.');
    if (name=="super"||name.rfind("super.",0)==0) {
        if (fn.currentClass.empty()) {throw std::invalid_argument("super outside a method");}
        return objects().superCall(core.loadValue(resolve(fn.selfRef)),node);
    }
    if (dot==std::string::npos&&!fn.currentClass.empty()) {
        auto object=objects();
        const auto owner=object.methodOwner(fn.currentClass,name,params);
        if (!owner.empty()) {return object.method(core.loadValue(resolve(fn.selfRef)),owner,name,node);}
    }
    if (module.functions.count(key)) {return invoke(key,node.arguments);}
    if (module.functions.count(name)) {return invoke(name,node.arguments);}
    if (dot==std::string::npos) {throw std::invalid_argument("Unresolved call: "+name);}
    const auto base=resolve(name.substr(0,dot));
    const auto member=name.substr(dot+1);
    switch (base.type.kind) {
        case TypeKind::String: return stringCall(base,member,node.arguments);
        case TypeKind::FixedArray:
        case TypeKind::DynamicArray: return arrayCall(base,member,node.arguments);
        case TypeKind::Builtin: return builtin(core.loadValue(base),member,&node.arguments);
        case TypeKind::Class: {
            auto object=objects();
            const auto owner=object.methodOwner(base.type.beryType,member,params);
            return object.method(core.loadValue(base),owner,member,node);
        }
        default: throw std::invalid_argument("Invalid receiver for "+name);
    }
}
}
