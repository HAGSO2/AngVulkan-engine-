#pragma once

#include "defines.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <string_view>
#include <type_traits>

#include <iostream>

/**
 * @brief Fixed size Hashtable. Does not own nor free the external memory.
 *
 * Suitable for values (HashTable<material_reference>) and pointers
 * (HashTable<texture*>). Does not resolve collisions: two names with the same
 * index share the same entry.
 */
template <typename T>
KAPI class HashTable {
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>,
                  "HashTable solo admite tipos triviales de copiar y destruir");

   public:
    /**
     * @brief Creates a hashtable and stores it in out_hashtable.
     *
     * @param memory A block of memory to be used. Should be equal in size to element_size * element_count;
     * @param element_count The maximum number of elements. Cannot be resized.
     */
    HashTable(T* memory, u32 element_count)
        : memory_(memory), element_count_(element_count) {
        assert(memory_ && element_count_ > 0);
        std::uninitialized_fill_n(memory_, element_count_, T{});
    }
    /**
     * @brief Stores a copy of the data in value in the provided hashtable.
     * Only use for tables which were *NOT* created with is_pointer_type = true.
     *
     * @param name The name of the entry to set. Required.
     * @param value The value to be set. Required.
     */
    void set(std::string_view name, const T& value) {
        memory_[index_of(name)] = value;
    }
    /**
     * @brief Stores a pointer as provided in value in the hashtable.
     * Only use for tables which were created with is_pointer_type = true.
     *
     * @param name The name of the entry to set. Required.
     * @param value A pointer value to be set. Can pass 0 to 'unset' an entry.
     */
    void set_ptr(std::string_view name, T* value) {
        memory_[index_of(name)] = *value;
    }

    /**
     * @brief Obtains a copy of data present in the hashtable.
     * Only use for tables which were *NOT* created with is_pointer_type = true.
     *
     * @param name The name of the entry to retrieved. Required.
     * @return A copy of the retrieved value.
     */
    [[nodiscard]] T get(std::string_view name) const {
        return memory_[index_of(name)];
    }

    /**
     * @brief Obtains a pointer to data present in the hashtable.
     * Only use for tables which were created with is_pointer_type = true.
     *
     * @param name The name of the entry to retrieved. Required.
     * @return A pointer to the retrieved value, or nullptr if not found.
     */
    [[nodiscard]] T* get_ptr(std::string_view name) const {
        return &memory_[index_of(name)];
    }

    /**
     * @brief Fills all entries in the hashtable with the given value.
     * Useful when non-existent names should return some default value.
     * Should not be used with pointer table types.
     *
     * @param value The value to be filled with. Required.
     */
    void fill(const T& value) {
        std::fill_n(memory_, element_count_, value);
    }

    /**
     * @brief Clears all entries in the hashtable by filling with default constructed values.
     */
    void clear() { fill(T{}); }

    /**
     * @brief Returns the capacity of the hashtable.
     *
     * @return The maximum number of elements in the hashtable.
     */
    [[nodiscard]] u32 capacity() const { return element_count_; }

   private:
    /**
     * @brief Computes the index of the given name in the hashtable.
     *
     * @param name The name to compute the index for.
     * @return The index of the name in the hashtable.
     */
    [[nodiscard]] u32 index_of(std::string_view name) const {
        assert(memory_ && element_count_ > 0);
        constexpr u64 multiplier = 97;
        u64 hash = 0;
        for (unsigned char c : name) {
            hash = hash * multiplier + c;
        }
        return static_cast<u32>(hash % element_count_);
    }

    T* memory_ = nullptr;
    u32 element_count_ = 0;
};
