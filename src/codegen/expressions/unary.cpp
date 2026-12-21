#include "expressions.h"
#include "../oop/oop.h"

namespace codegen {
IRValue Expressions::unary(const UnaryExprNode& node) {
    if (!node.operand) {throw std::invalid_argument("Missing unary operand");}
    const auto& op=node.optr;
    if (op=="delete") {return objects().destroy(*node.operand);}
    if (op=="++"||op=="--"||op=="post++"||op=="post--") {return step(node);}
    const auto value=emit(*node.operand);
    const auto& type=value.type;
    if (op=="!") {
        const auto boolean=core.resolveType("bool");
        if (type.isPointer) {return {llvm.__emitBinaryOp("==",type.llvmType,false,value.reg,"null",out),boolean};}
        const auto test=convert(value,boolean);
        return {llvm.__emitBinaryOp("^","i1",false,test.reg,"1",out),boolean};
    }
    if (op=="~"&&isIntegerType(type.kind)) {return {llvm.__emitBinaryOp("^",type.llvmType,false,value.reg,"-1",out),type};}
    if (op=="+"&&isNumericType(type.kind)) {return value;}
    if (op=="-"&&isFloatingType(type.kind)) {
        const auto result=llvm.__uniqueReg();
        out<<"    "<<result<<" = fneg "<<type.llvmType<<" "<<value.reg<<"\n";
        return {result,type};
    }
    if (op=="-"&&isIntegerType(type.kind)) {return operation("-",core.defaultValue(type),value);}
    throw std::invalid_argument("Invalid unary operator "+op+" on "+type.beryType);
}

IRValue Expressions::step(const UnaryExprNode& node) {
    const auto target=location(*node.operand);
    if (!isNumericType(target.type.kind)) {throw std::invalid_argument("Increment or decrement needs a number");}
    const auto old=core.loadValue(target);
    const bool increment=node.optr=="++"||node.optr=="post++";
    const IRValue one{isFloatingType(target.type.kind)?"1.0":"1",target.type};
    const auto next=operation(increment?"+":"-",old,one);
    core.storeValue(target,next);
    return node.optr=="post++"||node.optr=="post--"?old:next;
}
}
