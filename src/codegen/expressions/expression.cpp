#include "expressions.h"
#include "../memory/memory.h"
#include "../oop/oop.h"

namespace codegen {
Expressions::Expressions(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& out,Lookup lookup):llvm(llvm),module(module),fn(function),out(out),core(llvm,module,function,out),lookup(std::move(lookup)) {}

IRValue Expressions::nothing() const {
    return {"",core.resolveType("void")};
}

StorageLocation Expressions::pin(const IRValue& value) {
    return memory::pin(llvm,core,value);
}

IRValue Expressions::keep(const IRValue& value) {
    if (value.type.isHeapTracked&&value.reg!="null") {pin(value);}
    return value;
}

void Expressions::guard(const std::string& invalid) {
    const auto fail=llvm.__uniqueLabel("expr_invalid");
    const auto pass=llvm.__uniqueLabel("expr_ok");
    core.branchIf({invalid,core.resolveType("bool")},fail,pass);
    core.beginBlock(fail);
    core.callRuntime(RuntimeFunction::Trap);
    out<<"    unreachable\n";
    fn.blockTerminated=true;
    core.beginBlock(pass);
}

void Expressions::requirePointer(const IRValue& value) {
    if (!value.type.isPointer) {throw std::invalid_argument("Expected pointer operand");}
    guard(llvm.__emitBinaryOp("==",value.type.llvmType,false,value.reg,"null",out));
}

IRValue Expressions::emit(const ASTNode& node,const TypeInfo& expected) {
    const auto depth=fn.scopes.size();
    core.enterScope();
    try {
        auto result=evaluate(node,expected);
        if (expected.kind!=TypeKind::Unknown) {result=convert(result,expected);}
        core.leaveScope();
        return result;
    } catch (...) {
        fn.scopes.resize(depth);
        throw;
    }
}

IRValue Expressions::evaluate(const ASTNode& node,const TypeInfo& expected) {
    switch (node.type) {
        case NodeType::INT_LIT:
        case NodeType::DECIMAL_LIT:
        case NodeType::BOOL_LIT:
        case NodeType::CHAR_LIT:
        case NodeType::STRING_LIT:
        case NodeType::NULL_LIT: return literal(node,expected);
        case NodeType::IDENT: return identifier(static_cast<const IdentNode&>(node));
        case NodeType::UNARY_EXPR: return unary(static_cast<const UnaryExprNode&>(node));
        case NodeType::BINARY_EXPR: return binary(static_cast<const BinaryExprNode&>(node));
        case NodeType::ASSIGNMENT_EXPR: return assignment(static_cast<const AssignmentExprNode&>(node));
        case NodeType::BETWEEN_EXPR: return between(static_cast<const BetweenExprNode&>(node));
        case NodeType::TERNARY_EXPR: return ternary(static_cast<const TernaryExprNode&>(node));
        case NodeType::INDEX_EXPR: return index(static_cast<const IndexExprNode&>(node));
        case NodeType::CAST_EXPR: return cast(static_cast<const CastExprNode&>(node));
        case NodeType::CALL_EXPR: return call(static_cast<const CallExprNode&>(node));
        case NodeType::NEW_EXPR: return objects().construct(static_cast<const NewExprNode&>(node));
        case NodeType::NEW_BUILTIN_EXPR: return newBuiltin(static_cast<const NewBuiltinExprNode&>(node));
        case NodeType::GROUPED_EXPR:
        case NodeType::REF_EXPR: {
            const auto* inner=node.type==NodeType::GROUPED_EXPR?static_cast<const GroupedExprNode&>(node).expression.get():static_cast<const RefExprNode&>(node).target.get();
            if (!inner) {throw std::invalid_argument("Missing expression");}
            return emit(*inner,expected);
        }
        default: throw std::invalid_argument("Unsupported expression at line "+std::to_string(node.line));
    }
}

IRValue Expressions::valueFor(const ASTNode& node,const TypeInfo& target) {
    const auto value=emit(node,target);
    const ASTNode* source=&node;
    while (source->type==NodeType::GROUPED_EXPR) {source=static_cast<const GroupedExprNode*>(source)->expression.get();}
    if (target.kind!=TypeKind::Class||source->type==NodeType::REF_EXPR||source->type==NodeType::NEW_EXPR) {return value;}
    return clone(value);
}

oop::Objects Expressions::objects() {
    const auto callMember=[this](const std::string& key,const Arguments& args,const IRValue& receiver) {return invoke(key,args,receiver);};
    return oop::Objects(llvm,module,fn,core,*this,out,callMember);
}
}
