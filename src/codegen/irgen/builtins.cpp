#include "../codegen.h"
#include "../../parser/ast/expressions.h"
#include "../../parser/ast/functions.h"
#include <algorithm>

static const std::vector<std::pair<std::string, size_t>> TYPE_PLACEHOLDERS = {
    {"{T}", 0},
    {"{K}", 0},
    {"{V}", 1},
};

static int elementPlaceholderIndex(const std::string& type) {
    for (auto& placeholder : TYPE_PLACEHOLDERS) {
        if (type == placeholder.first) return static_cast<int>(placeholder.second);
    }
    return -1;
}

static std::string resolveType(const std::string& type, const std::vector<std::string>& typeArgs) {
    std::string result = type;
    for (auto& placeholder : TYPE_PLACEHOLDERS) {
        if (placeholder.second >= typeArgs.size()) continue;
        const std::string& replacement = typeArgs[placeholder.second];
        size_t pos = result.find(placeholder.first);
        while (pos != std::string::npos) {
            result.replace(pos, placeholder.first.size(), replacement);
            pos = result.find(placeholder.first, pos + replacement.size());
        }
    }
    return result;
}

static std::vector<size_t> elementIndexes(const BuiltinMember& member) {
    std::vector<size_t> indexes;
    std::vector<std::string> signature = member.paramTypes;
    signature.push_back(member.returnType);

    for (auto& type : signature) {
        int index = elementPlaceholderIndex(type);
        if (index < 0) continue;
        if (std::find(indexes.begin(), indexes.end(), static_cast<size_t>(index)) == indexes.end()) {
            indexes.push_back(static_cast<size_t>(index));
        }
    }
    std::sort(indexes.begin(), indexes.end());
    return indexes;
}

static std::string toSnakeCase(const std::string& name) {
    std::string result;
    for (char c : name) {
        if (c >= 'A' && c <= 'Z') {
            result += '_';
            result += static_cast<char>(c - 'A' + 'a');
        } else {
            result += c;
        }
    }
    return result;
}

bool CodeGen::isBuiltinGenericType(const std::string& type) {
    std::string name;
    std::vector<std::string> args;
    return parseBuiltinType(type, name, args);
}

std::string CodeGen::slotKind(const std::string& elemType) {
    if (elemType == "float" || elemType == "double") return "f64";
    if (elemType == "int" || elemType == "bigint" || elemType == "bool" || elemType == "char") return "i64";
    return "ptr";
}

std::string CodeGen::slotLLVMType(const std::string& kind) {
    if (kind == "f64") return "double";
    if (kind == "i64") return "i64";
    return "i8*";
}

std::string CodeGen::toSlot(const std::string& elemType, const std::string& valueReg, std::ostream& outputStream) {
    std::string lt = llvmType(elemType);
    std::string kind = slotKind(elemType);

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

std::string CodeGen::fromSlot(const std::string& elemType, const std::string& slotReg, std::ostream& outputStream) {
    std::string lt = llvmType(elemType);
    std::string kind = slotKind(elemType);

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

std::string CodeGen::runtimeValueType(const std::string& beryType) {
    if (beryType == "int" || beryType == "bigint") return "i64";
    if (beryType == "bool") return "i32";
    std::string lt = llvmType(beryType);
    if (!lt.empty() && lt.back() == '*') return "i8*";
    return lt;
}

std::string CodeGen::toRuntimeValue(const std::string& beryType, const std::string& valueReg, std::ostream& outputStream) {
    if (beryType == "int") return llvm.__emitSext("i32", valueReg, "i64", outputStream);
    if (beryType == "bool") return llvm.__emitConvert("zext", "i1", valueReg, "i32", outputStream);

    std::string lt = llvmType(beryType);
    bool isPointer = !lt.empty() && lt.back() == '*';
    if (isPointer && lt != "i8*") return llvm.__emitBitcast(lt, valueReg, "i8*", outputStream);
    return valueReg;
}

std::string CodeGen::fromRuntimeValue(const std::string& beryType, const std::string& valueReg, std::ostream& outputStream) {
    if (beryType == "int") return llvm.__emitConvert("trunc", "i64", valueReg, "i32", outputStream);
    if (beryType == "bool") return llvm.__emitConvert("trunc", "i32", valueReg, "i1", outputStream);

    std::string lt = llvmType(beryType);
    bool isPointer = !lt.empty() && lt.back() == '*';
    if (isPointer && lt != "i8*") return llvm.__emitBitcast("i8*", valueReg, lt, outputStream);
    return valueReg;
}

std::string CodeGen::elementKindCode(const std::string& elemType) {
    std::string kind = slotKind(elemType);
    if (kind == "i64") return "0";
    if (kind == "f64") return "1";
    if (elemType == "string") return "3";
    return "2";
}

// new stack<T>;  new queue<T>;  new linkedlist<T>;  new map<K, V>;
// the runtime creates the object from the kind code of each type argument
std::string CodeGen::genNewBuiltinExpr(ASTNode* node, std::ostream& outputStream) {
    auto* expr = static_cast<NewBuiltinExprNode*>(node);
    std::string fnName = "bery_" + expr->typeName + "_new";

    std::vector<std::string> paramLLVMTypes;
    std::vector<std::pair<std::string, std::string>> args;
    for (auto& typeArg : expr->typeArgs) {
        paramLLVMTypes.push_back("i32");
        args.push_back({"i32", elementKindCode(typeArg)});
    }

    llvm.__declareExternFn("i8*", fnName, paramLLVMTypes);
    return llvm.__emitCall("i8*", fnName, args, outputStream);
}

// one runtime call for a method (callNode is the call) or a property (callNode is null)
std::string CodeGen::genBuiltinMember(ASTNode* callNode, const std::string& typeName, const std::vector<std::string>& typeArgs, const std::string& memberName, const BuiltinMember& member, const std::string& objectReg, std::ostream& outputStream) {
    std::string suffix;
    for (size_t index : elementIndexes(member)) {
        if (index < typeArgs.size()) suffix += "_" + slotKind(typeArgs[index]);
    }
    std::string fnName = "bery_" + typeName + "_" + toSnakeCase(memberName) + suffix;

    std::vector<std::string> paramLLVMTypes = {"i8*"};
    std::vector<std::pair<std::string, std::string>> args = {{"i8*", objectReg}};

    if (callNode) {
        auto* call = static_cast<CallExprNode*>(callNode);
        for (size_t i = 0; i < member.paramTypes.size() && i < call->arguments.size(); ++i) {
            ASTNode* argNode = call->arguments[i].get();
            int index = elementPlaceholderIndex(member.paramTypes[i]);

            if (index >= 0 && static_cast<size_t>(index) < typeArgs.size()) {
                // an element: classes are copied when stored, but not when only searched for
                const std::string& elemType = typeArgs[index];
                bool copiesClass = member.storesElement && classLayouts.count(elemType);
                std::string valueReg = copiesClass
                    ? genClassCopyValue(argNode, elemType, outputStream)
                    : genExpression(argNode, elemType, outputStream);
                std::string slotType = slotLLVMType(slotKind(elemType));
                paramLLVMTypes.push_back(slotType);
                args.push_back({slotType, toSlot(elemType, valueReg, outputStream)});
            } else {
                std::string paramType = resolveType(member.paramTypes[i], typeArgs);
                std::string valueReg = genExpression(argNode, paramType, outputStream);
                std::string runtimeType = runtimeValueType(paramType);
                paramLLVMTypes.push_back(runtimeType);
                args.push_back({runtimeType, toRuntimeValue(paramType, valueReg, outputStream)});
            }
        }
    }

    bool returnsNothing = member.returnType.empty();
    int returnIndex = elementPlaceholderIndex(member.returnType);
    bool returnsElement = returnIndex >= 0 && static_cast<size_t>(returnIndex) < typeArgs.size();
    std::string plainReturnType = (returnsNothing || returnsElement) ? "" : resolveType(member.returnType, typeArgs);

    std::string returnLLVMType = "void";
    if (returnsElement) returnLLVMType = slotLLVMType(slotKind(typeArgs[returnIndex]));
    else if (!returnsNothing) returnLLVMType = runtimeValueType(plainReturnType);

    llvm.__declareExternFn(returnLLVMType, fnName, paramLLVMTypes);
    std::string resultReg = llvm.__emitCall(returnLLVMType, fnName, args, outputStream);

    if (returnsNothing) return "0";
    if (returnsElement) return fromSlot(typeArgs[returnIndex], resultReg, outputStream);
    return fromRuntimeValue(plainReturnType, resultReg, outputStream);
}

// a.push(x), a.dequeue(), a.len() ... on a built-in type variable
std::string CodeGen::genBuiltinMethodCall(ASTNode* node, const std::string& method, const std::string& objType, const std::string& objPtr, std::ostream& outputStream) {
    std::string typeName;
    std::vector<std::string> typeArgs;
    parseBuiltinType(objType, typeName, typeArgs);

    const BuiltinTypeInfo& info = BUILTIN_TYPES.at(typeName);
    auto methodIt = info.methods.find(method);
    if (methodIt == info.methods.end()) return "0";

    std::string objectReg = llvm.__emitLoad("i8*", objPtr, outputStream);
    return genBuiltinMember(node, typeName, typeArgs, method, methodIt->second, objectReg, outputStream);
}

// a.top, a.front, a.isEmpty ... on a built-in type variable
std::string CodeGen::genBuiltinProperty(const std::string& varName, const std::string& property, const std::string& expectedType, std::ostream& outputStream) {
    Symbol& sym = symbolTable.get(varName);
    std::string typeName;
    std::vector<std::string> typeArgs;
    parseBuiltinType(sym.type, typeName, typeArgs);

    const BuiltinTypeInfo& info = BUILTIN_TYPES.at(typeName);
    auto propertyIt = info.properties.find(property);
    if (propertyIt == info.properties.end()) return "0";

    BuiltinMember member{propertyIt->second, {}};
    std::string objectReg = llvm.__emitLoad("i8*", sym.llvmRegister, outputStream);
    std::string valueReg = genBuiltinMember(nullptr, typeName, typeArgs, property, member, objectReg, outputStream);
    int propertyIndex = elementPlaceholderIndex(propertyIt->second);
    bool isElement = propertyIndex >= 0 && static_cast<size_t>(propertyIndex) < typeArgs.size();
    std::string resultType = isElement ? typeArgs[propertyIndex] : resolveType(propertyIt->second, typeArgs);
    bool wantsFloat = expectedType == "float" || expectedType == "double";
    if (wantsFloat && (resultType == "int" || resultType == "bigint")) {
        return llvm.__emitConvert("sitofp", llvmType(resultType), valueReg, llvmType(expectedType), outputStream);
    }
    return valueReg;
}