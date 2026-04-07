#pragma once

#include <algorithm>
#include <vector>
#include <random>
#include <fstream>
#include <stdexcept>

#define DEFAULT_BUCKET_COUNT        (1ULL << 27)
#define DEFAULT_BUCKET_SIZE         4
#define DEFAULT_HASH_FUNC_COUNT     3

#define COUNTING_BLOOM_FILTER_FILE_EXTENSION "dat"

/** @brief Counting Bloom filter to calculate uint64_t frequency
 */
class CountingBloomFilter {
public:
    explicit CountingBloomFilter(size_t bucket_count_ = DEFAULT_BUCKET_COUNT,
                           uint8_t bucket_size_ = DEFAULT_BUCKET_SIZE,
                           uint32_t hash_func_count_ = DEFAULT_HASH_FUNC_COUNT)
    : bucket_count(bucket_count_),
    bucket_size(bucket_size_),
    hash_func_count(hash_func_count_),
    bitset((bucket_count * bucket_size + 63) / 64),
    full_bucket_count(0),
    non_empty_bucket_count(0){
        generateSeeds();
    }

    [[nodiscard]] uint64_t getMaxCount() const { return getBucketMask(); }

    [[nodiscard]] size_t getFullBucketCount()     const { return full_bucket_count; }
    [[nodiscard]] size_t getNonEmptyBucketCount() const { return non_empty_bucket_count; }

    [[nodiscard]] size_t getBucketCount()     const { return bucket_count; }
    [[nodiscard]] uint8_t getBucketSize()     const { return bucket_size; }
    [[nodiscard]] uint32_t getHashFuncCount() const { return hash_func_count; }

    [[nodiscard]] bool isFullBucket(size_t bucket_id) const{
        return getCount(bucket_id) == getMaxCount();
    }

    uint64_t insert(const uint64_t key){
        uint64_t count = incrementCount(getHash(key, seeds[0]));
        for (uint32_t i = 1; i < hash_func_count; ++i)
            count = std::min(count, incrementCount(getHash(key, seeds[i])));
        return count;
    }

    void clear(){
        full_bucket_count = 0;
        non_empty_bucket_count = 0;
        std::fill(bitset.begin(), bitset.end(), 0ULL);
    }

    void shiftBucketValueRight(size_t bucket_id, uint8_t shift){
        if (shift == 0)
            return;

        const uint64_t count = getCount(bucket_id);
        const uint64_t new_count = count >> shift;

        if (count != 0 && new_count == 0)
            --non_empty_bucket_count;
        if (count == getMaxCount())
            --full_bucket_count;

        setCount(bucket_id, new_count);
    }

    void serialize(const std::string & path, const std::string & name_preffix) const
    {
        // Write metadata and bitset to file
        const std::string filename = path + name_preffix + "CountingBloomFilter." + COUNTING_BLOOM_FILTER_FILE_EXTENSION;

        std::ofstream out(filename, std::ios::binary);
        if (!out) {
            throw std::runtime_error("Failed to open file for writing: " + filename);
        }

        // Write metadata
        out.write(reinterpret_cast<const char*>(&bucket_count), sizeof(bucket_count));
        out.write(reinterpret_cast<const char*>(&bucket_size), sizeof(bucket_size));
        out.write(reinterpret_cast<const char*>(&hash_func_count), sizeof(hash_func_count));

        // Write bitset size and data
        const size_t bitset_size = bitset.size();
        out.write(reinterpret_cast<const char*>(&bitset_size), sizeof(bitset_size));
        for (const unsigned long long & i : bitset) {
            out.write(reinterpret_cast<const char*>(&i), sizeof(i));
        }

        out.close();
        if (!out) {
            throw std::runtime_error("Error writing to file: " + filename);
        }
    }

    void unserialize(const std::string & path, const std::string & name_preffix)
    {
        // Restore metadata and bitset from file
        std::string filename = path + name_preffix + "CountingBloomFilter." + COUNTING_BLOOM_FILTER_FILE_EXTENSION;

        std::ifstream in(filename, std::ios::binary);
        if (!in) {
            throw std::runtime_error("Failed to open file for reading: " + filename);
        }

        // Read metadata
        in.read(reinterpret_cast<char*>(&bucket_count), sizeof(bucket_count));
        in.read(reinterpret_cast<char*>(&bucket_size), sizeof(bucket_size));
        in.read(reinterpret_cast<char*>(&hash_func_count), sizeof(hash_func_count));

        // Read bitset size and data
        size_t bitset_size = 0;
        in.read(reinterpret_cast<char*>(&bitset_size), sizeof(bitset_size));
        bitset.resize(bitset_size);
        for (size_t i = 0; i < bitset_size; ++i) {
            in.read(reinterpret_cast<char*>(&bitset[i]), sizeof(bitset[i]));
        }

        in.close();
        if (!in) {
            throw std::runtime_error("Error reading from file: " + filename);
        }

        // Recalculate bucket statistics
        full_bucket_count = 0;
        non_empty_bucket_count = 0;
        for (size_t bucket_id = 0; bucket_id < bucket_count; ++bucket_id) {
            uint64_t count = getCount(bucket_id);
            if (count != 0)
                ++non_empty_bucket_count;
            if (count == getMaxCount())
                ++full_bucket_count;
        }

        // Regenerate seeds based on loaded parameters
        generateSeeds();
    }

private:
    [[nodiscard]] uint64_t getCount(size_t bucket_id) const{
        const size_t bit = bucket_id * bucket_size;
        return (bitset[bit >> 6] >> (bit & 63)) & getBucketMask();
    }

    void setCount(size_t bucket_id, uint64_t count){
        const size_t bit = bucket_id * bucket_size;
        bitset[bit >> 6] &= ~(getBucketMask() << (bit & 63));
        bitset[bit >> 6] |= count << (bit & 63);
    }

    uint64_t incrementCount(size_t bucket_id){
        uint64_t count = getCount(bucket_id);

        if (count == getMaxCount())
            return count + 1;

        ++count;

        if (count == 1)
            ++non_empty_bucket_count;
        if (count == getMaxCount())
            ++full_bucket_count;

        setCount(bucket_id, count);

        return count;
    }

    [[nodiscard]] uint64_t getBucketMask() const{
        return (1ULL << bucket_size) - 1;
    }

    [[nodiscard]] size_t getHash(uint64_t key, uint64_t seed) const{
        uint64_t x = key ^ seed;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        x = x ^ (x >> 31);
        return x & (bucket_count - 1);
    }

    void generateSeeds(){
        std::mt19937_64 rng(bucket_count + bucket_size * hash_func_count);

        seeds.resize(hash_func_count);
        for (uint32_t i = 0; i < hash_func_count; ++i)
            seeds[i] = rng();
    }


    size_t bucket_count;
    uint8_t bucket_size;
    uint32_t hash_func_count;

    /// Bitset for preserving filter
    std::vector<uint64_t> bitset;

    /// Seeds for hash function
    std::vector<uint64_t> seeds;

    size_t full_bucket_count;
    size_t non_empty_bucket_count;
};

#undef DEFAULT_BUCKET_COUNT
#undef DEFAULT_BUCKET_SIZE
#undef DEFAULT_HASH_FUNC_COUNT