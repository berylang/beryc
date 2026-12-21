#pragma once
#include "bery_object.h"
#include <cstddef>

struct BeryRuntimeState {
    BeryObjectHeader* heapHead;
    void* rootStackHead;
    void* typeRegistry;

    size_t totalAllocated;
    size_t allocationCount;
    size_t totalObjectsLive;

    size_t nextHeapThreshold;
    size_t nextAllocationThreshold;
    bool gcEnabled;
};

extern BeryRuntimeState g_beryRuntime;

extern "C" {
    void bery_runtime_startup();
    void bery_runtime_shutdown();
    void bery_runtime_set_gc(bool enabled);
}