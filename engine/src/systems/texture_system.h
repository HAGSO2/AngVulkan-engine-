#pragma once

#include "defines.h"

#include "resources/resource_types.h"
#include "containers/hashtable.hpp"

#define DEFAULT_TEXTURE_NAME "default"
/**
 * @brief A system for managing textures in the application.
 *
 * This class provides functionality to load, acquire, and release textures.
 * It maintains a hashtable for efficient texture lookups and manages reference counts
 * to ensure proper resource management.
 *
 * WARNING: The system cannot be initialized before the renderer
 */
class Texture_system {
    typedef struct texture_reference {
        u64 reference_count;
        u32 handle;
        b8 auto_release;
    } texture_reference;
    u32 max_texture_count;

    texture* default_texture;
    // Array of registered textures.
    texture* registered_textures;

    // Hashtable for texture lookups.
    texture_reference* registered_references;
    HashTable<texture_reference> table;

   public:
    Texture_system(u32 size);
    ~Texture_system();

    /** @brief Initializes the texture system.
     *
     *  @return TRUE if successful, FALSE otherwise.
     *  WARNING: The system cannot be initialized before the renderer
     *  is initialized, as it relies on the renderer for texture creation and management.
     */
    b8 initialize();

    texture* acquire(const char* name, b8 auto_release);
    void release(const char* name);

    texture* get_default_texture();

   private:
    b8 create_default_texture();
    b8 load_texture(const char* texture_name, texture* t);
    void destroy_texture(texture* t);
};