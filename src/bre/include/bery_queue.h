#pragma once
#include <cstdint>
#include <cstddef>

struct BeryQueue {
    size_t length;
    size_t capacity;
    size_t head;
    uint64_t* data;
    int32_t holdsPointers;
};

extern "C"{
    void bery_queue_init_type();

    BeryQueue* bery_queue_new(int32_t holdPointers);

    void bery_queue_enqueue_i64(BeryQueue* queue, int64_t value);
    int64_t bery_queue_dequeue_i64(BeryQueue* queue);
    int64_t bery_queue_front_i64(BeryQueue* queue);

    void bery_queue_enqueue_f64(BeryQueue* queue, double value);
    double bery_queue_dequeue_f64(BeryQueue* queue);
    double bery_queue_front_f64(BeryQueue* queue);

    void bery_queue_enqueue_ptr(BeryQueue* queue, void* value);
    void* bery_queue_dequeue_ptr(BeryQueue* queue);
    void* bery_queue_front_ptr(BeryQueue* queue);

    int64_t bery_queue_len(BeryQueue* queue);
    int32_t bery_queue_is_empty(BeryQueue* queue);
    void bery_queue_clear(BeryQueue* queue);

}

extern uint32_t g_beryQueueTypeId;