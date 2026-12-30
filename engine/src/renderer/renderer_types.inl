#pragma once

#include "defines.h"

#include "core/application.h"
#include "config/renderer_options.h"
#include "math/kmath.h"
#include "resources/resource_types.h"
#include "systems/texture_system.h"

typedef enum renderer_backend_type {
    RENDERER_BACKEND_TYPE_VULKAN,
    RENDERER_BACKEND_TYPE_OPENGL,
    RENDERER_BACKEND_TYPE_DIRECTX
} renderer_backend_type;

typedef struct global_uniform_object {
    mat4 projection;   // 64 bytes
    mat4 view;         // 64 bytes
    mat4 m_reserved0;  // 64 bytes, reserved for future use
    mat4 m_reserved1;  // 64 bytes, reserved for future use
} global_uniform_object;

typedef struct object_uniform_object {
    vec4 diffuse_color;  // 16 bytes
    vec4 v_reserved0;    // 16 bytes, reserved for future use
    vec4 v_reserved1;    // 16 bytes, reserved for future use
    vec4 v_reserved2;    // 16 bytes, reserved for future use
} object_uniform_object;

typedef struct geometry_render_data {
    u32 object_id;
    mat4 model;
    texture* textures[16] = {};
} geometry_render_data;

class Texture_system;

typedef struct renderer_backend {
    struct platform_state* plat_state;
    u64 frame_number;

    Texture_system* texture_system = nullptr;

    b8 (*initialize)(struct renderer_backend* backend, const char* application_name, const char* engine_name, struct platform_state* plat_state, vulkan_options* opt, u32 w, u32 h);

    void (*shutdown)(struct renderer_backend* backend);

    void (*resized)(struct renderer_backend* backend, u16 width, u16 height);

    b8 (*begin_frame)(struct renderer_backend* backend, f32 delta_time);

    void (*update_global_state)(mat4 projection, mat4 view, vec3 view_position, vec4 ambient_colour, i32 mode);

    b8 (*end_frame)(struct renderer_backend* backend, f32 delta_time);

    void (*update_object)(geometry_render_data data);

    void (*create_texture)(
        const char* name,
        i32 width,
        i32 height,
        i32 channel_count,
        const u8* pixels,
        b8 has_transparency,
        struct texture* out_texture);
    void (*destroy_texture)(struct texture* texture);
} renderer_backend;

typedef struct render_packet {
    f32 delta_time;
} render_packet;