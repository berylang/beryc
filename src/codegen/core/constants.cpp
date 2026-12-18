#include "core.h"
#include "../../parser/ast/expressions.h"
#include "../../parser/ast/literals.h"

#include <cmath>
#include <cstdint>
#include <limits>

namespace codegen {

IRValue Core::defaultValue(const TypeInfo& type) const {
    switch (type.kind) {
        case TypeKind::Unknown: throw std::invalid_argument("no default for unresolved type");
        case TypeKind::Void: return {"", type};
        case TypeKind::FixedArray: return {"zeroinitializer", type};
        case TypeKind::Float:
        case TypeKind::Double: return {"0.0", type};
        default: return {type.isPointer ? "null" : "0", type};
    }
}

std::optional<IRValue> Core::extractConstant(const ASTNode& node, const TypeInfo& target) const {
    const ASTNode* expr = &node;
    bool negate = false;
    while (expr && (expr->type == NodeType::GROUPED_EXPR || expr->type == NodeType::UNARY_EXPR)) {
        if (expr->type == NodeType::GROUPED_EXPR) {
            expr = static_cast<const GroupedExprNode*>(expr)->expression.get();
        } else {
            const auto* unary = static_cast<const UnaryExprNode*>(expr);
            if (unary->optr != "-") return std::nullopt;
            negate = !negate;
            expr = unary->operand.get();
        }
    }
    if (!expr) throw std::invalid_argument("missing constant operand");

    const auto kind = target.kind;
    const auto floating = [&](double n) -> IRValue {
        if (!std::isfinite(n) || (kind == TypeKind::Float && std::abs(n) > std::numeric_limits<float>::max()))
            throw std::out_of_range("floating constant out of range");
        return {kind == TypeKind::Float ? llvm.__formatFloatHexConstant(n) : llvm.__formatDoubleConstant(n), target};
    };

    switch (expr->type) {
        case NodeType::INT_LIT: {
            auto n = static_cast<const IntLitNode*>(expr)->value;
            if (negate && n == std::numeric_limits<long long>::min()) throw std::out_of_range("integer negation overflow");
            if (negate) n = -n;
            if (isFloatingType(kind)) return floating(static_cast<double>(n));
            if (kind != TypeKind::Int && kind != TypeKind::BigInt) return std::nullopt;
            if (kind == TypeKind::Int && (n < std::numeric_limits<std::int32_t>::min() ||n > std::numeric_limits<std::int32_t>::max()))
                throw std::out_of_range("integer constant out of range");
            return IRValue{std::to_string(n), target};
        }
        case NodeType::DECIMAL_LIT: {
            if (!isFloatingType(kind)) return std::nullopt;
            const auto n = static_cast<const DecimalLitNode*>(expr)->value;
            return floating(negate ? -n : n);
        }
        case NodeType::BOOL_LIT:
            if (!negate && kind == TypeKind::Bool)
                return IRValue{static_cast<const BoolLitNode*>(expr)->value ? "1" : "0", target};
            break;
        case NodeType::CHAR_LIT:
            if (!negate && kind == TypeKind::Char)
                return IRValue{std::to_string(static_cast<const CharLitNode*>(expr)->value), target};
            break;
        case NodeType::NULL_LIT:
            if (!negate && target.isPointer) return IRValue{"null", target};
            break;
        default: break;
    }
    return std::nullopt;
}

IRValue Core::stringLiteral(const std::string& text) {
    requireOpenBlock();
    const auto bytes = llvm.__emitGlobalStringConstant(text);
    return {callRuntime(RuntimeFunction::StringLiteral, {{"i8*", bytes}}), resolveType("string")};
}

}