#include "statements.h"

namespace codegen {
StatementEmitter::StatementEmitter(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& out):llvm(llvm),fn(function),out(out),core(llvm,module,function,out),expressions(llvm,module,function,out),declarations(llvm,module,function,out) {}

void StatementEmitter::emit(const ASTNode& node) {
    if (fn.blockTerminated) {return;}
    switch (node.type) {
        case NodeType::BLOCK: return block(static_cast<const BlockNode&>(node).statements);
        case NodeType::RUN_BLOCK: return block(static_cast<const RunBlockNode&>(node).statements);
        case NodeType::VAR_DECL: return declarations.variable(static_cast<const VarDeclNode&>(node));
        case NodeType::ARRAY_DECL: return declarations.array(static_cast<const ArrayDeclNode&>(node));
        case NodeType::ENUM_DECL: return declarations.enumeration(static_cast<const EnumDeclNode&>(node));
        case NodeType::IF_STMT: return conditional(static_cast<const IfStmtNode&>(node));
        case NodeType::SWITCH_STMT: return selection(static_cast<const SwitchStmtNode&>(node));
        case NodeType::WHILE_STMT: {
            const auto& stmt=static_cast<const WhileStmtNode&>(node);
            if (!stmt.condition||!stmt.body) {throw std::invalid_argument("Incomplete while loop");}
            return whileLoop(*stmt.condition,*stmt.body,false);
        }
        case NodeType::DOWHILE_STMT: {
            const auto& stmt=static_cast<const DoWhileStmtNode&>(node);
            if (!stmt.condition||!stmt.body) {throw std::invalid_argument("Incomplete do-while loop");}
            return whileLoop(*stmt.condition,*stmt.body,true);
        }
        case NodeType::FOR_STMT: return forLoop(static_cast<const ForStmtNode&>(node));
        case NodeType::FOR_IN_STMT: return forIn(static_cast<const ForInNode&>(node));
        case NodeType::BREAK_STMT:
        case NodeType::CONTINUE_STMT:
        case NodeType::RETURN_STMT: return jump(node);
        case NodeType::PASS_STMT: return;
        default: expressions.emit(node);
    }
}

StorageLocation StatementEmitter::flatElement(const StorageLocation& array,const IRValue& index) {
    const auto item=core.elementType(array.type);
    const auto flat=llvm.__emitBitcast(array.type.llvmType+"*",array.address,item.llvmType+"*",out);
    const auto address=llvm.__emitTypedGEP(item.llvmType,flat,{{"i64",index.reg}},true,out);
    return {StorageKind::FixedArrayElement,item,address,{},{}};
}
}
