#include "builtins.h"
#include <algorithm>
#include <cctype>

namespace codegen {
namespace {
struct Container {
    std::string name;
    builtins::ElementSlot slot;
};

Container containerType(const TypeInfo& type,const Core& core) {
    std::string name;
    std::vector<std::string> args;
    if (type.kind!=TypeKind::Builtin||!parseBuiltinType(type.beryType,name,args)) {throw std::invalid_argument("Invalid built-in type: "+type.beryType);}
    if (args.size()!=BUILTIN_TYPES.at(name).arity||args.size()!=1) {throw std::invalid_argument("Invalid type arguments: "+type.beryType);}
    return {name,builtins::elementSlot(core.resolveType(args.front()))};
}

BuiltinMember memberSignature(const std::string& name,const std::string& member,bool method) {
    const auto& info=BUILTIN_TYPES.at(name);
    if (method) {
        const auto found=info.methods.find(member);
        if (found!=info.methods.end()) {return found->second;}
    } else {
        const auto found=info.properties.find(member);
        if (found!=info.properties.end()) {return {found->second,{},false};}
    }
    throw std::invalid_argument("Unknown built-in member: "+name+"."+member);
}

std::string runtimeName(const Container& container,const std::string& member,const BuiltinMember& signature) {
    std::string symbol="bery_"+container.name+"_";
    for (unsigned char ch:member) {
        if (std::isupper(ch)) {symbol+='_';}
        symbol+=static_cast<char>(std::tolower(ch));
    }
    const auto& params=signature.paramTypes;
    if (signature.returnType=="{T}"||std::find(params.begin(),params.end(),"{T}")!=params.end()) {symbol+=container.slot.suffix;}
    return symbol;
}
}

IRValue Expressions::newBuiltin(const NewBuiltinExprNode& node) {
    checkCount(node.arguments,0,node.typeName);
    const auto type=core.resolveType(node.resolvedType);
    const auto container=containerType(type,core);
    if (node.typeName!=container.name||node.typeArgs.size()!=1||node.typeArgs.front()!=container.slot.type.beryType) {throw std::invalid_argument("Mismatched container constructor: "+node.typeName);}
    const auto symbol="bery_"+container.name+"_new";
    llvm.__declareExternFn("i8*",symbol,{"i32"});
    return {llvm.__emitCall("i8*",symbol,{{"i32",std::to_string(container.slot.kind)}},out),type};
}

IRValue Expressions::builtin(const IRValue& object,const std::string& member,const Arguments* args) {
    const auto container=containerType(object.type,core);
    const auto signature=memberSignature(container.name,member,args!=nullptr);
    if (args) {checkCount(*args,signature.paramTypes.size(),member);}
    requirePointer(object);
    keep(object);
    const auto symbol=runtimeName(container,member,signature);
    const auto result=builtins::runtimeType(signature.returnType,container.slot,core);
    std::vector<Operand> operands={{"i8*",object.reg}};
    for (std::size_t i=0;i<signature.paramTypes.size();++i) {
        const auto& param=signature.paramTypes[i];
        const auto target=builtins::runtimeType(param,container.slot,core);
        const auto& expr=*args->at(i);
        const bool store=signature.storesElement&&param=="{T}";
        const auto value=keep(store?valueFor(expr,target.value):emit(expr,target.value));
        operands.push_back(builtins::encode(value,target,core,llvm,out));
    }
    std::vector<std::string> parameters;
    parameters.reserve(operands.size());
    for (const auto& operand:operands) {parameters.push_back(operand.first);}
    llvm.__declareExternFn(result.llvmType(),symbol,parameters);
    const auto reg=llvm.__emitCall(result.llvmType(),symbol,operands,out);
    return builtins::decode(reg,result,core,llvm,out);
}
}
