#pragma once

#include <cstddef>
#include <iosfwd>
#include <string>
#include <unordered_map>
#include <vector>

#include "class_layout.h"
#include "function.h"
#include "storage.h"

namespace codegen {

struct ModuleContext {
   std::unordered_map<std::string, CodeGenFunctionSignature> functions;
   std::unordered_map<std::string, ClassLayout> classLayouts;
   std::unordered_map<std::string, StorageLocation> globals;
};

struct ScopeContext {
   std::unordered_map<std::string, StorageLocation> locals;
   std::size_t gcRootCount = 0;
};

struct ControlTarget {
   std::string label;
   std::size_t scopeDepth = 0;
};

struct ControlFlowContext {
   std::vector<ControlTarget> breakTargets;
   std::vector<ControlTarget> continueTargets;
};

struct FunctionContext {
   std::string irName;
   const CodeGenFunctionSignature* function = nullptr;
   std::string currentClass;
   std::string selfRef;

   std::vector<ScopeContext> scopes;
   ControlFlowContext control;
   bool blockTerminated = false;
   std::ostream* stackSlots=nullptr;
};

}
