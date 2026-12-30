#pragma once

#include "defines.h"

#include <algorithm>
#include <cassert>
#include <memory>
#include <string_view>
#include <type_traits>

#include <iostream>
using namespace std;
/**
 * @brief Tabla hash de tamaño fijo sobre memoria externa (no la posee ni la libera).
 *
 * Sirve para valores (HashTable<material_reference>) y para punteros
 * (HashTable<texture*>). No resuelve colisiones: dos nombres con el mismo
 * índice comparten la misma entrada.
 */
template <typename T>
KAPI class HashTable {
    static_assert(std::is_trivially_copyable_v<T> && std::is_trivially_destructible_v<T>,
                  "HashTable solo admite tipos triviales de copiar y destruir");

   public:
    // memory debe tener sitio para element_count elementos y estar alineada para T.
    HashTable(T* memory, u32 element_count)
        : memory_(memory), element_count_(element_count) {
        assert(memory_ && element_count_ > 0);
        std::uninitialized_fill_n(memory_, element_count_, T{});
    }

    void set(std::string_view name, const T& value) {
        memory_[index_of(name)] = value;
    }

    // Devuelve una copia. Una entrada nunca escrita contiene T{} (o el valor de fill).
    [[nodiscard]] T get(std::string_view name) const {
        return memory_[index_of(name)];
    }
    [[nodiscard]] T* get_memory(std::string_view name) const {
        return &memory_[index_of(name)];
    }

    void fill(const T& value) {
        std::fill_n(memory_, element_count_, value);
    }

    void clear() { fill(T{}); }

    [[nodiscard]] u32 capacity() const { return element_count_; }

   private:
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
