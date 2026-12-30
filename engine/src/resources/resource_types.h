#pragma once

typedef struct texture {
    u32 id;
    u32 width;
    u32 height;
    u8 channel_count;
    b8 has_transparency;
    u32 generation;
    void* internal_data = {};
    texture(){};
    texture(u32 i, u32 gene): id{i}, generation{gene}{};
} texture;