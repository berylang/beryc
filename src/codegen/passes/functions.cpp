#include "passes.h"
#include "../statements/statements.h"

namespace codegen {
void Passes::emitStatements(const Statements& statements) {
    if (statements.empty()) {return;}
    if (hooks.statements) {return hooks.statements(statements,fn,core,body);}
    StatementEmitter emitter(llvm,module,fn,body);
    emitter.emit(statements);
}

void Passes::emitFunctions() {
    for (const auto& [node,name]:definitions) {declarations.function(*node,name,nullptr,hooks.statements);}
    classes.emitMethods(declarations,hooks.statements);
}
}
