#pragma once

/*

    Bery Type Checker,

    it traverse the AST after parsing and checks : 
        what type does this produce?
    
    analyzeExpression() handles control to specific checker by a node type. 
    Each checker recursively calls analyzeExpression() on its children and takes their types back finally validates — 
        are these resolved types compatible for this operator? 
    
    If yes, return the result type. 
    If no, print error and return "unknown".

*/

#include "../parser/ast/node.h"
#include "symboltable.h"
#include <string>
#include <vector>
#include <unordered_map>
#include "../parser/ast/classes.h"
#include "../parser/ast/accessSpecifier.h"
#include "../parser/ast/vardecl.h"
#include "../parser/ast/functions.h"
#include "../diagnostic/diagnostic_engine.h"
#include "builtin_types.h"


struct FunctionSignature {
    std::string returnType;
    std::vector<std::string> parameterTypes;
};

class TypeChecker {
public:
    TypeChecker(SymbolTable& symbolTable, std::unordered_map<std::string, std::vector<FunctionSignature>>& funcs, std::unordered_map<std::string, ClassDefNode*>& classesMap, std::string& currentClassRef, bool& inConstructorRef, DiagnosticEngine& diagref);
    std::string analyzeExpression(ASTNode* node);
    bool typeMatchesLiteral(const std::string& type, NodeType litType);

private:
    SymbolTable& symbolTable;
    std::unordered_map<std::string, std::vector<FunctionSignature>>& functions;
    std::unordered_map<std::string, ClassDefNode*>& classes;

    // @todo : need chnages after Error Handler is added.
    DiagnosticEngine& diag;
    // bool& errors;

    std::string checkBinaryExpr(ASTNode* node);
    std::string checkUnaryExpr(ASTNode* node);
    std::string checkTernaryExpr(ASTNode* node);
    std::string checkBetweenExpr(ASTNode* node);
    std::string checkCallExpr(ASTNode* node);
    std::string checkIndexExpr(ASTNode* node);
    std::string checkAssignmentExpr(ASTNode* node);
    std::string checkCastExpr(ASTNode* node);
    std::string checkIdentifier(ASTNode* node);
    std::string checkLiteral(ASTNode* node);
    std::string checkNewExpr(ASTNode* node);
    std::string checkNewBuiltinExpr(ASTNode* node);
    std::string checkBuiltinMethodCall(CallExprNode* call, const std::string& objType, const std::string& method);
    std::string resolveBuiltinProperty(const std::string& objType, const std::string& property, SourceLoc loc);
    bool isKnownElementType(const std::string& type);
    bool acceptsNull(const std::string& type);

    std::string checkRefExpr(ASTNode* node);
    std::string resolveFieldType(ClassDefNode* cls, const std::string& fieldName);
    std::string resolveChainType(const std::vector<std::string>& parts, SourceLoc loc);
    std::string resolveFieldChainFrom(std::string currentType, const std::vector<std::string>& parts, SourceLoc loc);
    std::string resolveNumericPromotion(const std::string& lType, const std::string& rType);

    // @oop
    std::string& currentClass;
    bool& inConstructor;
    ASTNode* findField(ClassDefNode* cls, const std::string& fieldName);
    std::vector <FunctionDefNode*> findMethod(ClassDefNode* cls, const std::string& methodName);
    std::vector<FunctionDefNode*> getInheritedMethods(ClassDefNode* cls, const std::string& methodName);
    bool sameMethodSignature(FunctionDefNode* a, FunctionDefNode* b);
    std::vector<FunctionDefNode*> findConstructors(ClassDefNode* cls);
    FunctionDefNode* resolveMethodOverload(const std::vector<FunctionDefNode*>& candidate, const std::vector<std::string>& argTypes, const std::string& label, SourceLoc loc);
    const FunctionSignature* resolveFunctionOverload(const std::vector<FunctionSignature>& candidate, const std::vector<std::string>& argTypes, const std::string& label, SourceLoc loc);
    bool isParameterTypePromotable(const std::string& from, const std::string& to);
    bool isParameterTypeExactlyMatching(const std::vector<std::string>& a, const std::vector<std::string>& b);
    bool checkMemberAccess(AccessSpecifier access, const std::string& className, const std::string& memberName, const std::string& type, SourceLoc loc);
    std::string checkSuperCall(ASTNode* node);
};


// basic inline function 
static inline std::vector<std::string> splitDots(const std::string& s) {
    std::vector<std::string> parts;
    size_t start = 0, pos;
    while ((pos = s.find('.', start)) != std::string::npos) {
        parts.push_back(s.substr(start, pos - start));
        start = pos + 1;
    }
    parts.push_back(s.substr(start));
    return parts;
}