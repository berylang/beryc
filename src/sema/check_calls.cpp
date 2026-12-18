#include "typechecker.h"

#include "../parser/ast/expressions.h"
#include "../parser/ast/functions.h"
#include "../parser/ast/classes.h"
#include <iostream>
#include <unordered_set>



std::string TypeChecker::checkCallExpr(ASTNode* node) {
    auto* call = static_cast<CallExprNode*>(node);

    if (call->callee == "super" || call->callee.rfind("super.", 0) == 0) {
        return checkSuperCall(node);
    }
    size_t dot = call->callee.find('.');
    bool isModuleFunctionCall = (dot != std::string::npos) && functions.count(call->callee) > 0;
    if (dot != std::string::npos && !isModuleFunctionCall) {
        std::vector<std::string> parts = splitDots(call->callee);
        std::string method = parts.back();
        std::vector<std::string> headParts(parts.begin(), parts.end() - 1);
        std::string objType = resolveChainType(headParts, call->loc());
        if (objType == "unknown") { call->resolvedType = "unknown"; return call->resolvedType; }
        std::string builtinName;
        std::vector<std::string> builtinArgs;
        if (parseBuiltinType(objType, builtinName, builtinArgs)) {
            return checkBuiltinMethodCall(call, objType, method);
        }
        if (objType == "string") {
            if (method == "substr" || method == "copy") { 
                call->resolvedType = "string"; 
                return call->resolvedType; 
            }
            if (method == "len"){ 
                call->resolvedType = "int";    
                return call->resolvedType; 
            }
        }

        if (objType.size() > 6 && objType.substr(0, 6) == "array<") {
            std::string elemType = objType.substr(6, objType.size() - 7);
            if (method == "push" || method == "pop" || method == "insert" || method == "remove") {
                for (const auto& arg:call->arguments) {analyzeExpression(arg.get());}
                call->resolvedType = "";
                return call->resolvedType;
            }
            if (method == "len") { 
                call->resolvedType = "int";
                return call->resolvedType; 
                }
            if (method == "get") { 
                call->resolvedType = elemType; 
                return call->resolvedType; 
            }
        }

        auto classIt = classes.find(objType);
        if (classIt != classes.end()) {
            ClassDefNode* cls = classIt->second;
            std::vector<FunctionDefNode*> candidateMethod = getInheritedMethods(cls, method);
            if(candidateMethod.empty()){
                diag.report("ERROR369", call->line, call->column, call->length, objType + "' has no method '" + method);
                
                call->resolvedType = "unknown";
                return call->resolvedType;
            }

            std::vector<std::string> argTypes;
            for(auto& arg : call->arguments){argTypes.push_back(analyzeExpression(arg.get()));}
            FunctionDefNode* methodDef = resolveMethodOverload(candidateMethod, argTypes, method, call->loc());
            if (!methodDef) {
                call->resolvedType = "unknown";
                return call->resolvedType;
            }
            if (!checkMemberAccess(methodDef->access, objType, method, "method", call->loc())) {
                call->resolvedType = "unknown";
                return call->resolvedType;
            }
            call->resolvedParamTypes.clear();
            for(auto& p : methodDef->parameters){call->resolvedParamTypes.push_back(p.first);}
            
            
            call->resolvedType = (methodDef->returnType.empty() || methodDef->returnType == "void") ? "" : methodDef->returnType;
            return call->resolvedType;
        }

        diag.report("ERROR370", call->line, call->column, call->length, method + "' on type '" + objType);
        
        call->resolvedType = "unknown";
        return call->resolvedType;
    }

    if (!currentClass.empty()) {
        auto selfClassIt =classes.find(currentClass);
        if (selfClassIt != classes.end()) {
            std::vector<FunctionDefNode*> candidateFunction = getInheritedMethods(selfClassIt->second, call->callee);
            if(!candidateFunction.empty()){
                std::vector<std::string> argumentTypesName;
                for(auto& argsss : call->arguments){
                    argumentTypesName.push_back(analyzeExpression(argsss.get()));
                }
                FunctionDefNode* f = resolveMethodOverload(candidateFunction, argumentTypesName, call->callee, call->loc());
                if(!f){
                    call->resolvedType = "unknown";
                    return call->resolvedType;
                }
                 call->resolvedParamTypes.clear();
                for(auto& p : f->parameters){call->resolvedParamTypes.push_back(p.first);}
                call->resolvedType = (f->returnType.empty() || f->returnType == "void") ? "" : f->returnType;
                return call->resolvedType;
            }

            
        }

    }
    auto functionIT = functions.find(call->callee);
    if (functionIT == functions.end()) {
        diag.report("ERROR371", call->line, call->column, call->length, call->callee);
        
        call->resolvedType = "unknown";
        return call->resolvedType;
    }
    std::vector<std::string> argTypes;
    for(auto& hello : call->arguments){
        argTypes.push_back(analyzeExpression(hello.get()));
    }
    const FunctionSignature* signature = resolveFunctionOverload(functionIT->second, argTypes, call->callee, call->loc());
    if(!signature){
        call->resolvedType = "unknown";
        return call->resolvedType;
    }
    call->resolvedParamTypes = signature->parameterTypes;
    call->resolvedType = signature->returnType;
    return call->resolvedType;
}


FunctionDefNode* TypeChecker::resolveMethodOverload(const std::vector<FunctionDefNode*>& candidate, const std::vector<std::string>& argTypes, const std::string& label, SourceLoc loc){
    for(auto* a : candidate){
        std::vector<std::string> parameterTypeList;
        for(auto& p : a->parameters){
            parameterTypeList.push_back(p.first);
        }
        if(isParameterTypeExactlyMatching(parameterTypeList, argTypes)){
            return a;
        }
    }
    FunctionDefNode* c = nullptr;
    int matchCount = 0;
    for(auto* f : candidate){
        if(f->parameters.size()!=argTypes.size()){continue;}
        bool thirtyfour = true;
        for(size_t i = 0; i<argTypes.size();i++){
            if(argTypes[i] == "unknown"){continue;}
            if(!isParameterTypePromotable(argTypes[i],f->parameters[i].first)){thirtyfour = false; break;}
        }
        if(thirtyfour){
            matchCount++;
            c = f;
        }
    }
    if(matchCount==1){return c;}
    if(matchCount>1){
        diag.report("ERROR392", loc.line, loc.column, loc.length, label + "' with " + std::to_string(argTypes.size()));
        return nullptr;
    }
    bool isAnyMethodMatchingToThisWhatToThisToThisCallCall = false;
    for(auto* f : candidate){
        if(f->parameters.size() == argTypes.size()){
            isAnyMethodMatchingToThisWhatToThisToThisCallCall = true;
        }
    }
    if(!isAnyMethodMatchingToThisWhatToThisToThisCallCall){
        diag.report("ERROR393", loc.line, loc.column, loc.length, label + "' accepts the " + std::to_string(argTypes.size()));

    }
    else{diag.report("ERROR394", loc.line, loc.column, loc.length, label);}
    
    return nullptr;
}


const FunctionSignature* TypeChecker::resolveFunctionOverload(const std::vector<FunctionSignature>& candidate, const std::vector<std::string>& argTypes, const std::string& label, SourceLoc loc){
    for(auto& a : candidate){
        if(isParameterTypeExactlyMatching(a.parameterTypes, argTypes)){
            return &a;
        }
    }
    const FunctionSignature* c = nullptr;
    int matchCount = 0;
    for(auto& f : candidate){
        if(f.parameterTypes.size()!=argTypes.size()){continue;}
        bool thirtyfour = true;
        for(size_t i = 0; i<argTypes.size();i++){
            if(argTypes[i] == "unknown"){continue;}
            if(!isParameterTypePromotable(argTypes[i],f.parameterTypes[i])){thirtyfour = false; break;}
        }
        if(thirtyfour){
            matchCount++;
            c = &f;
        }
    }
    if(matchCount==1){return c;}
    if(matchCount>1){
        diag.report("ERROR395", loc.line, loc.column, loc.length, label + "' with " + std::to_string(argTypes.size()));
        
        return nullptr;
    }
    bool isAnyMethodMatchingToThisWhatToThisToThisCallCall = false;
    for(auto& f : candidate){
        if(f.parameterTypes.size() == argTypes.size()){
            isAnyMethodMatchingToThisWhatToThisToThisCallCall = true;
        }
    }
    if(!isAnyMethodMatchingToThisWhatToThisToThisCallCall){
        diag.report("ERROR396",loc.line, loc.column, loc.length, label + "' accepts the " + std::to_string(argTypes.size()));
    }
    else{diag.report("ERROR397", loc.line, loc.column, loc.length, label);}
    
    return nullptr;
}

bool TypeChecker::isParameterTypePromotable(const std::string& from, const std::string& to){
    if(from==to){return true;}
    if(to=="float" && from=="int"){return true;}
    if(to=="double" && from=="int"){return true;}
    if(to=="double" && from=="float"){return true;}
    if(to=="bigint" && from=="int"){return true;}
    return false;
    

}

bool TypeChecker::isParameterTypeExactlyMatching(const std::vector<std::string>& a, const std::vector<std::string>& b){
    if(a.size()!=b.size()){
        return false;
    }
    for(size_t i = 0;i < a.size(); i++){
        if(a[i]!=b[i]){
            return false;
        }
    }
    return true;
}

bool TypeChecker::isKnownElementType(const std::string& type) {
    return PRIMITIVE_TYPE_NAMES.count(type) > 0 || classes.count(type) > 0;
}

bool TypeChecker::acceptsNull(const std::string& type) {
    return type == "string" || classes.count(type) > 0;
}

std::string TypeChecker::checkNewBuiltinExpr(ASTNode* node) {
    auto* expr = static_cast<NewBuiltinExprNode*>(node);

    for (auto& arg: expr->arguments) analyzeExpression(arg.get());
    if (!expr->arguments.empty()) {
        // report 404
        diag.report("ERROR404", expr->line, expr->column, expr->length, expr->typeName);
        expr->resolvedType = "unknown";
        return expr->resolvedType;
    }

    for (auto& typeArg: expr->typeArgs) {
        if (!isKnownElementType(typeArg)) {
            // report 315
            diag.report("ERROR315", expr->line, expr->column, expr->length, typeArg);
            expr->resolvedType = "unknown";
            return expr->resolvedType;
        }
    }

    expr->resolvedType = makeBuiltinTypeName(expr->typeName, expr->typeArgs);
    return expr->resolvedType;
}

std::string TypeChecker::checkBuiltinMethodCall(CallExprNode* call, const std::string& objType, const std::string& method) {
    std::string typeName;
    std::vector<std::string> typeArgs;
    
    parseBuiltinType(objType, typeName, typeArgs);
    const BuiltinTypeInfo& info = BUILTIN_TYPES.at(typeName);

    auto methodIt = info.methods.find(method);
    if (methodIt == info.methods.end()) {
        // report 370
        diag.report("ERROR370", call->line, call->column, call->length, method + "' on type '"+ objType);
        call->resolvedType = "unknown";
        return call->resolvedType;
    }
    const BuiltinMember& member = methodIt->second;
    std::vector<std::string> argTypes;

    for (auto& arg : call->arguments) argTypes.push_back(analyzeExpression(arg.get()));
    if (argTypes.size() != member.paramTypes.size()) {
        // report 405
        diag.report("ERROR405", call->line, call->column, call->length,
            std::vector<std::string>{objType+"."+method, std::to_string(member.paramTypes.size()), std::to_string(argTypes.size())});
        call->resolvedType = "unknown";
        return call->resolvedType;
    }

    call->resolvedParamTypes.clear();
    for (size_t i = 0; i < argTypes.size(); ++i) {
        std::string expected = substitueTypeArg(member.paramTypes[i], typeArgs);
        bool matches = argTypes[i] == "unknown" || isParameterTypePromotable(argTypes[i], expected) ||
            (argTypes[i] == "null" && acceptsNull(expected));
        if (!matches) {
            // report 406
            diag.report("ERROR406", call->line, call->column, call->length, std::vector<std::string>{objType+"."+method, expected, argTypes[i]});
            call->resolvedType = "unknown";
            return call->resolvedType;
        }
    }

    call->resolvedType= substitueTypeArg(member.returnType, typeArgs);
    return call->resolvedType;

}