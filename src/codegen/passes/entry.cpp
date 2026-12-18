#include "passes.h"

namespace codegen {
Passes::Passes(ProgramNode& program,LLVMHelper& llvm,PassHooks hooks):program(program),llvm(llvm),hooks(std::move(hooks)),core(llvm,module,fn,body),declarations(llvm,module,fn,functions,&body),classes(llvm,module,core) {}

void Passes::emitEntry() {
    const bool hasRun=program.runBlock&&!program.runBlock->statements.empty();
    const std::string runName="$bery.run";
    if (hasRun) {
        reserveName(runName);
        module.functions.emplace(runName,CodeGenFunctionSignature{"void",{}});
        declarations.beginFunction(runName,{});
        emitStatements(program.runBlock->statements);
        declarations.endFunction();
    }
    declarations.beginFunction("main",{});
    core.callRuntime(RuntimeFunction::Startup);
    core.callRuntime(RuntimeFunction::SetGC,{{"i1",program.memoryManaged?"1":"0"}});
    classes.registerTypes(globals,body);
    core.enterScope();
    rootGlobals();
    initializeGlobals();
    if (hasRun) {llvm.__emitCall("void",runName,{},body);}
    core.leaveScope();
    core.callRuntime(RuntimeFunction::Shutdown);
    core.emitReturn(IRValue{"0",core.resolveType("int")});
    declarations.endFunction();
}

std::string Passes::generate() {
    if (started) {throw std::logic_error("A pass instance can only generate one module");}
    started=true;
    registerProgram();
    emitGlobals();
    if (hooks.registered) {hooks.registered(module);}
    emitFunctions();
    emitEntry();
    std::ostringstream result;
    result<<llvm.__STRUCTURE_declares.str()<<globals.str()<<llvm.__BRE_declares.str()<<llvm.__GLOBAL_STRINGS.str()<<"\n"<<functions.str();
    if (!globals||!body||!functions||!result) {throw std::runtime_error("Failed to assemble LLVM module");}
    return result.str();
}
}
