#include "passes.h"
#include "../../parser/ast/literals.h"

namespace codegen {
void Passes::defineGlobal(const std::string& name,const TypeInfo& type,const std::string& value) {
    reserveName(name);
    core.declareGlobal(name,type);
    globalOrder.push_back(name);
    llvm.__emitGlobalVar(name,type.llvmType,value,globals);
}

void Passes::emitGlobals() {
    for (const auto& node:program.globals) {
        if (node->type==NodeType::VAR_DECL) {
            auto& var=static_cast<VarDeclNode&>(*node);
            const auto type=core.resolveType(var.varType);
            auto value=core.defaultValue(type);
            if (var.value) {
                const auto constant=core.extractConstant(*var.value,type);
                if (constant) {value=*constant;}
                else {initializers.push_back(&var);}
            }
            defineGlobal(var.name,type,value.reg);
        } else if (node->type==NodeType::ARRAY_DECL) {
            auto& array=static_cast<ArrayDeclNode&>(*node);
            const auto type=core.arrayType(array.elementType,array.dimensions);
            defineGlobal(array.name,type,core.defaultValue(type).reg);
            if (type.kind==TypeKind::DynamicArray||array.valueExpr||!array.initializers.empty()) {initializers.push_back(&array);}
        } else if (node->type==NodeType::ENUM_DECL) {
            const auto& enumeration=static_cast<const EnumDeclNode&>(*node);
            const auto bind=[&](const std::string& name,const IRValue& value) {defineGlobal(name,value.type,value.reg);};
            Declarations::enumMembers(enumeration,core,bind);
        }
    }
}

void Passes::rootGlobals() {
    for (const auto& name:globalOrder) {
        const auto& slot=module.globals.at(name);
        if (slot.type.isHeapTracked||slot.type.kind==TypeKind::FixedArray) {core.registerRoot(slot);}
    }
}

IRValue Passes::initializer(ASTNode& node,const TypeInfo& type) {
    const auto constant=core.extractConstant(node,type);
    if (constant) {return *constant;}
    if (node.type==NodeType::STRING_LIT) {return core.stringLiteral(static_cast<StringLitNode&>(node).value);}
    if (hooks.expression) {return hooks.expression(node,type,core,body);}
    Expressions expressions(llvm,module,fn,body);
    return expressions.valueFor(node,type);
}

void Passes::initializeArray(ArrayDeclNode& node) {
    const auto evaluate=[&](ASTNode& value,const TypeInfo& type) {return initializer(value,type);};
    Declarations::initializeArray(node,module.globals.at(node.name),llvm,core,body,evaluate);
}

void Passes::initializeGlobals() {
    for (auto* node:initializers) {
        if (node->type==NodeType::ARRAY_DECL) {initializeArray(static_cast<ArrayDeclNode&>(*node));}
        else {
            auto& var=static_cast<VarDeclNode&>(*node);
            const auto& slot=module.globals.at(var.name);
            core.storeValue(slot,initializer(*var.value,slot.type));
        }
    }
}
}
