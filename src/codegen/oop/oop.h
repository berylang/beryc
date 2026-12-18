#pragma once
#include "../declarations/declarations.h"
#include "../../parser/ast/programnode.h"
#include <unordered_map>
#include <unordered_set>

namespace codegen::oop {
class ClassRegistry {
public:
    using Reserve=std::function<void(const std::string&)>;
    ClassRegistry(LLVMHelper& llvm,ModuleContext& module,Core& core);
    void registerClasses(const ProgramNode& program,const Reserve& reserve);
    void emitMethods(Declarations& declarations,const Declarations::BodyEmitter& emitBody={}) const;
    void registerTypes(std::ostream& globals,std::ostream& body) const;

private:
    struct ClassInfo {
        const ClassDefNode* node=nullptr;
        std::vector<std::size_t> offsets;
    };

    struct Method {
        const FunctionDefNode* node;
        const ClassDefNode* owner;
        std::string name;
    };

    LLVMHelper& llvm;
    ModuleContext& module;
    Core& core;
    std::unordered_map<std::string,ClassInfo> classes;
    std::vector<std::string> order;
    std::vector<Method> methods;
    bool registered=false;

    void orderClasses(const std::vector<std::string>& names);
    void inherit(ClassLayout& layout) const;
    void buildLayout(ClassInfo& info);
    void addField(ClassLayout& layout,ASTNode& node) const;
    void registerMethods(const ClassDefNode& owner,const Reserve& reserve);
    void registerMethod(const ClassDefNode& owner,const FunctionDefNode& node,const Reserve& reserve);
    void registerType(const ClassInfo& info,std::ostream& globals,std::ostream& body) const;
    std::string destructor(const ClassLayout& layout,std::ostream& body) const;
};

TypeInfo fieldType(const ClassLayout& layout,std::size_t index,const Core& core);

class Objects {
public:
    using Arguments=Expressions::Arguments;
    using Invoke=std::function<IRValue(const std::string&,const Arguments&,const IRValue&)>;
    Objects(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,Core& core,Expressions& expressions,std::ostream& out,Invoke invoke);
    std::string methodOwner(std::string type,const std::string& name,const std::vector<std::string>& params) const;
    IRValue method(const IRValue& receiver,const std::string& owner,const std::string& name,const CallExprNode& node);
    IRValue superCall(const IRValue& receiver,const CallExprNode& node);
    IRValue construct(const NewExprNode& node);
    IRValue clone(const IRValue& value);
    IRValue destroy(const ASTNode& target);

private:
    LLVMHelper& llvm;
    ModuleContext& module;
    FunctionContext& fn;
    Core& core;
    Expressions& expressions;
    std::ostream& out;
    Invoke invoke;

    IRValue scoped(const std::function<IRValue()>& action);
    IRValue allocate(const TypeInfo& type);
    void initializeFields(const IRValue& object);
    void constructor(const IRValue& object,const std::string& start,const Arguments& args,const std::vector<std::string>& params);
    IRValue callMember(const IRValue& receiver,const std::string& owner,const std::string& key,const Arguments& args);
};
}
