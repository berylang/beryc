#pragma once
#include <cstdint>
#include <cstddef>

struct BeryStack {
    size_t length;
    size_t capacity;
    uint64_t* data;
    int32_t holdsPointers;
};

extern "C" {
    void bery_stack_init_type();

    BeryStack* bery_stack_new(int32_t holdsPointers);

    void bery_stack_push_i64(BeryStack* stack, int64_t value);
    int64_t bery_stack_pop_i64(BeryStack* stack);
    int64_t bery_stack_top_i64(BeryStack* stack);

    void bery_stack_push_f64(BeryStack* stack, double value);
    double bery_stack_pop_f64(BeryStack* stack);
    double bery_stack_top_f64(BeryStack* stack);

    void bery_stack_push_ptr(BeryStack* stack, void* value);
    void* bery_stack_pop_ptr(BeryStack* stack);
    void* bery_stack_top_ptr(BeryStack* stack);

    int64_t bery_stack_len(BeryStack* stack);
    int32_t bery_stack_is_empty(BeryStack* stack);
    void bery_stack_clear(BeryStack* stack);
}

extern uint32_t g_beryStackTypeId;