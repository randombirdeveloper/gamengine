#include "containers/hash_table.h"
#include <string.h>
#include "containers/hash_table_defs.h"
#include "core/core_defs.h"
#include "memory/memory_defs.h"

static uint64_t scramble_key_u64(uint64_t key)
{
    uint64_t mixed = key;
    mixed = (mixed ^ (mixed >> HASH_TABLE_MIX_SHIFT_A)) * HASH_TABLE_MIX_MUL_A;
    mixed = (mixed ^ (mixed >> HASH_TABLE_MIX_SHIFT_B)) * HASH_TABLE_MIX_MUL_B;
    return mixed ^ (mixed >> HASH_TABLE_MIX_SHIFT_C);
}

static EngineResult compute_bucket_capacity_for_elements(size_t element_count, size_t *out_bucket_capacity)
{
    size_t scaled = SIZE_ZERO;
    size_t min_buckets = SIZE_ZERO;
    size_t pow2_cap = HASH_TABLE_MIN_BUCKET_CAPACITY;
    EngineResult status = memory_multiply_size_checked(element_count, HASH_TABLE_LOAD_DENOMINATOR, &scaled);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    min_buckets = (scaled / HASH_TABLE_LOAD_NUMERATOR) + SIZE_ONE;
    while (pow2_cap < min_buckets) {
        status = memory_multiply_size_checked(pow2_cap, HASH_TABLE_GROWTH_FACTOR, &pow2_cap);
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    *out_bucket_capacity = pow2_cap;
    return ENGINE_RESULT_OK;
}

static void insert_into_raw_buckets(
    HashTableBucket *buckets,
    size_t bucket_capacity,
    uint64_t key_u64,
    uint64_t value_u64)
{
    size_t mask = bucket_capacity - SIZE_ONE;
    size_t slot = (size_t)(scramble_key_u64(key_u64) & (uint64_t)mask);
    HashTableBucket incoming = {0};

    incoming.key_u64 = key_u64;
    incoming.value_u64 = value_u64;
    incoming.probe_distance = HASH_TABLE_INITIAL_DISTANCE;

    for (;;) {
        if (buckets[slot].probe_distance == HASH_TABLE_EMPTY_DISTANCE) {
            buckets[slot] = incoming;
            return;
        }
        if (buckets[slot].probe_distance < incoming.probe_distance) {
            HashTableBucket swapped = buckets[slot];
            buckets[slot] = incoming;
            incoming = swapped;
        }
        slot = (slot + SIZE_ONE) & mask;
        incoming.probe_distance += U32_ONE;
    }
}

static EngineResult rehash_to_capacity(HashTable *table, size_t new_bucket_capacity)
{
    HashTableBucket *new_buckets = NULL;
    size_t idx = INDEX_FIRST;
    EngineResult status = allocator_alloc_array_zeroed(
        table->allocator,
        new_bucket_capacity,
        sizeof(HashTableBucket),
        MEMORY_PTR_ALIGNMENT_BYTES,
        (void **)&new_buckets);

    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (table->buckets != NULL) {
        for (idx = INDEX_FIRST; idx < table->bucket_capacity; idx += INDEX_STEP) {
            if (table->buckets[idx].probe_distance != HASH_TABLE_EMPTY_DISTANCE) {
                insert_into_raw_buckets(
                    new_buckets,
                    new_bucket_capacity,
                    table->buckets[idx].key_u64,
                    table->buckets[idx].value_u64);
            }
        }
        EngineResult free_status = allocator_free(
            table->allocator,
            table->buckets,
            table->bucket_capacity * sizeof(HashTableBucket));
        (void)free_status;
    }
    table->buckets = new_buckets;
    table->bucket_capacity = new_bucket_capacity;
    return ENGINE_RESULT_OK;
}

static bool find_existing_slot(const HashTable *table, uint64_t key_u64, size_t *out_slot_index)
{
    size_t mask = SIZE_ZERO;
    size_t slot = SIZE_ZERO;
    uint32_t dist = HASH_TABLE_INITIAL_DISTANCE;

    if (table->buckets == NULL || table->bucket_capacity == SIZE_ZERO) {
        return false;
    }
    mask = table->bucket_capacity - SIZE_ONE;
    slot = (size_t)(scramble_key_u64(key_u64) & (uint64_t)mask);
    for (;;) {
        const HashTableBucket *bucket = &table->buckets[slot];
        if (bucket->probe_distance == HASH_TABLE_EMPTY_DISTANCE || bucket->probe_distance < dist) {
            return false;
        }
        if (bucket->key_u64 == key_u64) {
            *out_slot_index = slot;
            return true;
        }
        slot = (slot + SIZE_ONE) & mask;
        dist += U32_ONE;
    }
}

EngineResult hash_table_create(Allocator *allocator, size_t initial_element_capacity, HashTable *out_table)
{
    if (allocator == NULL || out_table == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_table = (HashTable)CORE_ZERO_INIT;
    out_table->allocator = allocator;
    if (initial_element_capacity > SIZE_ZERO) {
        EngineResult status = hash_table_reserve(out_table, initial_element_capacity);
        if (status != ENGINE_RESULT_OK) {
            *out_table = (HashTable)CORE_ZERO_INIT;
            return status;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult hash_table_destroy(HashTable *table)
{
    if (table == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (table->buckets != NULL && table->allocator != NULL) {
        EngineResult status = allocator_free(
            table->allocator,
            table->buckets,
            table->bucket_capacity * sizeof(HashTableBucket));
        if (status != ENGINE_RESULT_OK) {
            return status;
        }
    }
    *table = (HashTable)CORE_ZERO_INIT;
    return ENGINE_RESULT_OK;
}

void hash_table_clear(HashTable *table)
{
    if (table == NULL) {
        return;
    }
    if (table->buckets != NULL && table->bucket_capacity > SIZE_ZERO) {
        memset(table->buckets, BYTE_ZERO, table->bucket_capacity * sizeof(HashTableBucket));
    }
    table->active_count = SIZE_ZERO;
}

EngineResult hash_table_reserve(HashTable *table, size_t expected_element_count)
{
    size_t target_buckets = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (table == NULL || table->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (expected_element_count == SIZE_ZERO) {
        return ENGINE_RESULT_OK;
    }
    status = compute_bucket_capacity_for_elements(expected_element_count, &target_buckets);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    if (target_buckets <= table->bucket_capacity) {
        return ENGINE_RESULT_OK;
    }
    return rehash_to_capacity(table, target_buckets);
}

EngineResult hash_table_insert_or_assign(
    HashTable *table,
    uint64_t key_u64,
    uint64_t value_u64,
    bool *out_was_inserted)
{
    size_t found_slot = SIZE_ZERO;
    size_t next_count = SIZE_ZERO;
    EngineResult status = ENGINE_RESULT_OK;

    if (table == NULL || table->allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (out_was_inserted != NULL) {
        *out_was_inserted = false;
    }
    if (find_existing_slot(table, key_u64, &found_slot)) {
        table->buckets[found_slot].value_u64 = value_u64;
        return ENGINE_RESULT_OK;
    }
    status = memory_add_size_checked(table->active_count, SIZE_ONE, &next_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    status = hash_table_reserve(table, next_count);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }
    insert_into_raw_buckets(table->buckets, table->bucket_capacity, key_u64, value_u64);
    table->active_count = next_count;
    if (out_was_inserted != NULL) {
        *out_was_inserted = true;
    }
    return ENGINE_RESULT_OK;
}

EngineResult hash_table_find(const HashTable *table, uint64_t key_u64, uint64_t *out_value_u64)
{
    size_t slot = SIZE_ZERO;

    if (table == NULL || out_value_u64 == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_value_u64 = U64_ZERO;
    if (!find_existing_slot(table, key_u64, &slot)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    *out_value_u64 = table->buckets[slot].value_u64;
    return ENGINE_RESULT_OK;
}

bool hash_table_contains(const HashTable *table, uint64_t key_u64)
{
    size_t slot = SIZE_ZERO;
    return (table != NULL) && find_existing_slot(table, key_u64, &slot);
}

EngineResult hash_table_remove(HashTable *table, uint64_t key_u64, uint64_t *out_removed_value_u64)
{
    size_t slot = SIZE_ZERO;
    size_t next_slot = SIZE_ZERO;
    size_t mask = SIZE_ZERO;

    if (table == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (!find_existing_slot(table, key_u64, &slot)) {
        return ENGINE_RESULT_ERR_NOT_FOUND;
    }
    if (out_removed_value_u64 != NULL) {
        *out_removed_value_u64 = table->buckets[slot].value_u64;
    }

    mask = table->bucket_capacity - SIZE_ONE;
    for (;;) {
        next_slot = (slot + SIZE_ONE) & mask;
        if (table->buckets[next_slot].probe_distance <= HASH_TABLE_INITIAL_DISTANCE) {
            table->buckets[slot] = (HashTableBucket)CORE_ZERO_INIT;
            break;
        }
        table->buckets[slot] = table->buckets[next_slot];
        table->buckets[slot].probe_distance -= U32_ONE;
        slot = next_slot;
    }
    table->active_count -= SIZE_ONE;
    return ENGINE_RESULT_OK;
}

size_t hash_table_count(const HashTable *table)
{
    return (table != NULL) ? table->active_count : SIZE_ZERO;
}

size_t hash_table_bucket_capacity(const HashTable *table)
{
    return (table != NULL) ? table->bucket_capacity : SIZE_ZERO;
}
