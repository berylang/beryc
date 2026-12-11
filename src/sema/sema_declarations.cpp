#include "sema.h"

/*

    Semantic Analyzer, Declarations,

    this file analyze - variable declarations, array declarations, function declarations, enum declarations


*/

#include "../parser/ast/vardecl.h"
#include "../parser/ast/arraydeclare.h"
#include "../parser/ast/functions.h"
#include "../parser/ast/classes.h"
#include <iostream>
#include <unordered_set>

const std::unordered_set<std::string> PRIMITIVE_TYPES = { "int", "bigint", "bool", "float", "double", "char", "string"};

bool SemanticAnalyzer::isImplicityConversionCheck(const std::string& fromType, const std::string& toType) {
    return (toType == "float"  && fromType == "int")|| (toType == "double" && fromType == "int")||
    (toType == "double" && fromType == "float") || (toType == "bigint" && fromType == "int");
}


void SemanticAnalyzer::analyzeVarDecl(ASTNode* node) {
    auto* decl = static_cast<VarDeclNode*>(node);
    if (BUILTIN_TYPES.count(decl->varType) && !inferBuiltinVarType(decl)) return;
    if (!isKnownType(decl->varType)) {
        diag.report("ERROR315", decl->line, decl->column, decl->length, decl->varType);
        return;
    }
    if (symbolTable.existsInCurrentScope(decl->name)) {
        diag.report("ERROR316", decl->line, decl->column, decl->length, decl->name);
        return;
    }
    if (decl->isConst && !decl->value) {
        
        diag.report("ERROR317", decl->line, decl->column, decl->length, decl->name);
        return;
    }
    if (decl->value) {
        std::string exprtype = typeChecker.analyzeExpression(decl->value.get());
        auto vw = decl->value->whole();
        if (exprtype != "unknown" && exprtype != decl->varType) {
            if (exprtype == "null") {
                if (decl->varType != "string") {
                    diag.report("ERROR318", vw.line, vw.column, vw.length, decl->varType);
                    return;
                }
            }
            else if (!isImplicityConversionCheck(exprtype, decl->varType)) {
                diag.report("ERROR319", vw.line, vw.column, vw.length, {decl->name, decl->varType, exprtype});
                return;
            }
        }
    }
    symbolTable.addVariable(decl->name, decl->varType, decl->isConst, decl->value != nullptr, decl->line);
}
bool SemanticAnalyzer::inferBuiltinVarType(VarDeclNode* decl) {
    if (!decl->value) {
        diag.report("ERROR408", decl->line, decl->column, decl->length, decl->name);
        return false;
    }

    std::string initType = typeChecker.analyzeExpression(decl->value.get());
    if (initType == "unknown") return false;

    std::string typeName;
    std::vector<std::string> typeArgs;
    if (!parseBuiltinType(initType, typeName, typeArgs) || typeName != decl->varType) {
        auto vw = decl->value->whole();
        diag.report("ERROR409", vw.line, vw.column, vw.length, std::vector<std::string>{decl->name, decl->varType, initType});
        return false;
    }

    decl->varType = initType;
    return true;
}

bool SemanticAnalyzer::isKnownType(const std::string& t) {
    if (PRIMITIVE_TYPES.count(t)) 
        return true;
    if (classes.count(t)) 
        return true;
    if (t.size() > 6 && t.substr(0, 6) == "array<" && t.back() == '>') {
        std::string inner = t.substr(6, t.size() - 7);
        return PRIMITIVE_TYPES.count(inner) > 0 || classes.count(inner) > 0;
    }
    std::string builtinName;
    std::vector<std::string> builtinArgs;
    if (parseBuiltinType(t, builtinName, builtinArgs)) {
        for (auto& arg : builtinArgs) {
            if (!isKnownType(arg)) return false;
        }
        return true;
    }
    return false;
}

void SemanticAnalyzer::analyzeArrayDecl(ASTNode* node) {
    auto* decl = static_cast<ArrayDeclNode*>(node);
    if (!isKnownType(decl->elementType)) {
        diag.report("ERROR320", decl->line, decl->column, decl->length, decl->elementType);
         return;
    }
    if (symbolTable.existsInCurrentScope(decl->name)) {
        diag.report("ERROR321", decl->line, decl->column, decl->length, decl->name);
         return;
    }
    std::string arrayType = "array<" + decl->elementType + ">";
    bool isDynamic = decl->dimensions.size() == 1 && decl->dimensions[0] == -1;

    if (isDynamic) {
        if (decl->valueExpr) {
            std::string exprType = typeChecker.analyzeExpression(decl->valueExpr.get());
            if (exprType != "unknown" && exprType != arrayType) {
                diag.report("ERROR322", decl->line, decl->column, decl->length, decl->name + "'. Expected '" + arrayType + "', got '" + exprType);
                
            }
            symbolTable.addVariable(decl->name, arrayType, decl->isConst, true, decl->line, decl->dimensions);
            return;
        }
        if (decl->initializers.empty()) {
            symbolTable.addVariable(decl->name, arrayType, decl->isConst, false, decl->line, decl->dimensions);
            return;
        }
        for (auto& initVal : decl->initializers) {
            std::string exprType = typeChecker.analyzeExpression(initVal.get());
            if (exprType != "unknown" && exprType != decl->elementType) {
                if (!(decl->elementType == "float" && exprType == "int") &&
                    !(decl->elementType == "double" && exprType == "int")) {
                    diag.report("ERROR323", decl->line, decl->column, decl->length, "");
                     return;
                }
            }
        }
        std::vector<int> dims = { (int)decl->initializers.size() };
        symbolTable.addVariable(decl->name, arrayType, decl->isConst, true, decl->line, dims);
        return;
    }

    int totalSize = 1;
    int inferredDim = -1;
    for (size_t i = 0; i < decl->dimensions.size(); ++i) {
        if (decl->dimensions[i] < 0) {
            if (i != 0) {
                diag.report("ERROR324", decl->line, decl->column, decl->length, "");
                 return;
            }
            inferredDim = i;
        } else if (decl->dimensions[i] == 0) {
            diag.report("ERROR325", decl->line, decl->column, decl->length, "");
             return;
        } else {
            totalSize *= decl->dimensions[i];
        }
    }
    if (inferredDim != -1) {
        if (decl->initializers.empty()) {
            diag.report("ERROR326", decl->line, decl->column, decl->length, "");
             return;
        }
        if (decl->initializers.size() % totalSize != 0) {
            diag.report("ERROR327", decl->line, decl->column, decl->length, "");
             return;
        }
        decl->dimensions[0] = decl->initializers.size() / totalSize;
        totalSize *= decl->dimensions[0];
    }

    if (!decl->initializers.empty() && decl->initializers.size() > (size_t)totalSize) {
        diag.report("ERROR328", decl->line, decl->column, decl->length, "");
         return;
    }

    for (auto& initVal : decl->initializers) {
        std::string exprType = typeChecker.analyzeExpression(initVal.get());
        if (exprType != "unknown" && exprType != decl->elementType) {
            if (!(decl->elementType == "float" && exprType == "int") &&
                !(decl->elementType == "double" && exprType == "int")) {
                diag.report("ERROR323", decl->line, decl->column, decl->length, "");
                 return;
            }
        }
    }

    symbolTable.addVariable(decl->name, arrayType, decl->isConst, !decl->initializers.empty(), decl->line, decl->dimensions);
}
void SemanticAnalyzer::analyzeFuncDef(ASTNode* node) {
    auto* func = static_cast<FunctionDefNode*>(node);

    for (auto& param : func->parameters) {
        if (!isKnownType(param.first)) {
            diag.report("ERROR329", func->line, func->column, func->length, {param.first, func->name});
        }
    }
    if (func->returnType != "void" && !func->returnType.empty() && !isKnownType(func->returnType)) {
        diag.report("ERROR330", func->line, func->column, func->length, {func->returnType, func->name});
    }

    currentFunctionReturnType = (func->returnType == "void") ? "" : func->returnType;
    functionDepth++;
    symbolTable.pushScope();
    for (auto& param : func->parameters) {
        std::vector<int> dims = (param.first.size() > 6 && param.first.substr(0,6) == "array<") ? std::vector<int>{-1} : std::vector<int>{};
        symbolTable.addVariable(param.second, param.first, false, true, func->line, dims);
    }
    
    for (auto& statement : func->body->statements) 
        analyzeNode(statement.get());
    
    symbolTable.popScope();
    functionDepth--;
    currentFunctionReturnType = "";
}

void SemanticAnalyzer::analyzeReturnStmt(ASTNode* node) {
    auto* ret = static_cast<ReturnStmtNode*>(node);
    if (functionDepth <= 0) {
        diag.report("ERROR331", ret->line, ret->column, ret->length, "");
        return;
    }

    if (currentFunctionReturnType.empty()) {
        if (ret->value) {
            auto vw = ret->value->whole();
            diag.report("ERROR403", vw.line, vw.column, vw.length, "");
        }
        return;
    }

    if (!ret->value) {
        diag.report("ERROR332", ret->line, ret->column, ret->length, currentFunctionReturnType);
        return;
    }

    std::string valType = typeChecker.analyzeExpression(ret->value.get());
    if (valType != "unknown" && valType != currentFunctionReturnType && !isImplicityConversionCheck(valType, currentFunctionReturnType)) {
        auto vw = ret->value->whole();
        diag.report("ERROR333", vw.line, vw.column, vw.length, {currentFunctionReturnType, valType});
    }
}
void SemanticAnalyzer::analyzeEnumDecl(ASTNode* node) {
    auto* enumDecl = static_cast<EnumDeclNode*>(node);
    for (const auto& val : enumDecl->values) {
        std::string mangledName = enumDecl->name + "." + val; 
        if (symbolTable.existsInCurrentScope(mangledName)) {
            diag.report("ERROR334", enumDecl->line, enumDecl->column, enumDecl->length, mangledName);
            
        } else {
            symbolTable.addVariable(mangledName, "int", true, true, enumDecl->line);
        }
    }
}

void SemanticAnalyzer::analyzeClassDecl(ASTNode* node) {
    auto* cls = static_cast<ClassDefNode*>(node);
    if (!cls->parentName.empty()) {
        if (cls->parentName == cls->name) {
            diag.report("ERROR335", cls->line, cls->column, cls->length, cls->name);
        } else if (!classes.count(cls->parentName)) {
            diag.report("ERROR336", cls->line, cls->column, cls->length, {cls->parentName, cls->name});
        } else {
            std::unordered_set<std::string> visited;
            std::string cur = cls->parentName;
            while (!cur.empty()) {
                if (cur == cls->name) {
                    diag.report("ERROR337", cls->line, cls->column, cls->length, cls->name);
                    break;
                }
                if (visited.count(cur)) break;
                visited.insert(cur);
                auto it = classes.find(cur);
                cur = (it != classes.end()) ? it->second->parentName : "";
            }
        }
    }
    std::unordered_set<std::string> seen;
    if (cls->attributes) {
        for (auto& attr : cls->attributes->attributes) {
            std::string fieldName, fieldType;

            if (attr->type == NodeType::VAR_DECL) {
                auto* field = static_cast<VarDeclNode*>(attr.get());
                fieldName = field->name;
                fieldType = field->varType;

                if (field->value) {
                    std::string exprType = typeChecker.analyzeExpression(field->value.get());
                    if (exprType != "unknown" && exprType != fieldType) {
                        if (exprType == "null") {
                            if (fieldType != "string" && !classes.count(fieldType)) {
                                diag.report("ERROR338", field->line, field->column, field->length, fieldName);
                            }
                        } else if (!isImplicityConversionCheck(exprType, fieldType)) {
                            diag.report("ERROR339", field->line, field->column, field->length, {fieldName, fieldType, exprType});
                        }
                    }
                }
            } else if (attr->type == NodeType::ARRAY_DECL) {
                auto* field = static_cast<ArrayDeclNode*>(attr.get());
                fieldName = field->name;
                fieldType = "array<" + field->elementType + ">";

                if (!isKnownType(field->elementType)) {
                    diag.report("ERROR320", field->line, field->column, field->length, field->elementType);
                }
            } else { continue; }

            if (seen.count(fieldName)) {
                diag.report("ERROR340", attr->line, attr->column, attr->length, {fieldName, cls->name});
            }
            seen.insert(fieldName);
        }
    }

    if (cls->methods) {
        int destructorCount = 0;
        for (auto& m : cls->methods->methods) {
            auto* f = static_cast<FunctionDefNode*>(m.get());
            if (f->isDestructor) {
                destructorCount++;
                if (destructorCount > 1) {
                    diag.report("ERROR341", f->line, f->column, f->length, cls->name);
                }
                if (!f->parameters.empty()) {
                    diag.report("ERROR342", f->line, f->column, f->length, cls->name);
                }
            }
        }

        currentClassContext = cls->name;
        for (auto& m : cls->methods->methods) {
            auto* func = static_cast<FunctionDefNode*>(m.get());
            for (auto& p : func->parameters) {
                if (!isKnownType(p.first)) {
                    diag.report("ERROR343", func->line, func->column, func->length, {p.first, func->name});
                }
            }
            if (!func->isConstructor && !func->isDestructor && func->returnType != "void" && !func->returnType.empty() && !isKnownType(func->returnType)) {
                diag.report("ERROR344", func->line, func->column, func->length, {func->returnType, func->name});
            }

            if (!func->isDestructor) {
                // destructors never overload and are never duplicate-checked here —
                // they already have their own uniqueness check (destructorCount) above.
                // Without this guard, a destructor and a no-arg constructor (both named
                // after the class, both 0 parameters) collide in the same overload bucket.
                FunctionSignature sig;
                sig.returnType = func->returnType;
                for (auto& p : func->parameters) sig.parameterTypes.push_back(p.first);
                std::string methodName = cls->name + "." + func->name;
                std::vector<FunctionSignature>& moverload = functions[methodName];
                if (!cls->parentName.empty()) {
                    std::string parentMethodName = cls->parentName + "." + func->name;
                    auto parentFunc = functions.find(parentMethodName);
                    if (parentFunc != functions.end()) {
                        for (const auto& parentFuncSig : parentFunc->second) {
                            if (parentFuncSig.parameterTypes == sig.parameterTypes) {
                                if (parentFuncSig.returnType != sig.returnType) {
                                    diag.report("ERROR345", func->line, func->column, func->length, func->name);
                                }
                                break;
                            }
                        }
                    }
                }
                bool dupeoverload = false;
                for (auto& existing : moverload) {
                    if (existing.parameterTypes == sig.parameterTypes) {
                        dupeoverload = true;
                        break;
                    }
                }
                if (dupeoverload) {
                    diag.report("ERROR346", func->line, func->column, func->length, func->name);
                }
                moverload.push_back(sig);
            }

            currentFunctionReturnType = (func->returnType == "void") ? "" : func->returnType;
            functionDepth++;
            currentFunctionIsConstructor = func->isConstructor;
            symbolTable.pushScope();
            if (cls->attributes) {
                symbolTable.addVariable(cls->attributes->selfRef, cls->name, false, true, cls->line);
                for (auto& attr : cls->attributes->attributes) {
                    if (attr->type == NodeType::VAR_DECL) {
                        auto* field = static_cast<VarDeclNode*>(attr.get());
                        symbolTable.addVariable(field->name, field->varType, false, true, field->line);
                    } else if (attr->type == NodeType::ARRAY_DECL) {
                        auto* field = static_cast<ArrayDeclNode*>(attr.get());
                        std::string arrType = "array<" + field->elementType + ">";
                        symbolTable.addVariable(field->name, arrType, false, true, field->line, field->dimensions);
                    }
                }
            }

            for (auto& p : func->parameters) {
                std::vector<int> dims = (p.first.size() > 6 && p.first.substr(0,6) == "array<") ? std::vector<int>{-1} : std::vector<int>{};
                symbolTable.addVariable(p.second, p.first, false, true, func->line, dims);
            }

            for (auto& statement : func->body->statements)
                analyzeNode(statement.get());

            symbolTable.popScope();
            functionDepth--;
            currentFunctionReturnType = "";
            currentFunctionIsConstructor = false;
        }
        currentClassContext = "";
    }
}