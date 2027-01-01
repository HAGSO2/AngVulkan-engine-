#pragma once

#include "renderer/renderer_types.inl"
#include "resources/resource_types.h"
#include "containers/hashtable.hpp"

#define DEFAULT_TEXTURE_NAME "default"

class Texture_system {
    typedef struct texture_reference {
        u64 reference_count;
        u32 handle;
        b8 auto_release;
    } texture_reference;
    u32 max_texture_count;

    texture* default_texture;
    // Array of registered textures.
    vector<texture> registered_textures;

    // Hashtable for texture lookups.
    vector<texture_reference> registered_references;
    HashTable<texture_reference> table;

   public:
    Texture_system(u32 size);
    ~Texture_system();

    b8 system_initialize();

    texture* system_acquire(const char* name, b8 auto_release);
    void system_release(const char* name);

    texture* system_get_default_texture();

   private:
    b8 create_default_texture();
    b8 load_texture(const char* texture_name, texture* t);
    void destroy_texture(texture* t);
};