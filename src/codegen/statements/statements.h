#pragma once
#include "../declarations/declarations.h"
#include "../../parser/ast/controlflow.h"
#include "../../parser/ast/programnode.h"
#include <unordered_set>

namespace codegen {
class StatementEmitter {
public:
    using List=std::vector<std::unique_ptr<ASTNode>>;
    StatementEmitter(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& out);
    void emit(const ASTNode& node);
    void emit(const List& statements);

private:
    using Action=std::function<void()>;
    using Test=std::function<IRValue()>;
    using Update=std::function<void(const std::string&,const std::string&)>;

    LLVMHelper& llvm;
    FunctionContext& fn;
    std::ostream& out;
    Core core;
    Expressions expressions;
    Declarations declarations;
    std::unordered_set<std::string> jumps;

    StorageLocation flatElement(const StorageLocation& array,const IRValue& index);
    void scoped(const Action& action);
    void block(const List& statements);
    bool fallThrough(const std::string& label);
    void beginTarget(const std::string& label,bool incoming);
    IRValue condition(const ASTNode& node);
    void conditional(const IfStmtNode& node);
    void selection(const SwitchStmtNode& node);
    void loop(const BlockNode& body,const Test& test,const Action& prepare,const Update& update,bool post);
    void whileLoop(const ASTNode& test,const BlockNode& body,bool post);
    void forLoop(const ForStmtNode& node);
    void forIn(const ForInNode& node);
    void range(const ForInNode& node);
    void collection(const ForInNode& node);
    StorageLocation iterable(const ASTNode& node);
    IRValue length(const StorageLocation& source);
    IRValue readItem(const StorageLocation& source,const IRValue& index);
    void require(const IRValue& valid);
    IRValue direction(const IRValue& step);
    IRValue compare(const std::string& op,const IRValue& left,const IRValue& right);
    IRValue choose(const IRValue& flag,const IRValue& yes,const IRValue& no);
    void advance(const StorageLocation& cursor,const IRValue& step,const IRValue& forward,const std::string& test,const std::string& end);
    void jump(const ASTNode& node);
    void returnValue(const ReturnStmtNode& node);
};
}
