#include "../include/bery_stack.h"
#include "../include/bery_alloc.h"
#include "../include/bery_type_registry.h"
#include "../include/bery_native.h"
#include "../include/bery_slot.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

uint32_t g_beryStackTypeId = 0;

static constexpr size_t STACK_INITIAL_CAPACITY = 8;

static void stackPanic(const char* message) {
    bery_output_flush();
    fprintf(stderr, "Bery: panic: %s\n", message);
    std::exit(1);
}

static void destroyStack(void* payload) {
    BeryStack* stack = static_cast<BeryStack*>(payload);
    free(stack->data);
    stack->data = nullptr;
}

// a stack of pointers keeps its live elements alive; popped slots past 'length' are not traced
static void traceStack(void* payload, BeryMarkFn mark) {
    BeryStack* stack = static_cast<BeryStack*>(payload);
    if (!stack->holdsPointers) return;
    for (size_t i = 0; i < stack->length; i++) {
        mark(reinterpret_cast<void*>(static_cast<uintptr_t>(stack->data[i])));
    }
}

void bery_stack_init_type() {
    g_beryStackTypeId = bery_type_register("stack", sizeof(BeryStack), nullptr, 0, destroyStack);
    bery_type_set_trace(g_beryStackTypeId, traceStack);
}

BeryStack* bery_stack_new(int32_t elemKind) {
    BeryStack* stack = static_cast<BeryStack*>(bery_alloc(sizeof(BeryStack), g_beryStackTypeId));
    stack->length = 0;
    stack->capacity = 0;
    stack->data = nullptr;
    stack->holdsPointers = beryElementHoldsPointer(elemKind) ? 1 : 0;
    return stack;
}

static void pushSlot(BeryStack* stack, uint64_t slot) {
    if (stack->length == stack->capacity) {
        size_t newCapacity = stack->capacity == 0 ? STACK_INITIAL_CAPACITY : stack->capacity * 2;
        uint64_t* newData = static_cast<uint64_t*>(realloc(stack->data, sizeof(uint64_t) * newCapacity));
        if (!newData) stackPanic("out of memory while growing a stack");
        stack->data = newData;
        stack->capacity = newCapacity;
    }
    stack->data[stack->length] = slot;
    stack->length += 1;
}

static uint64_t popSlot(BeryStack* stack) {
    if (stack->length == 0) stackPanic("pop from an empty stack");
    stack->length -= 1;
    return stack->data[stack->length];
}

static uint64_t topSlot(BeryStack* stack) {
    if (stack->length == 0) stackPanic("top of an empty stack");
    return stack->data[stack->length - 1];
}

static uint64_t doubleToSlot(double value) {
    uint64_t slot;
    memcpy(&slot, &value, sizeof(slot));
    return slot;
}

static double slotToDouble(uint64_t slot) {
    double value;
    memcpy(&value, &slot, sizeof(value));
    return value;
}

void bery_stack_push_i64(BeryStack* stack, int64_t value) {
    pushSlot(stack, static_cast<uint64_t>(value));
}

int64_t bery_stack_pop_i64(BeryStack* stack) {
    return static_cast<int64_t>(popSlot(stack));
}

int64_t bery_stack_top_i64(BeryStack* stack) {
    return static_cast<int64_t>(topSlot(stack));
}

void bery_stack_push_f64(BeryStack* stack, double value) {
    pushSlot(stack, doubleToSlot(value));
}

double bery_stack_pop_f64(BeryStack* stack) {
    return slotToDouble(popSlot(stack));
}

double bery_stack_top_f64(BeryStack* stack) {
    return slotToDouble(topSlot(stack));
}

void bery_stack_push_ptr(BeryStack* stack, void* value) {
    pushSlot(stack, static_cast<uint64_t>(reinterpret_cast<uintptr_t>(value)));
}

void* bery_stack_pop_ptr(BeryStack* stack) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(popSlot(stack)));
}

void* bery_stack_top_ptr(BeryStack* stack) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(topSlot(stack)));
}

int64_t bery_stack_len(BeryStack* stack) {
    return static_cast<int64_t>(stack->length);
}

int32_t bery_stack_is_empty(BeryStack* stack) {
    return stack->length == 0 ? 1 : 0;
}

void bery_stack_clear(BeryStack* stack) {
    stack->length = 0;
}