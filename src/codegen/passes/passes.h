#pragma once
#include "../oop/oop.h"
#include "../../parser/ast/programnode.h"
#include "../../parser/ast/functions.h"
#include "../../parser/ast/classes.h"
#include "../../parser/ast/vardecl.h"
#include "../../parser/ast/arraydeclare.h"
#include <functional>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <unordered_set>

namespace codegen {
using Statements=std::vector<std::unique_ptr<ASTNode>>;

struct PassHooks {
    std::function<void(const ModuleContext&)> registered;
    std::function<IRValue(ASTNode&,const TypeInfo&,Core&,std::ostream&)> expression;
    std::function<void(const Statements&,FunctionContext&,Core&,std::ostream&)> statements;
};

class Passes {
public:
    Passes(ProgramNode& program,LLVMHelper& llvm,PassHooks hooks);
    Passes(const Passes&)=delete;
    Passes& operator=(const Passes&)=delete;
    std::string generate();

private:
    ProgramNode& program;
    LLVMHelper& llvm;
    PassHooks hooks;
    ModuleContext module;
    FunctionContext fn;
    std::ostringstream globals;
    std::ostringstream functions;
    std::ostringstream body;
    Core core;
    Declarations declarations;
    oop::ClassRegistry classes;
    std::unordered_set<std::string> names;
    std::vector<std::pair<FunctionDefNode*,std::string>> definitions;
    std::vector<std::string> globalOrder;
    std::vector<ASTNode*> initializers;
    bool started=false;

    void reserveName(const std::string& name);
    void registerProgram();
    void registerFunction(FunctionDefNode& node);
    void registerExtern(const ExternDeclNode& node);
    void emitGlobals();
    void defineGlobal(const std::string& name,const TypeInfo& type,const std::string& value);
    void rootGlobals();
    void initializeGlobals();
    void initializeArray(ArrayDeclNode& node);
    IRValue initializer(ASTNode& node,const TypeInfo& type);
    void emitFunctions();
    void emitStatements(const Statements& statements);
    void emitEntry();
};
}
