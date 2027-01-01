#include "texture_system.h"

#include "core/logger.h"
#include "core/Astring.h"

#include "renderer/renderer_frontend.h"

// TODO: resource loader.
#define STB_IMAGE_IMPLEMENTATION
#include "vendor/stb_image.h"

Texture_system::Texture_system(u32 size)
    : max_texture_count{size}, default_texture{nullptr}, registered_references(new texture_reference[size]()), registered_textures(new texture[size]()), table(registered_references, size) {
    // Fill the hashtable with invalid references to use as a default.
    texture_reference invalid_ref;
    invalid_ref.auto_release = false;
    invalid_ref.handle = INVALID_ID;  // Primary reason for needing default values.
    invalid_ref.reference_count = 0;

    table.fill(invalid_ref);
}

b8 Texture_system::initialize() {
    for (u32 i = 0; i < max_texture_count; ++i) {
        registered_textures[i] = texture(INVALID_ID, INVALID_ID);
    }

    if (!create_default_texture()) {
        KFATAL("Failed to create default material. Application cannot continue.");
        return FALSE;
    }

    return TRUE;
}

Texture_system::~Texture_system() {
    for (int i = 0; i < max_texture_count; ++i) {
        texture* t = &registered_textures[i];
        if (t->generation != INVALID_ID) {
            destroy_texture(t);
        }
    }

    delete[] registered_textures;
    delete[] registered_references;
    registered_textures = nullptr;
    registered_references = nullptr;

    if (default_texture != nullptr) {
        destroy_texture(default_texture);
        delete default_texture;
    }
}

texture* Texture_system::acquire(const char* name, b8 auto_release) {
    if (strings_equali(name, DEFAULT_TEXTURE_NAME)) {
        KWARN("texture_acquire called for default texture. Use texture_get_default_texture for texture 'default'.");
        return default_texture;
    }

    texture_reference ref = table.get(name);
    if (ref.reference_count == 0) {
        ref.auto_release = auto_release;
    }
    ref.reference_count++;
    if (ref.handle == INVALID_ID) {
        // This means no texture exists here. Find a free index first.
        for (u32 i = 0; i < max_texture_count; ++i) {
            if (registered_textures[i].id == INVALID_ID) {
                // A free slot has been found. Use its index as the handle.
                ref.handle = i;
                break;
            }
        }

        // Make sure an empty slot was actually found.
        if (ref.handle == INVALID_ID) {
            KFATAL("texture_acquire - Texture system cannot hold anymore textures. Adjust configuration to allow more.");
            return 0;
        }

        // Create new texture.
        if (!load_texture(name, &registered_textures[ref.handle])) {
            KERROR("Failed to load texture '%s'.", name);
            return 0;
        }

        // Also use the handle as the texture id.
        registered_textures[ref.handle].id = ref.handle;
        KTRACE("Texture '%s' does not yet exist. Created, and ref_count is now %i.", name, ref.reference_count);
    } else {
        KTRACE("Texture '%s' already exists, ref_count increased to %i.", name, ref.reference_count);
    }

    // Update the entry.
    table.set(name, ref);
    return &registered_textures[ref.handle];
}

void Texture_system::release(const char* name) {
    // Ignore release requests for the default texture.
    if (strings_equali(name, DEFAULT_TEXTURE_NAME)) {
        return;
    }
    texture_reference ref = table.get(name);
    if (ref.reference_count == 0) {
        KWARN("Tried to release non-existent texture: '%s'", name);
        return;
    }
    ref.reference_count--;

    // Take a copy of the name since it will be wiped out by destroy,
    // (as passed in name is generally a pointer to the actual texture's name).
    char name_copy[TEXTURE_NAME_MAX_LENGTH];
    string_ncopy(name_copy, name, TEXTURE_NAME_MAX_LENGTH);

    if (ref.reference_count == 0 && ref.auto_release) {
        texture* t = &registered_textures[ref.handle];

        // Release texture.
        destroy_texture(t);

        // Reset the reference.
        ref.handle = INVALID_ID;
        ref.auto_release = false;
        KTRACE("Released texture '%s'., Texture unloaded because reference count=0 and auto_release=true.", name_copy);
    } else {
        KTRACE("Released texture '%s', now has a reference count of '%i' (auto_release=%s).", name_copy, ref.reference_count, ref.auto_release ? "true" : "false");
    }

    // Update the entry.
    table.set(name_copy, ref);
}

texture* Texture_system::get_default_texture() {
    if (default_texture == nullptr) {
        KWARN("texture_get_default_texture called before system was initialized. Returning nullptr.");
    }
    return default_texture;
}

b8 Texture_system::create_default_texture() {
    // NOTE: Create default texture, a 256x256 blue/white checkerboard pattern.
    // This is done in code to eliminate asset dependencies.
    KTRACE("Creating default texture...");
    const u32 tex_dimension = 256;
    const u32 channels = 4;
    const u32 pixel_count = tex_dimension * tex_dimension;
    u8 pixels[pixel_count * channels] = {};
    std::fill_n(pixels, sizeof(u8) * pixel_count * channels, 255);

    // Each pixel.
    for (u64 row = 0; row < tex_dimension; ++row) {
        for (u64 col = 0; col < tex_dimension; ++col) {
            u64 index = (row * tex_dimension) + col;
            u64 index_bpp = index * channels;
            if (row % 2) {
                if (col % 2) {
                    pixels[index_bpp + 0] = 0;
                    pixels[index_bpp + 1] = 0;
                }
            } else {
                if (!(col % 2)) {
                    pixels[index_bpp + 0] = 0;
                    pixels[index_bpp + 1] = 0;
                }
            }
        }
    }
    default_texture = new texture();
    string_ncopy(default_texture->name, DEFAULT_TEXTURE_NAME, TEXTURE_NAME_MAX_LENGTH);
    default_texture->width = tex_dimension;
    default_texture->height = tex_dimension;
    default_texture->channel_count = channels;
    default_texture->has_transparency = false;
    default_texture->generation = INVALID_ID;
    renderer_create_texture(pixels, default_texture);

    // Manually set the texture generation to invalid since this is a default texture.
    default_texture->generation = INVALID_ID;

    return TRUE;
}

b8 Texture_system::load_texture(const char* texture_name, texture* t) {
    // TODO: Should be able to be located anywhere.
    const char* format_str = "assets/textures/%s.%s";
    const i32 required_channel_count = 4;
    stbi_set_flip_vertically_on_load(true);
    char full_file_path[512];

    // TODO: try different extensions
    string_format(full_file_path, format_str, texture_name, "png");

    // Use a temporary texture to load into.
    texture temp_texture = texture();
    int w, h, channels;

    u8* data = stbi_load(
        full_file_path,
        (i32*)&w,
        (i32*)&h,
        (i32*)&channels,
        required_channel_count);

    temp_texture.width = w;
    temp_texture.height = h;
    temp_texture.channel_count = required_channel_count;

    if (data) {
        u32 current_generation = t->generation;
        t->generation = INVALID_ID;

        u64 total_size = temp_texture.width * temp_texture.height * required_channel_count;
        // Check for transparency
        b32 has_transparency = false;
        for (u64 i = 0; i < total_size; i += required_channel_count) {
            u8 a = data[i + 3];
            if (a < 255) {
                has_transparency = true;
                break;
            }
        }

        if (stbi_failure_reason()) {
            KWARN("load_texture() failed to load file '%s': %s", full_file_path, stbi_failure_reason());
            // Clear the error so the next load doesn't fail.
            stbi__err(0, 0);
            return FALSE;
        }

        // Take a copy of the name.
        string_ncopy(temp_texture.name, texture_name, TEXTURE_NAME_MAX_LENGTH);
        temp_texture.generation = INVALID_ID;
        temp_texture.has_transparency = has_transparency;

        // Acquire internal texture resources and upload to GPU.
        renderer_create_texture(data, &temp_texture);

        /*// Take a copy of the old texture.
        texture old = *t;

        // Destroy the old texture.
        renderer_destroy_texture(&old);*/
        *t = temp_texture;

        if (current_generation == INVALID_ID) {
            t->generation = 0;
        } else {
            t->generation = current_generation + 1;
        }

        // Clean up data.
        stbi_image_free(data);
        return TRUE;
    } else {
        if (stbi_failure_reason()) {
            KWARN("load_texture() failed to load file '%s': %s", full_file_path, stbi_failure_reason());
            // Clear the error so the next load doesn't fail.
            stbi__err(0, 0);
        }
        return FALSE;
    }
}

void Texture_system::destroy_texture(texture* t) {
    renderer_destroy_texture(t);
    *t = texture(INVALID_ID, INVALID_ID);
}