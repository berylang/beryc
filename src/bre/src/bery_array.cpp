#include "../include/bery_array.h"
#include "../include/bery_alloc.h"
#include "../include/bery_gc_roots.h"
#include "../include/bery_type_registry.h"
#include <cstdlib>
#include <cstring>
#include <limits>

uint32_t g_beryArrayTypeId=0;

namespace {
uint32_t pointerBoxType=0;
BeryFieldInfo pointerField{0};

void traceArray(void* payload,BeryMarkFn mark) {
    const auto* array=static_cast<const BeryArray*>(payload);
    mark(array->data);
    for (size_t i=0;i<array->length;++i) {mark(array->data[i]);}
}

void reserve(BeryArray* array,size_t count,void* element) {
    if (count<=array->capacity) {return;}
    constexpr size_t limit=(std::numeric_limits<size_t>::max()-sizeof(BeryObjectHeader))/sizeof(void*);
    if (count>limit) {std::abort();}
    size_t capacity=array->capacity?array->capacity:count;
    while (capacity<count) {capacity=capacity>limit/2?count:capacity*2;}
    void* owner=array;
    bery_gc_push_root(&owner);
    bery_gc_push_root(&element);
    auto** data=static_cast<void**>(bery_alloc(sizeof(void*)*capacity,0));
    bery_gc_pop_root();
    bery_gc_pop_root();
    if (array->length) {std::memcpy(data,array->data,sizeof(void*)*array->length);}
    array->data=data;
    array->capacity=capacity;
}
}

void bery_array_init_type() {
    g_beryArrayTypeId=bery_type_register("array",sizeof(BeryArray),nullptr,0,nullptr);
    bery_type_set_trace(g_beryArrayTypeId,traceArray);
    pointerBoxType=bery_type_register("array.pointer",sizeof(void*),&pointerField,1,nullptr);
}

void* bery_array_box_pointer(void* value) {
    bery_gc_push_root(&value);
    auto** box=static_cast<void**>(bery_alloc(sizeof(void*),pointerBoxType));
    bery_gc_pop_root();
    *box=value;
    return box;
}

BeryArray* bery_array_new(size_t initialCapacity) {
    auto* array=static_cast<BeryArray*>(bery_alloc(sizeof(BeryArray),g_beryArrayTypeId));
    *array={0,0,nullptr};
    reserve(array,initialCapacity?initialCapacity:4,nullptr);
    return array;
}

void bery_array_push(BeryArray* array,void* element) {
    reserve(array,array->length+1,element);
    array->data[array->length++]=element;
}

void* bery_array_pop(BeryArray* array) {
    if (!array->length) {return nullptr;}
    return array->data[--array->length];
}

void bery_array_insert(BeryArray* array,size_t index,void* element) {
    if (index>array->length) {return;}
    reserve(array,array->length+1,element);
    for (size_t i=array->length;i>index;--i) {array->data[i]=array->data[i-1];}
    array->data[index]=element;
    ++array->length;
}

void bery_array_remove(BeryArray* array,size_t index) {
    if (index>=array->length) {return;}
    for (size_t i=index+1;i<array->length;++i) {array->data[i-1]=array->data[i];}
    --array->length;
}

void* bery_array_get(BeryArray* array,size_t index) {
    if (index>=array->length) {return nullptr;}
    return array->data[index];
}

void bery_array_set(BeryArray* array,size_t index,void* element) {
    if (index==std::numeric_limits<size_t>::max()) {std::abort();}
    reserve(array,index+1,element);
    while (array->length<=index) {array->data[array->length++]=nullptr;}
    array->data[index]=element;
}

size_t bery_array_length(BeryArray* array) {
    return array->length;
}
