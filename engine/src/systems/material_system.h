#pragma once

#include "defines.h"

#include "resources/resource_types.h"
#include "containers/hashtable.hpp"
#include "systems/texture_system.h"

#define DEFAULT_MATERIAL_NAME "default"

class Texture_system;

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
    Texture_system* texture_system;
    u32 max_material_count;
    material* default_material;

    vector<material> registered_materials;

    vector<material_reference> registered_references;
    HashTable<material_reference> table;

   public:
    Material_system(Texture_system* ts, u32 size);
    ~Material_system();

    b8 system_initialize();
    void system_shutdown(void* state);

    material* system_acquire(const char* name);
    material* system_acquire_from_config(material_config config);
    void system_release(const char* name);

   private:
    b8 create_default_material();
    b8 load_material(material_config config, material* m);
    void destroy_material(material* m);
    b8 load_configuration_file(const char* path, material_config* out_config);
};