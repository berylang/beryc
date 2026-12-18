#include "statements.h"
#include "../builtins/builtins.h"

namespace codegen {
void StatementEmitter::forIn(const ForInNode& node) {
    if (!node.iterableOrStart||!node.body||node.varName.empty()) {throw std::invalid_argument("Incomplete for-in loop");}
    if (node.rangeEnd) {scoped([&]() {range(node);});}
    else {scoped([&]() {collection(node);});}
}

void StatementEmitter::require(const IRValue& valid) {
    const auto pass=llvm.__uniqueLabel("for_in_valid");
    const auto fail=llvm.__uniqueLabel("for_in_invalid");
    core.branchIf(valid,pass,fail);
    core.beginBlock(fail);
    core.callRuntime(RuntimeFunction::Trap);
    out<<"    unreachable\n";
    fn.blockTerminated=true;
    core.beginBlock(pass);
}

IRValue StatementEmitter::direction(const IRValue& step) {
    const auto zero=core.defaultValue(step.type);
    const auto positive=compare(">",step,zero);
    const auto negative=compare("<",step,zero);
    const auto valid=llvm.__emitBinaryOp("|","i1",false,positive.reg,negative.reg,out);
    require({valid,positive.type});
    return positive;
}

IRValue StatementEmitter::choose(const IRValue& flag,const IRValue& yes,const IRValue& no) {
    if (flag.reg=="1") {return yes;}
    if (flag.reg=="0") {return no;}
    if (flag.type.kind!=TypeKind::Bool||yes.type.llvmType!=no.type.llvmType) {throw std::logic_error("Invalid loop selection");}
    const auto result=llvm.__uniqueReg();
    out<<"    "<<result<<" = select i1 "<<flag.reg<<", "<<yes.type.llvmType<<" "<<yes.reg<<", "<<no.type.llvmType<<" "<<no.reg<<"\n";
    return {result,yes.type};
}

void StatementEmitter::advance(const StorageLocation& cursor,const IRValue& step,const IRValue& forward,const std::string& test,const std::string& end) {
    const auto current=core.loadValue(cursor);
    const auto& type=cursor.type;
    const auto reg=llvm.__emitBinaryOp("+",type.llvmType,isFloatingType(type.kind),current.reg,step.reg,out);
    const IRValue next{reg,type};
    const auto rising=compare(">",next,current);
    const auto progress=forward.reg=="1"?rising:choose(forward,rising,compare("<",next,current));
    core.storeValue(cursor,next);
    core.branchIf(progress,test,end);
}

void StatementEmitter::range(const ForInNode& node) {
    const bool infer=node.varType.empty()||node.varType=="unknown";
    const auto start=expressions.emit(*node.iterableOrStart,infer?TypeInfo{}:core.resolveType(node.varType));
    const auto& type=start.type;
    if (!isNumericType(type.kind)) {throw std::invalid_argument("Expected numeric range");}
    const auto limit=expressions.emit(*node.rangeEnd,type);
    const auto step=node.step?expressions.emit(*node.step,type):IRValue{isFloatingType(type.kind)?"1.0":"1",type};
    const auto forward=node.step?direction(step):IRValue{"1",core.resolveType("bool")};
    const auto cursor=core.declareParameter(node.varName,start);
    const auto test=[&]() {
        const auto current=core.loadValue(cursor);
        const auto ascending=compare("<=",current,limit);
        if (!node.step) {return ascending;}
        return choose(forward,ascending,compare(">=",current,limit));
    };
    const auto update=[&](const std::string& check,const std::string& end) {advance(cursor,step,forward,check,end);};
    loop(*node.body,test,{},update,false);
}

StorageLocation StatementEmitter::iterable(const ASTNode& node) {
    const ASTNode* source=&node;
    while (source->type==NodeType::GROUPED_EXPR) {
        source=static_cast<const GroupedExprNode&>(*source).expression.get();
        if (!source) {throw std::invalid_argument("Missing iterable");}
    }
    if (source->type==NodeType::IDENT&&static_cast<const IdentNode&>(*source).name.find('.')==std::string::npos) {
        const auto slot=expressions.location(*source);
        if (slot.type.kind==TypeKind::FixedArray) {return slot;}
    }
    const auto value=expressions.emit(*source);
    const auto kind=value.type.kind;
    if (kind!=TypeKind::String&&kind!=TypeKind::DynamicArray&&kind!=TypeKind::FixedArray) {throw std::invalid_argument("Cannot iterate over "+value.type.beryType);}
    return core.declareParameter(llvm.__uniqueLabel("$iterable"),value);
}

IRValue StatementEmitter::length(const StorageLocation& source) {
    if (source.type.kind!=TypeKind::String) {return core.arrayLength(source);}
    const auto text=core.loadValue(source);
    require(compare("!=",text,core.defaultValue(text.type)));
    return builtins::stringLength(core,text);
}

IRValue StatementEmitter::readItem(const StorageLocation& source,const IRValue& index) {
    if (source.type.kind==TypeKind::String) {
        const auto text=core.loadValue(source);
        return builtins::characterAt(core,text,index);
    }
    const auto slot=source.type.kind==TypeKind::FixedArray?flatElement(source,index):core.resolveArrayElement(source,{index});
    const auto item=core.loadValue(slot);
    if (item.type.kind==TypeKind::Class) {return expressions.clone(item);}
    return item;
}

void StatementEmitter::collection(const ForInNode& node) {
    const auto source=iterable(*node.iterableOrStart);
    const auto size=length(source);
    const auto zero=core.defaultValue(size.type);
    const auto step=node.step?core.convertIndex(expressions.emit(*node.step)):IRValue{"1",size.type};
    const auto forward=node.step?direction(step):IRValue{"1",core.resolveType("bool")};
    auto start=zero;
    if (node.step) {
        const auto last=llvm.__emitBinaryOp("-","i64",false,size.reg,"1",out);
        start=choose(forward,zero,{last,size.type});
    }
    const auto cursor=core.declareParameter(llvm.__uniqueLabel("$index"),start);
    const auto item=source.type.kind==TypeKind::String?core.resolveType("char"):core.elementType(source.type);
    const auto type=node.varType.empty()||node.varType=="unknown"?item:core.resolveType(node.varType);
    const auto variable=core.declareLocal(node.varName,type);
    const auto test=[&]() {
        const auto index=core.loadValue(cursor);
        const auto below=compare("<",index,size);
        if (!node.step) {return below;}
        return choose(forward,below,compare(">=",index,zero));
    };
    const auto prepare=[&]() {core.storeValue(variable,readItem(source,core.loadValue(cursor)));};
    const auto update=[&](const std::string& check,const std::string& end) {advance(cursor,step,forward,check,end);};
    loop(*node.body,test,prepare,update,false);
}
}
