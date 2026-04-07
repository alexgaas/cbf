#include "cbf.h"

extern "C" {
    typedef CountingBloomFilter CBF;

    CBF* cbf_create(size_t bucket_count, uint8_t bucket_size, uint32_t hash_func_count) {
        return new CBF(bucket_count, bucket_size, hash_func_count);
    }

    void cbf_destroy(CBF* filter) {
        delete filter;
    }

    uint64_t cbf_insert(CBF* filter, uint64_t key) {
        return filter->insert(key);
    }

    void cbf_clear(CBF* filter) {
        filter->clear();
    }

    void cbf_shift_bucket_value_right(CBF* filter, size_t bucket_id, uint8_t shift) {
        filter->shiftBucketValueRight(bucket_id, shift);
    }

    uint64_t cbf_get_max_count(CBF* filter) {
        return filter->getMaxCount();
    }

    size_t cbf_get_full_bucket_count(CBF* filter) {
        return filter->getFullBucketCount();
    }

    size_t cbf_get_non_empty_bucket_count(CBF* filter) {
        return filter->getNonEmptyBucketCount();
    }

    size_t cbf_get_bucket_count(CBF* filter) {
        return filter->getBucketCount();
    }

    uint8_t cbf_get_bucket_size(CBF* filter) {
        return filter->getBucketSize();
    }

    uint32_t cbf_get_hash_func_count(CBF* filter) {
        return filter->getHashFuncCount();
    }

    bool cbf_is_full_bucket(CBF* filter, size_t bucket_id) {
        return filter->isFullBucket(bucket_id);
    }

    void cbf_serialize(CBF* filter, const char* path, const char* name_prefix) {
        try {
            filter->serialize(path, name_prefix);
        } catch (...) {
            // Handle exception silently for C interface
        }
    }

    void cbf_unserialize(CBF* filter, const char* path, const char* name_prefix) {
        try {
            filter->unserialize(path, name_prefix);
        } catch (...) {
            // Handle exception silently for C interface
        }
    }
}
