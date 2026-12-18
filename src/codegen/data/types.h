#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace codegen {

enum class TypeKind {
    Unknown, Void, 
    
    Int, BigInt, Float, Double, Bool, Char, 
    
    String, Class, FixedArray, DynamicArray, 
    
    Builtin
};

struct TypeInfo {
   TypeKind kind = TypeKind::Unknown;
   std::string beryType;
   std::string llvmType;
   std::size_t size = 0;
   std::size_t alignment = 0;

   bool isPointer = false;
   bool isHeapTracked = false;
   std::string elementType;
   std::vector<int> dimensions;
};

}
