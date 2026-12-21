#include "builtins.h"
#include "../memory/memory.h"

namespace codegen {
StorageLocation Expressions::elementAt(const StorageLocation& base,const Arguments& args) {
    const bool fixed=base.type.kind==TypeKind::FixedArray;
    if (!fixed&&base.type.kind!=TypeKind::DynamicArray) {throw std::invalid_argument("Expected array for indexing");}
    checkCount(args,fixed?base.type.dimensions.size():1,"array index");
    const auto array=fixed?base:pin(core.loadValue(base));
    std::vector<IRValue> indices;
    indices.reserve(args.size());
    for (const auto& expr:args) {indices.push_back(emit(*expr));}
    return core.resolveArrayElement(array,indices);
}

IRValue Expressions::arrayCall(const StorageLocation& base,const std::string& method,const Arguments& args) {
    if (method=="len") {
        checkCount(args,0,method);
        return length(base);
    }
    if (method=="get") {return core.loadValue(elementAt(base,args));}
    if (base.type.kind!=TypeKind::DynamicArray) {throw std::invalid_argument("Resizable array required for "+method);}
    if (method!="push"&&method!="pop"&&method!="insert"&&method!="remove") {throw std::invalid_argument("Unknown array method: "+method);}
    checkCount(args,method=="insert"?2:method=="pop"?0:1,method);
    const auto array=core.loadValue(base);
    requirePointer(array);
    if (method=="pop") {
        core.callRuntime(RuntimeFunction::ArrayPop,{{"i8*",array.reg}});
        return nothing();
    }
    keep(array);
    std::string position;
    if (method!="push") {
        position=core.convertIndex(emit(*args.front())).reg;
        guard(llvm.__emitBinaryOp("<","i64",false,position,"0",out));
    }
    if (method=="remove") {
        core.callRuntime(RuntimeFunction::ArrayRemove,{{"i8*",array.reg},{"i64",position}});
        return nothing();
    }
    const auto item=core.elementType(array.type);
    const auto value=valueFor(*args.back(),item);
    if (method=="insert") {
        const auto count=core.callRuntime(RuntimeFunction::ArrayLength,{{"i8*",array.reg}});
        guard(llvm.__emitBinaryOp(">","i64",false,position,count,out));
    }
    memory::writeElement(llvm,core,out,method=="push"?RuntimeFunction::ArrayPush:RuntimeFunction::ArrayInsert,array.reg,position,value);
    return nothing();
}
}
