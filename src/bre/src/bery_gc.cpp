#include "../include/bery_gc.h"
#include "../include/bery_runtime.h"
#include "../include/bery_object.h"
#include "../include/bery_gc_roots.h"
#include "../include/bery_alloc.h"
#include "../include/bery_type_registry.h"
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <limits>


bool bery_gc_should_collect() {
    if (!g_beryRuntime.gcEnabled) {
        return false;
    }

    return g_beryRuntime.allocationCount >= g_beryRuntime.nextAllocationThreshold
        || g_beryRuntime.totalAllocated >= g_beryRuntime.nextHeapThreshold;
}

static void markObject(BeryObjectHeader* header, std::vector<BeryObjectHeader*>& list) {
    if (header->marked) return;
    header->marked = 1;
    list.push_back(header);
}
static std::vector<BeryObjectHeader*>* g_markList = nullptr;

static void markPayload(void* payload) {
    if (!payload) return;
    markObject(bery_header_from_payload(payload), *g_markList);
}
static void markPhase() {
    std::vector<BeryObjectHeader*> list;
    Root* root = bery_gc_roots_head();

    while(root) {
        void* obj = *(root->slot);
        if(obj) {
            BeryObjectHeader* header = bery_header_from_payload(obj);
            markObject(header, list);
        }

        root = root->next;
    }

    while(!list.empty()) {
        BeryObjectHeader* header = list.back();
        list.pop_back();

        BeryTypeInfo* type = bery_type_lookup(header->typeId);
        if(!type) continue;

        char* payload = reinterpret_cast<char*>(header) + sizeof(BeryObjectHeader);
        for (size_t i = 0; i < type->pointerFieldCount; i++) {
            size_t offset = type->pointerFields[i].offset;
            void* fieldValue = *reinterpret_cast<void**>(payload + offset);
            if (fieldValue) {
                BeryObjectHeader* fieldHeader = bery_header_from_payload(fieldValue);
                markObject(fieldHeader, list);
            }
        }
        if (type->trace) {
            g_markList = &list;
            type->trace(payload, markPayload);
        }
    }
}


static void sweepPhase() {
    BeryObjectHeader** current = &g_beryRuntime.heapHead;
    while (*current) {
        BeryObjectHeader* obj = *current;
        if (obj->marked) {
            obj->marked = 0;
            current = &obj->next;
        } else {
            *current = obj->next;

            BeryTypeInfo* type = bery_type_lookup(obj->typeId);
            if (type && type->destructor) {
                void* payload = reinterpret_cast<char*>(obj) + sizeof(BeryObjectHeader);
                type->destructor(payload);
            }

            g_beryRuntime.totalAllocated -= obj->size;
            g_beryRuntime.totalObjectsLive -= 1;
            free(obj);
        }
    }
}

void bery_gc_collect() {
    markPhase();
    sweepPhase();

    g_beryRuntime.allocationCount = 0;

    const size_t live = g_beryRuntime.totalAllocated;
    const size_t limit = std::numeric_limits<size_t>::max();

    const size_t target = live > limit / 2 ? limit : live * 2;

    g_beryRuntime.nextHeapThreshold = std::max(BERY_GC_HEAP_SIZE_THRESHHOLD, target);
    g_beryRuntime.nextAllocationThreshold = std::max(
        static_cast<size_t>(BERY_GC_ALLOC_THRESHHOLD),
        g_beryRuntime.totalObjectsLive
    );
}