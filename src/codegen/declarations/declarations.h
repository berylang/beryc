#pragma once
#include "../expressions/expressions.h"
#include <sstream>
#include "../../parser/ast/classes.h"

namespace codegen {
class Declarations {
public:
    using Initializer=std::function<IRValue(ASTNode&,const TypeInfo&)>;
    using EnumMember=std::function<void(const std::string&,const IRValue&)>;
    using BodyEmitter=std::function<void(const std::vector<std::unique_ptr<ASTNode>>&,FunctionContext&,Core&,std::ostream&)>;

    Declarations(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& target,std::ostringstream* buffer=nullptr);
    void variable(const VarDeclNode& node);
    void array(const ArrayDeclNode& node);
    void enumeration(const EnumDeclNode& node);
    void function(const FunctionDefNode& node,const std::string& irName,const ClassDefNode* owner=nullptr,const BodyEmitter& emitBody={});

    static void initializeArray(const ArrayDeclNode& node,const StorageLocation& slot,LLVMHelper& llvm,Core& core,std::ostream& out,const Initializer& evaluate);
    static void enumMembers(const EnumDeclNode& node,Core& core,const EnumMember& emit);
    static CodeGenFunctionSignature signature(const std::string& result,const std::vector<Operand>& parameters);
    void beginFunction(const std::string& name,const std::vector<Operand>& parameters);
    void endFunction();

private:
    LLVMHelper& llvm;
    ModuleContext& module;
    FunctionContext& fn;
    std::ostream& target;
    std::ostringstream* buffer;
    std::ostream& out;
    Core core;
    Expressions expressions;

    IRValue initialValue(const ASTNode& node,const TypeInfo& type);
    std::vector<Operand> parameters(const FunctionDefNode& node,const ClassDefNode* owner,const CodeGenFunctionSignature& registered);
    void bindReceiver(const ClassDefNode& owner,const std::string& receiver);
};
}
