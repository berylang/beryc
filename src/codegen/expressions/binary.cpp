#include "expressions.h"
#include <unordered_set>

namespace codegen {
IRValue Expressions::binary(const BinaryExprNode& node) {
    if (!node.left||!node.right) {throw std::invalid_argument("Missing binary operand");}
    if (node.optr=="&&"||node.optr=="||") {return logical(node);}
    const auto left=keep(emit(*node.left));
    const auto right=emit(*node.right);
    return operation(node.optr,left,right);
}

IRValue Expressions::operation(const std::string& op,IRValue left,IRValue right) {
    static const std::unordered_set<std::string> arithmetic={"+","-","*","/","%","**"};
    static const std::unordered_set<std::string> bitwise={"&","|","^","<<",">>"};
    static const std::unordered_set<std::string> comparisons={"==","!=","<","<=",">",">="};
    const bool equality=op=="=="||op=="!=";
    const auto boolean=core.resolveType("bool");
    if (equality&&(left.reg=="null"||right.reg=="null")&&left.type.isPointer&&right.type.isPointer) {
        const auto& type=left.reg=="null"?right.type:left.type;
        return {llvm.__emitBinaryOp(op,type.llvmType,false,left.reg,right.reg,out),boolean};
    }
    if (left.type.kind==TypeKind::String||right.type.kind==TypeKind::String) {return stringOperation(op,left,right);}
    if (equality&&left.type.beryType==right.type.beryType&&(left.type.isPointer||left.type.kind==TypeKind::Bool)) {
        return {llvm.__emitBinaryOp(op,left.type.llvmType,false,left.reg,right.reg,out),boolean};
    }
    if (!arithmetic.count(op)&&!bitwise.count(op)&&!comparisons.count(op)) {throw std::invalid_argument("Invalid binary operator: "+op);}
    const auto [a,b]=core.promoteOperands(left,right);
    const auto& type=a.type;
    const bool fp=isFloatingType(type.kind);
    if (fp&&bitwise.count(op)) {throw std::invalid_argument("Bitwise operation requires integers");}
    if (op=="**") {return {llvm.__emitPow(type.llvmType,fp,a.reg,b.reg,out),type};}
    if (fp&&(op=="%"||op=="!=")) {
        const auto result=llvm.__uniqueReg();
        out<<"    "<<result<<" = "<<(op=="%"?"frem ":"fcmp une ")<<type.llvmType<<" "<<a.reg<<", "<<b.reg<<"\n";
        return {result,op=="%"?type:boolean};
    }
    if (!fp&&(op=="/"||op=="%")) {
        const auto minimum=type.kind==TypeKind::BigInt?"-9223372036854775808":"-2147483648";
        const auto zero=llvm.__emitBinaryOp("==",type.llvmType,false,b.reg,"0",out);
        const auto low=llvm.__emitBinaryOp("==",type.llvmType,false,a.reg,minimum,out);
        const auto neg=llvm.__emitBinaryOp("==",type.llvmType,false,b.reg,"-1",out);
        const auto overflow=llvm.__emitBinaryOp("&","i1",false,low,neg,out);
        guard(llvm.__emitBinaryOp("|","i1",false,zero,overflow,out));
    }
    if (op=="<<"||op==">>") {
        const auto negative=llvm.__emitBinaryOp("<",type.llvmType,false,b.reg,"0",out);
        const auto large=llvm.__emitBinaryOp(">=",type.llvmType,false,b.reg,std::to_string(type.size*8),out);
        guard(llvm.__emitBinaryOp("|","i1",false,negative,large,out));
    }
    const auto reg=llvm.__emitBinaryOp(op,type.llvmType,fp,a.reg,b.reg,out);
    if (reg=="0") {throw std::logic_error("Missing instruction for "+op);}
    return {reg,comparisons.count(op)?boolean:type};
}
}
