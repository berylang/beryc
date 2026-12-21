#pragma once

#include "../data/context.h"
#include "../data/value.h"
#include "../../llvm/LLVMHelper.h"

#include <functional>
#include <optional>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace codegen {

enum class RuntimeFunction {
    Startup, Shutdown, SetGC, Alloc, ObjectDestroy, TypeRegister, PushRoot, PopRoot,
    ArrayNew, ArrayLength, ArrayGet, ArraySet, ArrayPush, ArrayPop, ArrayInsert, ArrayRemove,
    StringLiteral, StringCopy, StringConcat, StringEquals, StringLength, StringCharAt,
    StringSubstring, ToStringInt, ToStringBigInt, ToStringFloat, ToStringDouble,
    ToStringChar, ToStringBool, Trap
};

using Operand = std::pair<std::string, std::string>;
using IndexEmitter = std::function<IRValue(ASTNode*)>;

bool isIntegerType(TypeKind kind);
bool isFloatingType(TypeKind kind);
bool isNumericType(TypeKind kind);

class Core {
public:
    Core(LLVMHelper& emitter, ModuleContext& module, FunctionContext& function, std::ostream& stream): llvm(emitter), mod(module), fn(function), out(stream) {}

    TypeInfo resolveType(const std::string& name) const;
    TypeInfo arrayType(const std::string& element, const std::vector<int>& dimensions) const;
    TypeInfo elementType(const TypeInfo& array) const;
    IRValue convertValue(const IRValue& value, const TypeInfo& target);
    IRValue convertIndex(const IRValue& index);
    std::pair<IRValue, IRValue> promoteOperands(const IRValue& a, const IRValue& b);

    IRValue defaultValue(const TypeInfo& type) const;
    std::optional<IRValue> extractConstant(const ASTNode& node, const TypeInfo& target) const;
    IRValue stringLiteral(const std::string& text);

    StorageLocation declareGlobal(const std::string& name, const TypeInfo& type);
    StorageLocation declareLocal(const std::string& name, const TypeInfo& type);
    StorageLocation declareParameter(const std::string& name, const IRValue& argument);
    StorageLocation lookupStorage(const std::string& name) const;
    IRValue loadValue(const StorageLocation& location);
    void storeValue(const StorageLocation& location, const IRValue& value);
    void clearStorage(const StorageLocation& location);
    IRValue arrayLength(const StorageLocation& array);

    StorageLocation resolveLocation(const ASTNode& node, const IndexEmitter& evaluate = {});
    StorageLocation resolveIdentifier(const std::string& name);
    StorageLocation resolveField(const StorageLocation& base, const std::string& field);
    StorageLocation resolveArrayElement(const StorageLocation& base,const std::vector<IRValue>& indices);

    void enterScope();
    void leaveScope();
    void registerRoot(const StorageLocation& slot);
    void emitCleanupUntil(std::size_t depth);
    void pushLoopTargets(const std::string& end, const std::string& next);
    void popLoopTargets();
    void pushSwitchTarget(const std::string& end);
    void popSwitchTarget();
    void emitBreak();
    void emitContinue();
    void emitReturn(const std::optional<IRValue>& value = std::nullopt);
    void beginBlock(const std::string& label);
    void branch(const std::string& label);
    void branchIf(const IRValue& condition, const std::string& yes, const std::string& no);

    std::string callRuntime(RuntimeFunction id, const std::vector<Operand>& args = {});

private:
    LLVMHelper& llvm;
    ModuleContext& mod;
    FunctionContext& fn;
    std::ostream& out;

    const StorageLocation* findStorage(const std::string& name) const;
    void requireOpenBlock() const;
    void jumpTo(const ControlTarget& target);
    void trapIf(const std::string& condition);
    void requirePointer(const std::string& type, const std::string& value);
    void pushRoot(const std::string& type, const std::string& address);
    void popRoots(std::size_t count);
    void repeat(std::size_t count, const std::function<void(const std::string&)>& body);
    IRValue toString(const IRValue& value);
};

}
