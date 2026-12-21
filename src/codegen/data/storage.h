#pragma once

#include <string>
#include "types.h"

namespace codegen {

enum class StorageKind { Unknown, Local, Global, Field, FixedArrayElement, DynamicArrayElement};

struct StorageLocation {
   StorageKind kind = StorageKind::Unknown;
   TypeInfo type;
   std::string address;
   std::string arrayRegister;
   std::string indexRegister;
};

} 
