#pragma once

/*
   
   Bery IR Code Generator,

   it tranverse the AST and emits LLVM IR text directly into an output stream.
   it operates in three passes:
      @global pass - emtting global variables, arrays, functions signatures,extern declarations,
      @functions pass - emits each func body as an LLVM functions.
      @run{} pass - emits @main() which calls 'bery_runtime_startup()', runs the run block statement, and then calss 'bery_runtime_shutdown()'

*/
#include <fstream>
#include <sstream>
#include <string>
#include <stack>
#include <unordered_map>
#include <unordered_set>
#include "../parser/ast/node.h"
#include "../sema/symboltable.h"
#include "../parser/ast/classes.h"
#include "../llvm/LLVMHelper.h"
#include "../sema/builtin_types.h"

// @function signature data
struct CodeGenFunctionSignature {
   std::string returnType;
   std::vector<std::string> parameterTypes;
};

class CodeGen {
public:
   CodeGen(ASTNode* root, SymbolTable& symbolTable);
   // @main Codegen function, which traverse the AST after sema
   void generate(const std::string& outputPath);

private:
   // @data - AST, SymbolTable
   ASTNode* root;
   SymbolTable& symbolTable;
   LLVMHelper llvm;
   

   // @data, and literals
   std::string llvmType(const std::string& beryType);
   std::string extractConstant(ASTNode* node);


   // @controlflow tracking
   std::vector<std::string> breakTracker;
   std::vector<std::string> continueTracker;

   // @functions
   std::unordered_map<std::string, CodeGenFunctionSignature> functions;
   std::string currentFuncReturn;
   void genFuncDef(ASTNode* node, const std::string& irName, std::ostream& outputStream);
   void genReturnStmt(ASTNode* node, std::ostream& outputStream);
   
   // @garbage collector
   std::stack<int> gcRootScopeStack;
   int gcRootCounter = 0;
   void emitGCPush(const std::string& allocaReg, const std::string& llvmType, std::ostream& outputStream);
   void emitGCPops(int count, std::ostream& outputStream);
   void pushGCScope();
   int popGCScope();
   
   
   // @controlflow
   void genBlock(ASTNode* node, std::ostream& outputStream);
   void genStatement(ASTNode* statement, std::ostream& outputStream);
   void genBreakStmt(ASTNode* node, std::ostream& outputStream);
   void genContinueStmt(ASTNode* node, std::ostream& outputStream);
   
   // @declarations
   void genVarDecl(ASTNode* node, std::ostream& outputStream);
   void genArrayDecl(ASTNode* node, std::ostream& outputStream);
   
   // @conditionals
   void genIfStmt(ASTNode* node, std::ostream& outputStream);
   void genSwitchStmt(ASTNode* node, std::ostream& outputStream);

   // @loops
   void genDoWhileStmt(ASTNode* node, std::ostream& outputStream);
   void genWhileStmt(ASTNode* node, std::ostream& outputStream);
   void genForStmt(ASTNode* node, std::ostream& outputStream);
   void genForInStmt(ASTNode* node, std::ostream& outputStream);
   
   // @expression helpers
   std::string genExpression(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   std::string genLiteral(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   std::string genIdentExpr(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   std::string genUnaryExpr(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   std::string genBetweenExpr(ASTNode* node, std::ostream& outputStream);
   std::string genBinaryExpr(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   std::string genTernaryExpr(ASTNode* node, std::ostream& outputStream);
   std::string genAssignmentExpr(ASTNode* node, std::ostream& outputStream);
   std::string genCastExpr(ASTNode* node, std::ostream& outputStream);
   std::string genIndexExpr(ASTNode* node, std::ostream& outputStream);
   std::string genCallExpr(ASTNode* node, std::ostream& outputStream);
   std::string genRefExpr(ASTNode* node, const std::string& expectedType, std::ostream& outputStream);
   

   // @oop
   struct ClassLayout {
      std::string name;
      std::string parentName;
      std::vector<std::pair<std::string, std::string>> fields;
      std::string llvmStructType; 
      std::unordered_map<std::string, int> fieldIndex;
      size_t instanceSize = 0;
      std::vector<ASTNode*> fieldInitializers;
      bool hasConstructor = false;
      std::string constructorOwner = "";
      bool hasDestructor = false;
      std::string destructorOwner = "";
   };
   std::unordered_map<std::string, ClassLayout> classLayouts;
   std::string findMethodOwner(const std::string& className, const std::string& methodName, const std::vector<std::string>& paramTypes);
   void genClassDecl(ASTNode* node);
   std::string genNewExpr(ASTNode* node, std::ostream& outputStream);
   std::string genClassCopyValue(ASTNode* valueNode, const std::string& classType, std::ostream& outputStream);
   std::string cloneClassInstance(const std::string& classType, const std::string& srcRegister, std::ostream& outputStream);
   std::string currentClassName = "";
   std::string currentSelfRef = "";
   std::string genFieldChainAddressing(const std::vector<std::string>& parts, std::ostream& outputStream, std::string& outputType);
   std::string genFieldChainFromAddress(std::string currentPointer, std::string currentType, const std::vector<std::string>& parts, std::ostream& outputStream, std::string& outputType);

   // @built-in generic types
   bool isBuiltinGenericType(const std::string& type);
   std::string genNewBuiltinExpr(ASTNode* node, std::ostream& outputStream);
   std::string genBuiltinMethodCall(ASTNode* node, const std::string& method, const std::string& objType, const std::string& objPtr, std::ostream& outputStream);
   std::string genBuiltinProperty(const std::string& varName, const std::string& property, const std::string& expectedType, std::ostream& outputStream);
   std::string genBuiltinMember(ASTNode* callNode, const std::string& typeName, const std::vector<std::string>& typeArgs, const std::string& memberName, const BuiltinMember& member, const std::string& objectReg, std::ostream& outputStream);
   std::string slotKind(const std::string& elemType);
   std::string slotLLVMType(const std::string& kind);
   std::string toSlot(const std::string& elemType, const std::string& valueReg, std::ostream& outputStream);
   std::string fromSlot(const std::string& elemType, const std::string& slotReg, std::ostream& outputStream);
   std::string runtimeValueType(const std::string& beryType);
   std::string toRuntimeValue(const std::string& beryType, const std::string& valueReg, std::ostream& outputStream);
   std::string fromRuntimeValue(const std::string& beryType, const std::string& valueReg, std::ostream& outputStream);
   std::string elementKindCode(const std::string& elemType);
};
