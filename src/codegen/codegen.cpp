#include "codegen.h"
#include "passes/passes.h"
#include "../llvm/LLVMHelper.h"
#include "../parser/ast/programnode.h"
#include <fstream>
#include <stdexcept>

CodeGen::CodeGen(ASTNode* root,SymbolTable&):program(dynamic_cast<ProgramNode*>(root)) {}

std::string CodeGen::generateIR() const {
    if (!program||program->type!=NodeType::PROGRAM) {throw std::invalid_argument("Expected a Bery program");}
    LLVMHelper llvm;
    codegen::Passes passes(*program,llvm,{});
    return passes.generate();
}

void CodeGen::generate(const std::string& outputPath) {
    if (outputPath.empty()) {throw std::invalid_argument("Missing LLVM IR output path");}
    const auto ir=generateIR();
    std::ofstream output(outputPath,std::ios::binary);
    if (!output) {throw std::runtime_error("Cannot open LLVM IR output: "+outputPath);}
    output<<ir;
    output.close();
    if (!output) {throw std::runtime_error("Cannot write LLVM IR output: "+outputPath);}
}
