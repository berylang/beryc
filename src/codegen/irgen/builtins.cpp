#include "../codegen.h"
#include "../../parser/ast/expressions.h"
#include "../../parser/ast/functions.h"

bool CodeGen::isBuiltinGenericType(const std::string& type) {
    std::string name;
    std::vector<std::string> args;
    return parseBuiltinType(type, name, args);
}

std::string CodeGen::stackSlotKind(const std::string& elemType) {
    if (elemType == "float" || elemType == "double") return "f64";
    if (elemType == "int" || elemType == "bigint" || elemType == "bool" || elemType == "char") return "i64";
    return "ptr";
}

std::string CodeGen::stackSlotLLVMType(const std::string& kind) {
    if (kind == "f64") return "double";
    if (kind == "i64") return "i64";
    return "i8*";
}

std::string CodeGen::toStackSlot(const std::string& elemType, const std::string& valueReg, std::ostream& outputStream) {
    std::string lt = llvmType(elemType);
    std::string kind = stackSlotKind(elemType);

    if (kind == "i64") {
        if (lt == "i32") return llvm.__emitSext("i32", valueReg, "i64", outputStream);
        if (lt == "i1") return llvm.__emitConvert("zext", "i1", valueReg, "i64", outputStream);
        return valueReg;
    }
    if (kind == "f64") {
        if (lt == "float") return llvm.__emitConvert("fpext", "float", valueReg, "double", outputStream);
        return valueReg;
    }
    if (lt != "i8*") return llvm.__emitBitcast(lt, valueReg, "i8*", outputStream);
    return valueReg;
}

std::string CodeGen::fromStackSlot(const std::string& elemType, const std::string& slotReg, std::ostream& outputStream) {
    std::string lt = llvmType(elemType);
    std::string kind = stackSlotKind(elemType);

    if (kind == "i64") {
        if (lt == "i32") return llvm.__emitConvert("trunc", "i64", slotReg, "i32", outputStream);
        if (lt == "i1") return llvm.__emitConvert("trunc", "i64", slotReg, "i1", outputStream);
        return slotReg;
    }
    if (kind == "f64") {
        if (lt == "float") return llvm.__emitConvert("fptrunc", "double", slotReg, "float", outputStream);
        return slotReg;
    }
    if (lt != "i8*") return llvm.__emitBitcast("i8*", slotReg, lt, outputStream);
    return slotReg;
}

std::string CodeGen::genNewBuiltinExpr(ASTNode* node, std::ostream& outputStream) {
    auto* expr = static_cast<NewBuiltinExprNode*>(node);
    if (expr->typeName != "stack") return "null";

    llvm.__declareExternFn("i8*", "bery_stack_new", {"i32"});
    std::string holdsPointers = stackSlotKind(expr->typeArgs[0]) == "ptr" ? "1" : "0";
    return llvm.__emitCall("i8*", "bery_stack_new", {{"i32", holdsPointers}}, outputStream);
}

std::string CodeGen::genBuiltinMethodCall(ASTNode* node, const std::string& method, const std::string& objType, const std::string& objPtr, std::ostream& outputStream) {
    std::string typeName;
    std::vector<std::string> typeArgs;
    parseBuiltinType(objType, typeName, typeArgs);

    if (typeName == "stack") return genStackMethodCall(node, method, typeArgs[0], objPtr, outputStream);
    return "0";
}

std::string CodeGen::genStackMethodCall(ASTNode* node, const std::string& method, const std::string& elemType, const std::string& objPtr, std::ostream& outputStream) {
    auto* call = static_cast<CallExprNode*>(node);
    std::string kind = stackSlotKind(elemType);
    std::string slotType = stackSlotLLVMType(kind);
    std::string stackReg = llvm.__emitLoad("i8*", objPtr, outputStream);

    if (method == "push") {
        std::string fnName = "bery_stack_push_" + kind;
        llvm.__declareExternFn("void", fnName, {"i8*", slotType});
        std::string valueReg = classLayouts.count(elemType)
            ? genClassCopyValue(call->arguments[0].get(), elemType, outputStream)
            : genExpression(call->arguments[0].get(), elemType, outputStream);
        std::string slotReg = toStackSlot(elemType, valueReg, outputStream);
        llvm.__emitCall("void", fnName, {{"i8*", stackReg}, {slotType, slotReg}}, outputStream);
        return "0";
    }
    if (method == "pop") {
        std::string fnName = "bery_stack_pop_" + kind;
        llvm.__declareExternFn(slotType, fnName, {"i8*"});
        std::string slotReg = llvm.__emitCall(slotType, fnName, {{"i8*", stackReg}}, outputStream);
        return fromStackSlot(elemType, slotReg, outputStream);
    }
    if (method == "clear") {
        llvm.__declareExternFn("void", "bery_stack_clear", {"i8*"});
        llvm.__emitCall("void", "bery_stack_clear", {{"i8*", stackReg}}, outputStream);
        return "0";
    }
    if (method == "len") {
        llvm.__declareExternFn("i64", "bery_stack_len", {"i8*"});
        std::string lenReg = llvm.__emitCall("i64", "bery_stack_len", {{"i8*", stackReg}}, outputStream);
        return llvm.__emitConvert("trunc", "i64", lenReg, "i32", outputStream);
    }
    return "0";
}

std::string CodeGen::genBuiltinProperty(const std::string& varName, const std::string& property, const std::string& expectedType, std::ostream& outputStream) {
    Symbol& sym = symbolTable.get(varName);
    std::string typeName;
    std::vector<std::string> typeArgs;
    parseBuiltinType(sym.type, typeName, typeArgs);
    std::string stackReg = llvm.__emitLoad("i8*", sym.llvmRegister, outputStream);

    if (property == "isEmpty") {
        llvm.__declareExternFn("i32", "bery_stack_is_empty", {"i8*"});
        std::string flagReg = llvm.__emitCall("i32", "bery_stack_is_empty", {{"i8*", stackReg}}, outputStream);
        return llvm.__emitConvert("trunc", "i32", flagReg, "i1", outputStream);
    }
    if (property == "top") {
        std::string elemType = typeArgs[0];
        std::string kind = stackSlotKind(elemType);
        std::string slotType = stackSlotLLVMType(kind);
        std::string fnName = "bery_stack_top_" + kind;
        llvm.__declareExternFn(slotType, fnName, {"i8*"});
        std::string slotReg = llvm.__emitCall(slotType, fnName, {{"i8*", stackReg}}, outputStream);
        std::string valueReg = fromStackSlot(elemType, slotReg, outputStream);

        bool wantsFloat = expectedType == "float" || expectedType == "double";
        if (wantsFloat && (elemType == "int" || elemType == "bigint")) {
            return llvm.__emitConvert("sitofp", llvmType(elemType), valueReg, llvmType(expectedType), outputStream);
        }
        return valueReg;
    }
    return "0";
}