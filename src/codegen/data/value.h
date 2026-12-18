#pragma once

#include <string>
#include "types.h"

namespace codegen {

struct IRValue {
   std::string reg;
   TypeInfo type;
};

}
