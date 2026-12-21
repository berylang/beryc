#include "../include/bery_linkedlist.h"
#include "../include/bery_slot.h"
#include "../include/bery_alloc.h"
#include "../include/bery_type_registry.h"
#include "../include/bery_native.h"
#include <cstdio>
#include <cstdlib>

uint32_t g_beryLinkedListTypeId = 0;

static void listPanic(const char* message) {
    bery_output_flush();
    fprintf(stderr, "Bery: panic: %s\n", message);
    std::exit(1);
}

static void freeNodes(BeryLinkedList* list) {
    BeryLinkedListNode* node = list->head;
    while (node) {
        BeryLinkedListNode* next = node->next;
        free(node);
        node = next;
    }
    list->head = nullptr;
    list->tail = nullptr;
    list->length = 0;
}

static void destroyLinkedList(void* payload) {
    freeNodes(static_cast<BeryLinkedList*>(payload));
}


static void traceLinkedList(void* payload, BeryMarkFn mark) {
    BeryLinkedList* list = static_cast<BeryLinkedList*>(payload);
    if (!beryElementHoldsPointer(list->elemKind)) return;
    for (BeryLinkedListNode* node = list->head; node; node = node->next) {
        mark(berySlotToPtr(node->slot));
    }
}

void bery_linkedlist_init_type() {
    g_beryLinkedListTypeId = bery_type_register("linkedlist", sizeof(BeryLinkedList), nullptr, 0, destroyLinkedList);
    bery_type_set_trace(g_beryLinkedListTypeId, traceLinkedList);
}

BeryLinkedList* bery_linkedlist_new(int32_t elemKind) {
    BeryLinkedList* list = static_cast<BeryLinkedList*>(bery_alloc(sizeof(BeryLinkedList), g_beryLinkedListTypeId));
    list->head = nullptr;
    list->tail = nullptr;
    list->length = 0;
    list->elemKind = elemKind;
    return list;
}

static BeryLinkedListNode* newNode(uint64_t slot) {
    BeryLinkedListNode* node = static_cast<BeryLinkedListNode*>(malloc(sizeof(BeryLinkedListNode)));
    if (!node) listPanic("out of memory while growing a list");
    node->slot = slot;
    node->prev = nullptr;
    node->next = nullptr;
    return node;
}

static void addFirstSlot(BeryLinkedList* list, uint64_t slot) {
    BeryLinkedListNode* node = newNode(slot);
    node->next = list->head;
    if (list->head) list->head->prev = node;
    else list->tail = node;
    list->head = node;
    list->length += 1;
}

static void addLastSlot(BeryLinkedList* list, uint64_t slot) {
    BeryLinkedListNode* node = newNode(slot);
    node->prev = list->tail;
    if (list->tail) list->tail->next = node;
    else list->head = node;
    list->tail = node;
    list->length += 1;
}

static BeryLinkedListNode* nodeAt(BeryLinkedList* list, int64_t index) {
    if (index < 0 || static_cast<size_t>(index) >= list->length) listPanic("list index out of range");

    if (static_cast<size_t>(index) < list->length / 2) {
        BeryLinkedListNode* node = list->head;
        for (int64_t i = 0; i < index; i++) node = node->next;
        return node;
    }
    BeryLinkedListNode* node = list->tail;
    for (int64_t i = static_cast<int64_t>(list->length) - 1; i > index; i--) node = node->prev;
    return node;
}

static void insertSlot(BeryLinkedList* list, int64_t index, uint64_t slot) {
    if (index < 0 || static_cast<size_t>(index) > list->length) listPanic("list insert index out of range");
    if (index == 0) {
        addFirstSlot(list, slot);
        return;
    }
    if (static_cast<size_t>(index) == list->length) {
        addLastSlot(list, slot);
        return;
    }

    BeryLinkedListNode* next = nodeAt(list, index);
    BeryLinkedListNode* prev = next->prev;
    BeryLinkedListNode* node = newNode(slot);
    node->prev = prev;
    node->next = next;
    prev->next = node;
    next->prev = node;
    list->length += 1;
}

static void unlinkNode(BeryLinkedList* list, BeryLinkedListNode* node) {
    if (node->prev) node->prev->next = node->next;
    else list->head = node->next;
    if (node->next) node->next->prev = node->prev;
    else list->tail = node->prev;
    free(node);
    list->length -= 1;
}

static uint64_t removeAtSlot(BeryLinkedList* list, int64_t index) {
    BeryLinkedListNode* node = nodeAt(list, index);
    uint64_t slot = node->slot;
    unlinkNode(list, node);
    return slot;
}

static BeryLinkedListNode* findNode(BeryLinkedList* list, uint64_t slot) {
    for (BeryLinkedListNode* node = list->head; node; node = node->next) {
        if (beryElementsEqual(list->elemKind, node->slot, slot)) return node;
    }
    return nullptr;
}

static int64_t indexOfSlot(BeryLinkedList* list, uint64_t slot) {
    int64_t index = 0;
    for (BeryLinkedListNode* node = list->head; node; node = node->next) {
        if (beryElementsEqual(list->elemKind, node->slot, slot)) return index;
        index += 1;
    }
    return -1;
}

static int32_t removeValueSlot(BeryLinkedList* list, uint64_t slot) {
    BeryLinkedListNode* node = findNode(list, slot);
    if (!node) return 0;
    unlinkNode(list, node);
    return 1;
}

static uint64_t firstSlot(BeryLinkedList* list) {
    if (!list->head) listPanic("first of an empty list");
    return list->head->slot;
}

static uint64_t lastSlot(BeryLinkedList* list) {
    if (!list->tail) listPanic("last of an empty list");
    return list->tail->slot;
}

static uint64_t int64ToSlot(int64_t value) {
    return static_cast<uint64_t>(value);
}

static int64_t slotToInt64(uint64_t slot) {
    return static_cast<int64_t>(slot);
}

#define BERY_LINKEDLIST_ELEMENT_DEFINITIONS(SUFFIX, CTYPE, TO_SLOT, FROM_SLOT)                                          \
    void bery_linkedlist_add_first_##SUFFIX(BeryLinkedList* list, CTYPE value) { addFirstSlot(list, TO_SLOT(value)); }  \
    void bery_linkedlist_add_last_##SUFFIX(BeryLinkedList* list, CTYPE value) { addLastSlot(list, TO_SLOT(value)); }    \
    void bery_linkedlist_insert_##SUFFIX(BeryLinkedList* list, int64_t index, CTYPE value) {                            \
        insertSlot(list, index, TO_SLOT(value));                                                                        \
    }                                                                                                                   \
    void bery_linkedlist_set_at_##SUFFIX(BeryLinkedList* list, int64_t index, CTYPE value) {                            \
        nodeAt(list, index)->slot = TO_SLOT(value);                                                                     \
    }                                                                                                                   \
    CTYPE bery_linkedlist_get_##SUFFIX(BeryLinkedList* list, int64_t index) {                                           \
        return FROM_SLOT(nodeAt(list, index)->slot);                                                                    \
    }                                                                                                                   \
    CTYPE bery_linkedlist_remove_at_##SUFFIX(BeryLinkedList* list, int64_t index) {                                     \
        return FROM_SLOT(removeAtSlot(list, index));                                                                    \
    }                                                                                                                   \
    int32_t bery_linkedlist_remove_value_##SUFFIX(BeryLinkedList* list, CTYPE value) {                                  \
        return removeValueSlot(list, TO_SLOT(value));                                                                   \
    }                                                                                                                   \
    int32_t bery_linkedlist_contains_##SUFFIX(BeryLinkedList* list, CTYPE value) {                                      \
        return findNode(list, TO_SLOT(value)) ? 1 : 0;                                                                  \
    }                                                                                                                   \
    int64_t bery_linkedlist_index_of_##SUFFIX(BeryLinkedList* list, CTYPE value) {                                      \
        return indexOfSlot(list, TO_SLOT(value));                                                                       \
    }                                                                                                                   \
    CTYPE bery_linkedlist_first_##SUFFIX(BeryLinkedList* list) { return FROM_SLOT(firstSlot(list)); }                   \
    CTYPE bery_linkedlist_last_##SUFFIX(BeryLinkedList* list) { return FROM_SLOT(lastSlot(list)); }

BERY_LINKEDLIST_ELEMENT_DEFINITIONS(i64, int64_t, int64ToSlot, slotToInt64)
BERY_LINKEDLIST_ELEMENT_DEFINITIONS(f64, double, beryDoubleToSlot, berySlotToDouble)
BERY_LINKEDLIST_ELEMENT_DEFINITIONS(ptr, void*, beryPtrToSlot, berySlotToPtr)

void bery_linkedlist_reverse(BeryLinkedList* list) {
    BeryLinkedListNode* node = list->head;
    while (node) {
        BeryLinkedListNode* next = node->next;
        node->next = node->prev;
        node->prev = next;
        node = next;
    }
    BeryLinkedListNode* oldHead = list->head;
    list->head = list->tail;
    list->tail = oldHead;
}

void bery_linkedlist_clear(BeryLinkedList* list) {
    freeNodes(list);
}

int64_t bery_linkedlist_len(BeryLinkedList* list) {
    return static_cast<int64_t>(list->length);
}

int32_t bery_linkedlist_is_empty(BeryLinkedList* list) {
    return list->length == 0 ? 1 : 0;
}