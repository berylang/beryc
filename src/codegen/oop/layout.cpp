#include "oop.h"
#include <algorithm>
#include <limits>

namespace codegen::oop {
namespace {
std::size_t checkedAdd(std::size_t a,std::size_t b) {
    if (a>std::numeric_limits<std::size_t>::max()-b) {throw std::overflow_error("Class size overflow");}
    return a+b;
}

std::size_t aligned(std::size_t size,std::size_t alignment) {
    if (!alignment) {throw std::logic_error("Missing field alignment");}
    return checkedAdd(size,(alignment-size%alignment)%alignment);
}

void recordPointers(std::vector<std::size_t>& offsets,const TypeInfo& type,std::size_t start,const Core& core) {
    if (type.isHeapTracked) {offsets.push_back(start);}
    if (type.kind!=TypeKind::FixedArray) {return;}
    const auto item=core.elementType(type);
    if (!item.isHeapTracked) {return;}
    if (!item.size||type.size%item.size) {throw std::logic_error("Invalid array field size");}
    for (std::size_t i=0;i<type.size;i+=item.size) {offsets.push_back(checkedAdd(start,i));}
}
}

ClassRegistry::ClassRegistry(LLVMHelper& llvm,ModuleContext& module,Core& core):llvm(llvm),module(module),core(core) {}

void ClassRegistry::registerClasses(const ProgramNode& program,const Reserve& reserve) {
    if (registered||!reserve) {throw std::logic_error("Invalid class registration");}
    std::vector<std::string> names;
    for (const auto& node:program.globals) {
        if (!node) {throw std::invalid_argument("Missing global declaration");}
        if (node->type!=NodeType::CLASS_DEF) {continue;}
        const auto& cls=static_cast<const ClassDefNode&>(*node);
        if (cls.name.empty()||module.classLayouts.count(cls.name)) {throw std::invalid_argument("Invalid or duplicate class: "+cls.name);}
        if (cls.name.size()>=static_cast<std::size_t>(std::numeric_limits<int>::max())) {throw std::length_error("Class name too long");}
        reserve(cls.name+"_typeid");
        reserve(".classname."+cls.name);
        auto& layout=module.classLayouts[cls.name];
        layout.name=cls.name;
        layout.parentName=cls.parentName;
        layout.llvmStructType=llvm.__structTypeName(cls.name);
        classes[cls.name].node=&cls;
        names.push_back(cls.name);
    }
    orderClasses(names);
    for (const auto& name:order) {
        auto& info=classes.at(name);
        buildLayout(info);
        if (!info.offsets.empty()) {reserve(".bery.fields."+name);}
        registerMethods(*info.node,reserve);
    }
    registered=true;
}

TypeInfo fieldType(const ClassLayout& layout,std::size_t index,const Core& core) {
    const auto* decl=index<layout.fieldInitializers.size()?layout.fieldInitializers[index]:nullptr;
    if (decl&&decl->type==NodeType::ARRAY_DECL) {
        const auto& array=static_cast<const ArrayDeclNode&>(*decl);
        return core.arrayType(array.elementType,array.dimensions);
    }
    return core.resolveType(layout.fields.at(index).first);
}

void ClassRegistry::addField(ClassLayout& layout,ASTNode& node) const {
    std::string name;
    std::string type;
    if (node.type==NodeType::VAR_DECL) {
        const auto& variable=static_cast<const VarDeclNode&>(node);
        name=variable.name;
        type=variable.varType;
    } else if (node.type==NodeType::ARRAY_DECL) {
        const auto& array=static_cast<const ArrayDeclNode&>(node);
        name=array.name;
        type=llvm.__arrayBeryType(array.elementType);
    } else {throw std::invalid_argument("Invalid field in "+layout.name);}
    if (name.empty()||type.empty()||type=="void") {throw std::invalid_argument("Invalid field: "+layout.name+"."+name);}
    if (layout.fields.size()>=static_cast<std::size_t>(std::numeric_limits<int>::max())) {throw std::overflow_error("Too many fields in "+layout.name);}
    layout.fieldIndex[name]=static_cast<int>(layout.fields.size());
    layout.fields.emplace_back(type,name);
    layout.fieldInitializers.push_back(&node);
}

void ClassRegistry::buildLayout(ClassInfo& info) {
    const auto& cls=*info.node;
    auto& layout=module.classLayouts.at(cls.name);
    inherit(layout);
    if (cls.attributes) {
        std::unordered_set<std::string> names;
        for (const auto& field:cls.attributes->attributes) {
            if (!field) {throw std::invalid_argument("Missing field in "+cls.name);}
            addField(layout,*field);
            const auto& name=layout.fields.back().second;
            if (!names.insert(name).second) {throw std::invalid_argument("Duplicate field: "+cls.name+"."+name);}
        }
    }
    std::size_t size=0;
    std::size_t alignment=1;
    std::vector<std::string> types;
    types.reserve(layout.fields.size());
    for (std::size_t i=0;i<layout.fields.size();++i) {
        const auto type=fieldType(layout,i,core);
        const auto start=aligned(size,type.alignment);
        size=checkedAdd(start,type.size);
        alignment=std::max(alignment,type.alignment);
        recordPointers(info.offsets,type,start,core);
        types.push_back(type.llvmType);
    }
    layout.instanceSize=size?aligned(size,alignment):1;
    llvm.__emitStructType(layout.llvmStructType,types);
    llvm.__emitClassNameGlobal(layout.name);
}

void ClassRegistry::registerTypes(std::ostream& globals,std::ostream& body) const {
    if (!registered) {throw std::logic_error("Class layouts are not registered");}
    for (const auto& name:order) {registerType(classes.at(name),globals,body);}
}

void ClassRegistry::registerType(const ClassInfo& info,std::ostream& globals,std::ostream& body) const {
    const auto& name=info.node->name;
    const auto& layout=module.classLayouts.at(name);
    const auto& offsets=info.offsets;
    const auto count=std::to_string(offsets.size());
    const auto displayName=llvm.__emitClassNameGEP(name,static_cast<int>(name.size()+1));
    std::string fields="null";
    if (!offsets.empty()) {
        const auto table=llvm.__globalRef(".bery.fields."+name);
        const auto type="["+count+" x i64]";
        globals<<table<<" = private constant "<<type<<" [";
        for (std::size_t i=0;i<offsets.size();++i) {
            if (i) {globals<<", ";}
            globals<<"i64 "<<offsets[i];
        }
        globals<<"], align 8\n";
        fields="bitcast ("+type+"* "+table+" to i8*)";
    }
    const auto callback=destructor(layout,body);
    const auto id=core.callRuntime(RuntimeFunction::TypeRegister,{{"i8*",displayName},{"i64",std::to_string(layout.instanceSize)},{"i8*",fields},{"i64",count},{"i8*",callback}});
    llvm.__emitStore("i32",id,llvm.__globalRef(name,"_typeid"),body);
}
}
