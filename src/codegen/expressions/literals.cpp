#include "expressions.h"
#include <cstdint>
#include <limits>

namespace codegen {
IRValue Expressions::literal(const ASTNode& node,const TypeInfo& expected) {
    if (node.type==NodeType::STRING_LIT) {return core.stringLiteral(static_cast<const StringLitNode&>(node).value);}
    if (node.type==NodeType::NULL_LIT) {
        if (expected.kind!=TypeKind::Unknown&&!expected.isPointer) {throw std::invalid_argument("Null needs a pointer type");}
        return {"null",expected.isPointer?expected:core.resolveType("string")};
    }
    TypeInfo type;
    switch (node.type) {
        case NodeType::INT_LIT: {
            const auto n=static_cast<const IntLitNode&>(node).value;
            const bool wide=n<std::numeric_limits<std::int32_t>::min()||n>std::numeric_limits<std::int32_t>::max();
            type=core.resolveType(wide||expected.kind==TypeKind::BigInt?"bigint":"int");
            if (isFloatingType(expected.kind)) {type=expected;}
            break;
        }
        case NodeType::DECIMAL_LIT: type=core.resolveType(expected.kind==TypeKind::Double?"double":"float");break;
        case NodeType::BOOL_LIT: type=core.resolveType("bool");break;
        case NodeType::CHAR_LIT: type=core.resolveType("char");break;
        default: throw std::invalid_argument("Invalid literal");
    }
    const auto value=core.extractConstant(node,type);
    if (!value) {throw std::invalid_argument("Invalid literal at line "+std::to_string(node.line));}
    return *value;
}
}
