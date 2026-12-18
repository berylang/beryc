#include "expressions.h"

namespace codegen {
std::optional<StorageLocation> Expressions::find(const std::string& name) const {
    for (auto it=fn.scopes.rbegin();it!=fn.scopes.rend();++it) {
        const auto match=it->locals.find(name);
        if (match!=it->locals.end()) {return match->second;}
    }
    if (lookup) {
        const auto match=lookup(name);
        if (match) {return match;}
    }
    const auto global=module.globals.find(name);
    if (global!=module.globals.end()) {return global->second;}
    return std::nullopt;
}

StorageLocation Expressions::resolve(const std::string& name) {
    if (!lookup) {return core.resolveIdentifier(name);}
    auto end=name.size();
    while (end!=std::string::npos&&end>0) {
        const auto prefix=name.substr(0,end);
        auto slot=find(prefix=="super"?fn.selfRef:prefix);
        if (slot) {
            while (end<name.size()) {
                const auto start=end+1;
                end=name.find('.',start);
                slot=core.resolveField(*slot,name.substr(start,end-start));
            }
            return *slot;
        }
        end=name.rfind('.',end-1);
    }
    throw std::invalid_argument("Unknown identifier: "+name);
}

IRValue Expressions::identifier(const IdentNode& node) {
    const auto direct=find(node.name);
    if (direct) {return core.loadValue(*direct);}
    const auto dot=node.name.rfind('.');
    if (dot==std::string::npos) {return core.loadValue(resolve(node.name));}
    const auto base=resolve(node.name.substr(0,dot));
    const auto member=node.name.substr(dot+1);
    const auto kind=base.type.kind;
    if (kind==TypeKind::Builtin) {return builtin(core.loadValue(base),member,nullptr);}
    if (member=="len"&&(kind==TypeKind::String||kind==TypeKind::FixedArray||kind==TypeKind::DynamicArray)) {return length(base);}
    return core.loadValue(core.resolveField(base,member));
}
}
