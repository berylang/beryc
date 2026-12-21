#pragma once

#include <string>
#include <vector>

// @function signature data
struct CodeGenFunctionSignature {
   std::string returnType;
   std::vector<std::string> parameterTypes;
};
