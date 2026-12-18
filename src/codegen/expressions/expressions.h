#pragma once
#include "../core/core.h"
#include "../../parser/ast/functions.h"
#include "../../parser/ast/expressions.h"
#include "../../parser/ast/literals.h"
#include "../../parser/ast/arraydeclare.h"
#include "../../parser/ast/vardecl.h"
#include "../../sema/builtin_types.h"
#include <memory>

namespace codegen {
namespace oop {class Objects;}
class Expressions {
public:
    using Lookup=std::function<std::optional<StorageLocation>(const std::string&)>;
    using Arguments=std::vector<std::unique_ptr<ASTNode>>;
    Expressions(LLVMHelper& llvm,ModuleContext& module,FunctionContext& function,std::ostream& out,Lookup lookup={});
    IRValue emit(const ASTNode& node,const TypeInfo& expected={});
    IRValue valueFor(const ASTNode& node,const TypeInfo& target);
    IRValue clone(const IRValue& value);
    StorageLocation location(const ASTNode& node);

private:
    LLVMHelper& llvm;
    ModuleContext& module;
    FunctionContext& fn;
    std::ostream& out;
    Core core;
    Lookup lookup;
    oop::Objects objects();

    IRValue evaluate(const ASTNode& node,const TypeInfo& expected);
    IRValue literal(const ASTNode& node,const TypeInfo& expected);
    IRValue identifier(const IdentNode& node);
    IRValue unary(const UnaryExprNode& node);
    IRValue binary(const BinaryExprNode& node);
    IRValue assignment(const AssignmentExprNode& node);
    IRValue ternary(const TernaryExprNode& node);
    IRValue between(const BetweenExprNode& node);
    IRValue index(const IndexExprNode& node);
    IRValue cast(const CastExprNode& node);
    IRValue call(const CallExprNode& node);
    IRValue newBuiltin(const NewBuiltinExprNode& node);

    IRValue convert(const IRValue& value,const TypeInfo& target);
    IRValue operation(const std::string& op,IRValue left,IRValue right);
    IRValue stringOperation(const std::string& op,IRValue left,IRValue right);
    IRValue logical(const BinaryExprNode& node);
    IRValue select(const IRValue& condition,const TypeInfo& type,const std::function<IRValue()>& yes,const std::function<IRValue()>& no);
    IRValue step(const UnaryExprNode& node);
    IRValue copyString(const IRValue& value);

    std::optional<StorageLocation> find(const std::string& name) const;
    StorageLocation resolve(const std::string& name);
    StorageLocation elementAt(const StorageLocation& base,const Arguments& args);
    StorageLocation indexed(const StorageLocation& base,const IndexExprNode& node);
    IRValue length(const StorageLocation& base);
    IRValue stringCall(const StorageLocation& base,const std::string& method,const Arguments& args);
    IRValue arrayCall(const StorageLocation& base,const std::string& method,const Arguments& args);
    IRValue builtin(const IRValue& object,const std::string& member,const Arguments* args);
    IRValue invoke(const std::string& name,const Arguments& args,const std::optional<IRValue>& receiver=std::nullopt);

    StorageLocation pin(const IRValue& value);
    IRValue keep(const IRValue& value);
    void guard(const std::string& invalid);
    void requirePointer(const IRValue& value);
    void checkCount(const Arguments& args,std::size_t expected,const std::string& name) const;
    IRValue nothing() const;
};
}
