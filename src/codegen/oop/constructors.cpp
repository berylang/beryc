#include "oop.h"

namespace codegen::oop {
IRValue Objects::construct(const NewExprNode& node) {
    const auto type=core.resolveType(node.className);
    const auto create=[&]() {
        const auto object=allocate(type);
        const auto& layout=module.classLayouts.at(node.className);
        out<<"    store "<<layout.llvmStructType<<" zeroinitializer, "<<type.llvmType<<" "<<object.reg<<"\n";
        core.declareParameter(llvm.__uniqueLabel("$new"),object);
        initializeFields(object);
        constructor(object,node.className,node.arguments,node.resolvedParamTypes);
        return object;
    };
    return scoped(create);
}

void Objects::initializeFields(const IRValue& object) {
    const auto& layout=module.classLayouts.at(object.type.beryType);
    const auto evaluate=[&](ASTNode& value,const TypeInfo& target) {return expressions.valueFor(value,target);};
    for (std::size_t i=0;i<layout.fieldInitializers.size();++i) {
        const auto* decl=layout.fieldInitializers[i];
        if (!decl) {continue;}
        if (decl->type==NodeType::VAR_DECL&&!static_cast<const VarDeclNode&>(*decl).value) {continue;}
        const auto type=fieldType(layout,i,core);
        const auto address=llvm.__emitFieldGEP(layout.llvmStructType,object.reg,static_cast<int>(i),out);
        const StorageLocation slot{StorageKind::Field,type,address,{},{}};
        if (decl->type==NodeType::ARRAY_DECL) {
            Declarations::initializeArray(static_cast<const ArrayDeclNode&>(*decl),slot,llvm,core,out,evaluate);
        } else if (decl->type==NodeType::VAR_DECL) {
            const auto& field=static_cast<const VarDeclNode&>(*decl);
            core.storeValue(slot,evaluate(*field.value,type));
        } else {throw std::invalid_argument("Invalid initializer in "+layout.name);}
    }
}

void Objects::constructor(const IRValue& object,const std::string& start,const Arguments& args,const std::vector<std::string>& params) {
    const auto& layout=module.classLayouts.at(start);
    if (!layout.hasConstructor) {
        if (!args.empty()||!params.empty()) {throw std::invalid_argument("Unexpected arguments for "+start);}
        return;
    }
    const auto& owner=layout.constructorOwner;
    const auto key=llvm.__mangleOverload(llvm.__mangleConstructor(owner),params);
    callMember(object,owner,key,args);
}
}
