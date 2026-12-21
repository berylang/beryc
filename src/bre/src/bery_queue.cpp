#include "../include/bery_queue.h"
#include "../include/bery_alloc.h"
#include "../include/bery_type_registry.h"
#include "../include/bery_native.h"
#include <limits>
#include <cstdio>
#include <cstdlib>
#include <cstring>

uint32_t g_beryQueueTypeId=0;

static constexpr size_t QUEUE_INITIAL_CAPACITY=8;

static void queuePanic(const char* message) {
    bery_output_flush();
    fprintf(stderr, "Bery: panic: %s\n", message);
    std::exit(1);
}

static void destroyQueue(void* payload) {
    BeryQueue* queue = static_cast<BeryQueue*>(payload);

    free(queue->data);
    queue->data = nullptr;
}

static void traceQueue(void* payload, BeryMarkFn mark) {
    BeryQueue* queue = static_cast<BeryQueue*>(payload);

    if (!queue->holdsPointers) return;

    for (size_t i = 0; i < queue->length; i++) {
        size_t index = (queue->head + i) % queue->capacity;

        mark(reinterpret_cast<void*>(
            static_cast<uintptr_t>(queue->data[index])
        ));
    }
}

void bery_queue_init_type() {
    g_beryQueueTypeId = bery_type_register(
        "queue",
        sizeof(BeryQueue),
        nullptr,
        0,
        destroyQueue
    );

    bery_type_set_trace(g_beryQueueTypeId, traceQueue);
}

BeryQueue* bery_queue_new(int32_t elementKind) {
    BeryQueue* queue = static_cast<BeryQueue*>(
        bery_alloc(sizeof(BeryQueue), g_beryQueueTypeId)
    );

    queue->length = 0;
    queue->capacity = 0;
    queue->head = 0;
    queue->data = nullptr;
    queue->holdsPointers = (elementKind == 2 || elementKind == 3);

    return queue;
}

static void enqueueSlot(BeryQueue* queue, uint64_t slot) {
    if (queue->length == queue->capacity) {

        // Prevent overflow when doubling the capacity
        if (queue->capacity >
            std::numeric_limits<size_t>::max() /
            sizeof(uint64_t) / 2) {
            queuePanic("queue capacity overflow");
        }

        size_t newCapacity = queue->capacity == 0
            ? QUEUE_INITIAL_CAPACITY
            : queue->capacity * 2;

        uint64_t* newData = static_cast<uint64_t*>(
            malloc(sizeof(uint64_t) * newCapacity)
        );

        if (!newData) {
            queuePanic("out of memory while growing a queue");
        }

        // Copy elements in FIFO order
        for (size_t i = 0; i < queue->length; i++) {
            newData[i] = queue->data[
                (queue->head + i) % queue->capacity
            ];
        }

        free(queue->data);

        queue->data = newData;
        queue->capacity = newCapacity;
        queue->head = 0;
    }

    size_t rear = (queue->head + queue->length)
                  % queue->capacity;

    queue->data[rear] = slot;
    queue->length++;
}

static uint64_t dequeueSlot(BeryQueue* queue) {
    if (queue->length == 0) {
        queuePanic("dequeue from an empty queue");
    }

    uint64_t slot = queue->data[queue->head];

    queue->head = (queue->head + 1) % queue->capacity;

    queue->length--;

    if (queue->length == 0) {
        queue->head = 0;
    }

    return slot;
}

static uint64_t frontSlot(BeryQueue* queue) {
    if (queue->length == 0) {
        queuePanic("front of an empty queue");
    }

    return queue->data[queue->head];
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

void bery_queue_enqueue_i64(BeryQueue* queue, int64_t value) {
    enqueueSlot(queue, static_cast<uint64_t>(value));
}

int64_t bery_queue_dequeue_i64(BeryQueue* queue) {
    return static_cast<int64_t>(dequeueSlot(queue));
}

int64_t bery_queue_front_i64(BeryQueue* queue) {
    return static_cast<int64_t>(frontSlot(queue));
}

void bery_queue_enqueue_f64(BeryQueue* queue, double value) {
    enqueueSlot(queue, doubleToSlot(value));
}

double bery_queue_dequeue_f64(BeryQueue* queue) {
    return slotToDouble(dequeueSlot(queue));
}

double bery_queue_front_f64(BeryQueue* queue) {
    return slotToDouble(frontSlot(queue));
}

void bery_queue_enqueue_ptr(BeryQueue* queue, void* value) {
    enqueueSlot(queue, static_cast<uint64_t>(
        reinterpret_cast<uintptr_t>(value)
    ));
}

void* bery_queue_dequeue_ptr(BeryQueue* queue) {
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(dequeueSlot(queue))
    );
}

void* bery_queue_front_ptr(BeryQueue* queue) {
    return reinterpret_cast<void*>(
        static_cast<uintptr_t>(frontSlot(queue))
    );
}

int64_t bery_queue_len(BeryQueue* queue) {
    return static_cast<int64_t>(queue->length);
}

int32_t bery_queue_is_empty(BeryQueue* queue) {
    return queue->length == 0 ? 1 : 0;
}

void bery_queue_clear(BeryQueue* queue) {
    queue->length = 0;
    queue->head = 0;
}