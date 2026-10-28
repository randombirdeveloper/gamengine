#ifndef CONTAINERS_HASH_TABLE_H
#define CONTAINERS_HASH_TABLE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "memory/allocator.h"

typedef struct HashTableBucket {
    uint64_t key_u64;
    uint64_t value_u64;
    uint32_t probe_distance;
} HashTableBucket;

typedef struct HashTable {
    Allocator *allocator;
    HashTableBucket *buckets;
    size_t bucket_capacity;
    size_t active_count;
} HashTable;

ENGINE_NODISCARD EngineResult hash_table_create(
    Allocator *allocator,
    size_t initial_element_capacity,
    HashTable *out_table);

ENGINE_NODISCARD EngineResult hash_table_destroy(HashTable *table);

void hash_table_clear(HashTable *table);

ENGINE_NODISCARD EngineResult hash_table_reserve(
    HashTable *table,
    size_t expected_element_count);

ENGINE_NODISCARD EngineResult hash_table_insert_or_assign(
    HashTable *table,
    uint64_t key_u64,
    uint64_t value_u64,
    bool *out_was_inserted);

ENGINE_NODISCARD EngineResult hash_table_find(
    const HashTable *table,
    uint64_t key_u64,
    uint64_t *out_value_u64);

bool hash_table_contains(const HashTable *table, uint64_t key_u64);

ENGINE_NODISCARD EngineResult hash_table_remove(
    HashTable *table,
    uint64_t key_u64,
    uint64_t *out_removed_value_u64);

size_t hash_table_count(const HashTable *table);

size_t hash_table_bucket_capacity(const HashTable *table);

#endif
