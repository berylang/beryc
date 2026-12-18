#pragma once
#include <cstdint>
#include <cstring>
#include "bery_string.h"


enum BeryElementKind : int32_t {
    BERY_ELEM_INT = 0,
    BERY_ELEM_FLOAT = 1,
    BERY_ELEM_POINTER = 2,
    BERY_ELEM_STRING = 3
};

inline bool beryElementHoldsPointer(int32_t kind) {
    return kind >= BERY_ELEM_POINTER;
}

inline uint64_t beryDoubleToSlot(double value) {
    uint64_t slot;
    memcpy(&slot, &value, sizeof(slot));
    return slot;
}

inline double berySlotToDouble(uint64_t slot) {
    double value;
    memcpy(&value, &slot, sizeof(value));
    return value;
}

inline uint64_t beryPtrToSlot(void* value) {
    return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(value));
}

inline void* berySlotToPtr(uint64_t slot) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(slot));
}

inline bool beryElementsEqual(int32_t kind, uint64_t a, uint64_t b) {
    if (kind == BERY_ELEM_FLOAT) return berySlotToDouble(a) == berySlotToDouble(b);
    if (kind == BERY_ELEM_STRING) {
        BeryString* left = static_cast<BeryString*>(berySlotToPtr(a));
        BeryString* right = static_cast<BeryString*>(berySlotToPtr(b));
        if (!left || !right) return left == right;
        return bery_string_equals(left, right);
    }
    return a == b;
}