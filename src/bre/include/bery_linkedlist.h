#pragma once
#include <cstdint>
#include <cstddef>

struct BeryLinkedListNode {
    uint64_t slot;
    BeryLinkedListNode* prev;
    BeryLinkedListNode* next;
};

struct BeryLinkedList {
    BeryLinkedListNode* head;
    BeryLinkedListNode* tail;
    size_t length;
    int32_t elemKind;
};

#define BERY_LINKEDLIST_ELEMENT_DECLARATIONS(SUFFIX, CTYPE) \
    void bery_linkedlist_add_first_##SUFFIX(BeryLinkedList* list, CTYPE value);\
    void bery_linkedlist_add_last_##SUFFIX(BeryLinkedList* list, CTYPE value);\
    void bery_linkedlist_insert_##SUFFIX(BeryLinkedList* list, int64_t index, CTYPE value);\
    void bery_linkedlist_set_at_##SUFFIX(BeryLinkedList* list, int64_t index, CTYPE value);\
    CTYPE bery_linkedlist_get_##SUFFIX(BeryLinkedList* list, int64_t index);\
    CTYPE bery_linkedlist_remove_at_##SUFFIX(BeryLinkedList* list, int64_t index);\
    int32_t bery_linkedlist_remove_value_##SUFFIX(BeryLinkedList* list, CTYPE value);\
    int32_t bery_linkedlist_contains_##SUFFIX(BeryLinkedList* list, CTYPE value);\
    int64_t bery_linkedlist_index_of_##SUFFIX(BeryLinkedList* list, CTYPE value);\
    CTYPE bery_linkedlist_first_##SUFFIX(BeryLinkedList* list);\
    CTYPE bery_linkedlist_last_##SUFFIX(BeryLinkedList* list);

extern "C" {
    void bery_linkedlist_init_type();
    BeryLinkedList* bery_linkedlist_new(int32_t elemKind);

    BERY_LINKEDLIST_ELEMENT_DECLARATIONS(i64, int64_t)
    BERY_LINKEDLIST_ELEMENT_DECLARATIONS(f64, double)
    BERY_LINKEDLIST_ELEMENT_DECLARATIONS(ptr, void*)

    void bery_linkedlist_reverse(BeryLinkedList* list);
    void bery_linkedlist_clear(BeryLinkedList* list);
    int64_t bery_linkedlist_len(BeryLinkedList* list);
    int32_t bery_linkedlist_is_empty(BeryLinkedList* list);
}

extern uint32_t g_beryLinkedListTypeId;