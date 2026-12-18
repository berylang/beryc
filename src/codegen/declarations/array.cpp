#include "declarations.h"
#include "../memory/memory.h"

namespace codegen {
namespace {
void checkArray(const ArrayDeclNode& node,const TypeInfo& type,const TypeInfo& item) {
    const bool dynamic=type.kind==TypeKind::DynamicArray;
    const bool resizable=node.dimensions.size()==1&&node.dimensions.front()==-1;
    if (item.beryType!=node.elementType||dynamic!=resizable||(!dynamic&&type.dimensions!=node.dimensions)) {throw std::invalid_argument("Array storage mismatch: "+node.name);}
    if (node.valueExpr&&(!dynamic||!node.initializers.empty())) {throw std::invalid_argument("Invalid array initializer: "+node.name);}
    if (!dynamic&&node.initializers.size()>type.size/item.size) {throw std::out_of_range("Too many initializers for "+node.name);}
    for (const auto& value:node.initializers) {
        if (!value) {throw std::invalid_argument("Missing initializer for "+node.name);}
    }
}
}

void Declarations::initializeArray(const ArrayDeclNode& node,const StorageLocation& slot,LLVMHelper& llvm,Core& core,std::ostream& out,const Initializer& evaluate) {
    const auto& type=slot.type;
    const auto item=core.elementType(type);
    checkArray(node,type,item);
    const auto count=node.initializers.size();
    if ((node.valueExpr||count)&&!evaluate) {throw std::invalid_argument("Missing array initializer emitter");}
    if (node.valueExpr) {
        core.storeValue(slot,evaluate(*node.valueExpr,type));
        return;
    }
    const bool dynamic=type.kind==TypeKind::DynamicArray;
    std::string flat;
    if (dynamic) {
        core.storeValue(slot,memory::allocateArray(core,type,count));
    } else if (count) {flat=llvm.__emitBitcast(type.llvmType+"*",slot.address,item.llvmType+"*",out);}
    const auto indexType=core.resolveType("bigint");
    for (std::size_t i=0;i<count;++i) {
        const IRValue index{std::to_string(i),indexType};
        StorageLocation target;
        if (dynamic) {target=core.resolveArrayElement(slot,{index});}
        else {
            const auto address=llvm.__emitTypedGEP(item.llvmType,flat,{{"i64",index.reg}},true,out);
            target={StorageKind::FixedArrayElement,item,address,{},{}};
        }
        core.storeValue(target,evaluate(*node.initializers[i],item));
    }
}

void Declarations::array(const ArrayDeclNode& node) {
    const auto type=core.arrayType(node.elementType,node.dimensions);
    const auto slot=core.declareLocal(node.name,type);
    auto binding=fn.scopes.back().locals.extract(node.name);
    const auto evaluate=[&](ASTNode& value,const TypeInfo& target) {return initialValue(value,target);};
    try {
        initializeArray(node,slot,llvm,core,out,evaluate);
    } catch (...) {
        fn.scopes.back().locals.insert(std::move(binding));
        throw;
    }
    fn.scopes.back().locals.insert(std::move(binding));
}
}
