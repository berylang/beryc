#include "builtins.h"
#include "../memory/memory.h"

namespace codegen {
namespace builtins {
IRValue stringLength(Core& core,const IRValue& text) {
    if (text.type.kind!=TypeKind::String) {throw std::invalid_argument("Expected string for length");}
    const auto count=core.callRuntime(RuntimeFunction::StringLength,{{"i8*",text.reg}});
    return {count,core.resolveType("bigint")};
}

IRValue characterAt(Core& core,const IRValue& text,const IRValue& index) {
    if (text.type.kind!=TypeKind::String) {throw std::invalid_argument("Expected string for indexing");}
    const auto pos=core.convertIndex(index);
    const auto reg=core.callRuntime(RuntimeFunction::StringCharAt,{{"i8*",text.reg},{"i64",pos.reg}});
    return {reg,core.resolveType("char")};
}
}

IRValue Expressions::length(const StorageLocation& base) {
    const auto integer=core.resolveType("int");
    if (base.type.kind!=TypeKind::String) {return convert(core.arrayLength(base),integer);}
    const auto text=core.loadValue(base);
    requirePointer(text);
    return convert(builtins::stringLength(core,text),integer);
}

IRValue Expressions::stringCall(const StorageLocation& base,const std::string& method,const Arguments& args) {
    if (method=="len") {
        checkCount(args,0,method);
        return length(base);
    }
    if (method=="copy") {
        checkCount(args,0,method);
        return copyString(core.loadValue(base));
    }
    if (method!="substr") {throw std::invalid_argument("Unknown string method: "+method);}
    checkCount(args,2,method);
    const auto text=keep(core.loadValue(base));
    requirePointer(text);
    const auto start=core.convertIndex(emit(*args[0]));
    const auto end=core.convertIndex(emit(*args[1]));
    const auto result=core.callRuntime(RuntimeFunction::StringSubstring,{{"i8*",text.reg},{"i64",start.reg},{"i64",end.reg}});
    return {result,text.type};
}

IRValue Expressions::copyString(const IRValue& value) {
    return memory::copy(llvm,core,out,module,value);
}

IRValue Expressions::stringOperation(const std::string& op,IRValue left,IRValue right) {
    const auto string=core.resolveType("string");
    const auto boolean=core.resolveType("bool");
    keep(right);
    if (op=="+") {
        if (left.type.kind!=TypeKind::String) {left=keep(convert(left,string));}
        if (right.type.kind!=TypeKind::String) {right=keep(convert(right,string));}
        requirePointer(left);
        requirePointer(right);
        return {core.callRuntime(RuntimeFunction::StringConcat,{{"i8*",left.reg},{"i8*",right.reg}}),string};
    }
    if ((op!="=="&&op!="!=")||left.type.kind!=TypeKind::String||right.type.kind!=TypeKind::String) {throw std::invalid_argument("Invalid string operation: "+op);}
    const auto a=llvm.__emitBinaryOp("==","i8*",false,left.reg,"null",out);
    const auto b=llvm.__emitBinaryOp("==","i8*",false,right.reg,"null",out);
    const auto either=llvm.__emitBinaryOp("|","i1",false,a,b,out);
    const auto compareNull=[&]() {return IRValue{llvm.__emitBinaryOp("&","i1",false,a,b,out),boolean};};
    const auto compareText=[&]() {return IRValue{core.callRuntime(RuntimeFunction::StringEquals,{{"i8*",left.reg},{"i8*",right.reg}}),boolean};};
    auto result=select({either,boolean},boolean,compareNull,compareText);
    if (op=="!=") {result.reg=llvm.__emitBinaryOp("^","i1",false,result.reg,"1",out);}
    return result;
}
}
