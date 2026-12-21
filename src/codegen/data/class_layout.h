#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

struct ASTNode;

namespace codegen {

struct ClassLayout {
   std::string name;
   std::string parentName;
   std::vector<std::pair<std::string, std::string>> fields;
   std::string llvmStructType;
   std::unordered_map<std::string, int> fieldIndex;
   std::size_t instanceSize = 0;
   std::vector<ASTNode*> fieldInitializers;
   bool hasConstructor = false;
   std::string constructorOwner = "";
   bool hasDestructor = false;
   std::string destructorOwner = "";
};

} 
