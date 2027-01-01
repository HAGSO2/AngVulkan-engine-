#pragma once

#include "defines.h"

#include "resources/resource_types.h"
#include "containers/hashtable.hpp"

#define DEFAULT_MATERIAL_NAME "default"

typedef struct material_config {
    char name[MATERIAL_NAME_MAX_LENGTH] = {};
    b8 auto_release;
    vec4 diffuse_colour;
    char diffuse_map_name[TEXTURE_NAME_MAX_LENGTH] = {};
} material_config;

class Material_system {
    typedef struct material_reference {
        u64 reference_count;
        u32 handle;
        b8 auto_release;
    } material_reference;
    void* texture_system;
    u32 max_material_count;
    material* default_material;

    material* registered_materials;

    material_reference* registered_references;
    HashTable<material_reference> table;

   public:
    Material_system(u32 size);
    ~Material_system();

    /** @brief Initializes the material system.
     *
     *  @return TRUE if successful, FALSE otherwise.
     *  WARNING: The system cannot be initialized before the renderer
     *  is initialized, as it relies on the renderer for material creation and management.
     */
    b8 initialize(void* ms);

    material* acquire(const char* name);
    material* acquire_from_config(material_config config);
    void release(const char* name);

    material* get_default_material();

   private:
    b8 create_default_material();
    b8 load_material(material_config config, material* m);
    void destroy_material(material* m);
    b8 load_configuration_file(const char* path, material_config* out_config);
};