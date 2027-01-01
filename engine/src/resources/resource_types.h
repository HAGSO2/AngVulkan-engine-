#pragma once

#include "math/kmath.h"

#define TEXTURE_NAME_MAX_LENGTH 512

typedef struct texture {
    u32 id;
    u32 width;
    u32 height;
    u8 channel_count;
    b8 has_transparency;
    u32 generation;
    char name[TEXTURE_NAME_MAX_LENGTH] = {};
    void* internal_data = {};
    texture() : id{0}, width{0}, height{0}, channel_count{0}, has_transparency{0}, generation{0}, internal_data{nullptr} {};
    texture(u32 i, u32 gene) : id{i}, generation{gene} {};
} texture;

typedef enum texture_use {
    TEXTURE_USE_UNKNOWN = 0x00,
    TEXTURE_USE_MAP_DIFFUSE = 0x01
} texture_use;

typedef struct texture_map {
    texture* texture;
    texture_use use;
} texture_map;

#define MATERIAL_NAME_MAX_LENGTH 256
typedef struct material {
    u32 id;
    u32 generation;
    u32 internal_id;
    char name[MATERIAL_NAME_MAX_LENGTH] = {};
    vec4 diffuse_colour;
    texture_map diffuse_map;
    material() {};
    material(u32 i, u32 gene, u32 inter) : id{i}, generation{gene}, internal_id{inter} {};
} material;