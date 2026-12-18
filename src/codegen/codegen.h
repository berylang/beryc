#pragma once
#include <string>

struct ASTNode;
struct ProgramNode;
class SymbolTable;

class CodeGen {
public:
    CodeGen(ASTNode* root,SymbolTable& symbols);
    std::string generateIR() const;
    void generate(const std::string& outputPath);

private:
    ProgramNode* program;
};
