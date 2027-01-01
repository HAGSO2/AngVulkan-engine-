#include "material_system.h"

#include "core/logger.h"
#include "core/Astring.h"

#include "systems/texture_system.h"
#include "renderer/renderer_frontend.h"

// TODO: temp: resource system
#include "platform/filesystem.h"
// end temp

Material_system::Material_system(u32 size)
    : texture_system{nullptr}, max_material_count{size}, default_material{nullptr}, registered_references(new material_reference[size]()), registered_materials{new material[max_material_count]()}, table(registered_references, size) {
    // Fill the hashtable with invalid references to use as a default.
    material_reference invalid_ref;
    invalid_ref.auto_release = false;
    invalid_ref.handle = INVALID_ID;  // Primary reason for needing default values.
    invalid_ref.reference_count = 0;
    table.fill(invalid_ref);
};

Material_system::~Material_system() {
    for (u32 i = 0; i < max_material_count; ++i) {
        if (registered_materials[i].id != INVALID_ID) {
            destroy_material(&registered_materials[i]);
        }
    }

    delete[] registered_materials;
    delete[] registered_references;
    registered_materials = nullptr;
    registered_references = nullptr;

    if (default_material != nullptr) {
        destroy_material(default_material);
        delete default_material;
    }
    texture_system = nullptr;
}

b8 Material_system::initialize(void* ts) {
    texture_system = ts;
    for (u32 i = 0; i < max_material_count; ++i) {
        registered_materials[i] = material(INVALID_ID, INVALID_ID, INVALID_ID);
    }

    if (!create_default_material()) {
        KFATAL("Failed to create default material. Application cannot continue.");
        return FALSE;
    }

    return TRUE;
}

material* Material_system::acquire(const char* name) {
    // Return default material.
    if (strings_equali(name, DEFAULT_MATERIAL_NAME)) {
        return default_material;
    }
    // Load the given material configuration from disk.
    material_config config;

    // Load file from disk
    // TODO: Should be able to be located anywhere.
    const char* format_str = "assets/materials/%s.%s";
    char full_file_path[512];

    // TODO: try different extensions
    string_format(full_file_path, format_str, name, "amt");
    if (!load_configuration_file(full_file_path, &config)) {
        KERROR("Failed to load material file: '%s'. Null pointer will be returned.", full_file_path);
        return 0;
    }

    // Now acquire from loaded config.
    return acquire_from_config(config);
}

material* Material_system::acquire_from_config(material_config config) {
    // Return default material.
    if (strings_equali(config.name, DEFAULT_MATERIAL_NAME)) {
        return default_material;
    }

    material_reference ref = table.get(config.name);

    // This can only be changed the first time a material is loaded.
    if (ref.reference_count == 0) {
        ref.auto_release = config.auto_release;
    }
    ref.reference_count++;
    if (ref.handle == INVALID_ID) {
        // This means no material exists here. Find a free index first.
        for (u32 i = 0; i < max_material_count; ++i) {
            if (registered_materials[i].id == INVALID_ID) {
                // A free slot has been found. Use its index as the handle.
                ref.handle = i;
                break;
            }
        }

        // Make sure an empty slot was actually found.
        if (ref.handle == INVALID_ID) {
            KFATAL("material_acquire - Material system cannot hold anymore materials. Adjust configuration to allow more.");
            return 0;
        }

        // Create new material.
        if (!load_material(config, &registered_materials[ref.handle])) {
            KERROR("Failed to load material '%s'.", config.name);
            return 0;
        }

        if (registered_materials[ref.handle].generation == INVALID_ID) {
            registered_materials[ref.handle].generation = 0;
        } else {
            registered_materials[ref.handle].generation++;
        }

        // Also use the handle as the material id.
        registered_materials[ref.handle].id = ref.handle;
        KTRACE("Material '%s' does not yet exist. Created, and ref_count is now %i.", config.name, ref.reference_count);
    } else {
        KTRACE("Material '%s' already exists, ref_count increased to %i.", config.name, ref.reference_count);
    }

    // Update the entry.
    table.set(config.name, ref);
    return &registered_materials[ref.handle];
}

void Material_system::release(const char* name) {
    // Ignore release requests for the default material.
    if (strings_equali(name, DEFAULT_MATERIAL_NAME)) {
        return;
    }

    material_reference ref = table.get(name);
    if (ref.reference_count == 0) {
        KWARN("Tried to release non-existent material: '%s'", name);
        return;
    }
    ref.reference_count--;

    if (ref.reference_count == 0 && ref.auto_release) {
        material* m = &registered_materials[ref.handle];

        // Destroy/reset material.
        destroy_material(m);

        // Reset the reference.
        ref.handle = INVALID_ID;
        ref.auto_release = false;
        KTRACE("Released material '%s'., Material unloaded because reference count=0 and auto_release=true.", name);
    } else {
        KTRACE("Released material '%s', now has a reference count of '%i' (auto_release=%s).", name, ref.reference_count, ref.auto_release ? "true" : "false");
    }

    // Update the entry.
    table.set(name, ref);
}

material* Material_system::get_default_material() {
    if (default_material == nullptr) {
        KWARN("material_get_default_material called before system was initialized. Returning nullptr.");
    }
    return default_material;
}

b8 Material_system::create_default_material() {
    default_material = new material();
    default_material->id = INVALID_ID;
    default_material->generation = INVALID_ID;
    string_ncopy(default_material->name, DEFAULT_MATERIAL_NAME, MATERIAL_NAME_MAX_LENGTH);
    default_material->diffuse_colour = vec4::one();  // white
    default_material->diffuse_map.use = TEXTURE_USE_MAP_DIFFUSE;
    // TODO: Think of a way of doing this
    default_material->diffuse_map.texture = ((Texture_system*)texture_system)->get_default_texture();

    if (!renderer_create_material(default_material)) {
        KFATAL("Failed to acquire renderer resources for default texture. Application cannot continue.");
        return false;
    }

    return true;
}

b8 Material_system::load_material(material_config config, material* m) {
    // name
    string_ncopy(m->name, config.name, MATERIAL_NAME_MAX_LENGTH);

    // Diffuse colour
    m->diffuse_colour = config.diffuse_colour;

    // Diffuse map
    if (string_length(config.diffuse_map_name) > 0) {
        m->diffuse_map.use = TEXTURE_USE_MAP_DIFFUSE;
        m->diffuse_map.texture = ((Texture_system*)texture_system)->acquire(config.diffuse_map_name, true);
        if (!m->diffuse_map.texture) {
            KWARN("Unable to load texture '%s' for material '%s', using default.", config.diffuse_map_name, m->name);
            m->diffuse_map.texture = ((Texture_system*)texture_system)->get_default_texture();
        }
    } else {
        // NOTE: Only set for clarity, as call to kzero_memory above does this already.
        m->diffuse_map.use = TEXTURE_USE_UNKNOWN;
        m->diffuse_map.texture = 0;
    }

    // TODO: other maps

    // Send it off to the renderer to acquire resources.
    if (!renderer_create_material(m)) {
        KERROR("Failed to acquire renderer resources for material '%s'.", m->name);
        return FALSE;
    }

    return TRUE;
}

void Material_system::destroy_material(material* m) {
    KTRACE("Destroying material '%s'...", m->name);

    // Release texture references.
    if (m->diffuse_map.texture) {
        ((Texture_system*)texture_system)->release(m->diffuse_map.texture->name);
    }

    // Release renderer resources.
    renderer_destroy_material(m);

    // Zero it out, invalidate IDs.
    m->id = INVALID_ID;
    m->generation = INVALID_ID;
    m->internal_id = INVALID_ID;
}

b8 Material_system::load_configuration_file(const char* path, material_config* out_config) {
    file_handle f;
    if (!filesystem_open(path, FILE_MODE_READ, false, &f)) {
        KERROR("load_configuration_file - unable to open material file for reading: '%s'.", path);
        return false;
    }

    // Read each line of the file.
    char line_buf[512] = "";
    char* p = &line_buf[0];
    u64 line_length = 0;
    u32 line_number = 1;
    while (filesystem_read_line(&f, 511, &p, &line_length)) {
        // Trim the string.
        char* trimmed = string_trim(line_buf);

        // Get the trimmed length.
        line_length = string_length(trimmed);

        // Skip blank lines and comments.
        if (line_length < 1 || trimmed[0] == '#') {
            line_number++;
            continue;
        }

        // Split into var/value
        i32 equal_index = string_index_of(trimmed, '=');
        if (equal_index == -1) {
            KWARN("Potential formatting issue found in file '%s': '=' token not found. Skipping line %ui.", path, line_number);
            line_number++;
            continue;
        }

        // Assume a max of 64 characters for the variable name.
        char raw_var_name[64] = {};
        string_mid(raw_var_name, trimmed, 0, equal_index);
        char* trimmed_var_name = string_trim(raw_var_name);

        // Assume a max of 511-65 (446) for the max length of the value to account for the variable name and the '='.
        char raw_value[446] = {};
        string_mid(raw_value, trimmed, equal_index + 1, -1);  // Read the rest of the line
        char* trimmed_value = string_trim(raw_value);

        // Process the variable.
        if (strings_equali(trimmed_var_name, "version")) {
            // TODO: version
        } else if (strings_equali(trimmed_var_name, "name")) {
            string_ncopy(out_config->name, trimmed_value, MATERIAL_NAME_MAX_LENGTH);
        } else if (strings_equali(trimmed_var_name, "diffuse_map_name")) {
            string_ncopy(out_config->diffuse_map_name, trimmed_value, TEXTURE_NAME_MAX_LENGTH);
        } else if (strings_equali(trimmed_var_name, "diffuse_colour")) {
            // Parse the colour
            if (!string_to_vec4(trimmed_value, &out_config->diffuse_colour)) {
                KWARN("Error parsing diffuse_colour in file '%s'. Using default of white instead.", path);
                out_config->diffuse_colour = vec4::one();  // white
            }
        }

        // TODO: more fields.

        // Clear the line buffer.
        std::fill_n(line_buf, sizeof(char) * 512, 0);
        line_number++;
    }

    filesystem_close(&f);

    return true;
}