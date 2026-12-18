#include "declarations.h"
#include <cstdint>
#include <limits>
#include <unordered_set>

namespace codegen {
void Declarations::enumMembers(const EnumDeclNode& node,Core& core,const EnumMember& emit) {
    if (node.name.empty()||!emit) {throw std::invalid_argument("Invalid enumeration");}
    const auto type=core.resolveType("int");
    std::unordered_set<std::string> names;
    for (const auto& member:node.values) {
        if (member.empty()||!names.insert(member).second) {throw std::invalid_argument("Invalid or duplicate enum member: "+node.name+"."+member);}
    }
    for (std::size_t i=0;i<node.values.size();++i) {
        if (i>static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max())) {throw std::overflow_error("Too many enum members: "+node.name);}
        emit(node.name+"."+node.values[i],{std::to_string(i),type});
    }
}

void Declarations::enumeration(const EnumDeclNode& node) {
    const auto bind=[&](const std::string& name,const IRValue& value) {
        const auto slot=core.declareLocal(name,value.type);
        core.storeValue(slot,value);
    };
    enumMembers(node,core,bind);
}
}
