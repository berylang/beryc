#include "core.h"
#include "../memory/memory.h"

namespace codegen {
namespace {

void checkSlot(const std::string& name, const TypeInfo& type) {
    if (name.empty() || type.kind == TypeKind::Void || type.kind == TypeKind::Unknown || type.llvmType.empty() || type.alignment == 0) {throw std::invalid_argument("invalid storage declaration: " + name);}
}

void checkLocation(const StorageLocation& location) {
    if (location.kind == StorageKind::DynamicArrayElement) {
        if (location.arrayRegister.empty() || location.indexRegister.empty()) {throw std::invalid_argument("missing dynamic array operands");}
    } else if (location.kind == StorageKind::Unknown || location.address.empty()) {
        throw std::invalid_argument("invalid storage address");
    }
}

}

const StorageLocation* Core::findStorage(const std::string& name) const {
    for (auto it = fn.scopes.rbegin(); it != fn.scopes.rend(); ++it) {
        const auto found = it->locals.find(name);
        if (found != it->locals.end()) {return &found->second;}
    }
    const auto global = mod.globals.find(name);
    return global == mod.globals.end() ? nullptr : &global->second;
}

StorageLocation Core::lookupStorage(const std::string& name) const {
    if (const auto* slot = findStorage(name)) {return *slot;}
    throw std::invalid_argument("unknown storage: " + name);
}

StorageLocation Core::declareGlobal(const std::string& name, const TypeInfo& type) {
    checkSlot(name, type);
    StorageLocation slot{StorageKind::Global, type, llvm.__globalRef(name), {}, {}};
    if (!mod.globals.emplace(name, slot).second) {throw std::invalid_argument("duplicate global: " + name);}
    return slot;
}

StorageLocation Core::declareLocal(const std::string& name, const TypeInfo& type) {
    requireOpenBlock();
    checkSlot(name, type);
    if (fn.scopes.empty()) {throw std::logic_error("local outside a scope");}
    auto& locals = fn.scopes.back().locals;
    if (locals.count(name)) {throw std::invalid_argument("duplicate local: " + name);}

    const auto address = llvm.__emitNamedAlloca(name,type.llvmType,fn.stackSlots?*fn.stackSlots:out);
    StorageLocation slot{StorageKind::Local, type, address, {}, {}};
    locals.emplace(name, slot);
    if (type.isHeapTracked||type.kind==TypeKind::FixedArray) {
        clearStorage(slot);
        registerRoot(slot);
    }
    return slot;
}

StorageLocation Core::declareParameter(const std::string& name, const IRValue& argument) {
    const auto slot = declareLocal(name, argument.type);
    storeValue(slot, argument);
    return slot;
}

IRValue Core::loadValue(const StorageLocation& location) {
    requireOpenBlock();
    checkLocation(location);
    const auto& type = location.type;
    auto ptr = location.address;
    if (location.kind == StorageKind::DynamicArrayElement) {
        const auto box = callRuntime(RuntimeFunction::ArrayGet, {{"i8*", location.arrayRegister}, {"i64", location.indexRegister}});
        requirePointer("i8*", box);
        ptr = llvm.__emitBitcast("i8*", box, type.llvmType + "*", out);
    }
    if (type.kind == TypeKind::FixedArray) {
        const auto result = llvm.__uniqueReg();
        out << "    " << result << " = load " << type.llvmType << ", " << type.llvmType << "* " << ptr << ", align " << type.alignment << "\n";
        return {result, type};
    }
    return {llvm.__emitLoad(type.llvmType, ptr, out), type};
}

void Core::storeValue(const StorageLocation& location, const IRValue& value) {
    checkLocation(location);
    const auto& type = location.type;
    const auto converted = convertValue(value, type);
    if (location.kind == StorageKind::DynamicArrayElement) {
        memory::writeElement(llvm,*this,out,RuntimeFunction::ArraySet,location.arrayRegister,location.indexRegister,converted);
    } else if (type.kind == TypeKind::FixedArray) {
        out << "    store " << type.llvmType << " " << converted.reg << ", " << type.llvmType << "* " << location.address << ", align " << type.alignment << "\n";
    } else {
        llvm.__emitStore(type.llvmType, converted.reg, location.address, out);
    }
}

void Core::clearStorage(const StorageLocation& location) {
    storeValue(location, defaultValue(location.type));
}

IRValue Core::arrayLength(const StorageLocation& array) {
    const auto element = elementType(array.type);
    const auto result = resolveType("bigint");
    if (array.type.kind == TypeKind::FixedArray) {return {std::to_string(array.type.size / element.size), result};}
    const auto value = loadValue(array);
    requirePointer(value.type.llvmType, value.reg);
    return {callRuntime(RuntimeFunction::ArrayLength, {{"i8*", value.reg}}), result};
}

}
