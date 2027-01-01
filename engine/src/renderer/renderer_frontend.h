#pragma once

#include "renderer_types.inl"
#include "core/application.h"
#include "config/renderer_options.h"

struct static_mesh_data;
struct platform_state;

b8 renderer_initialize(const char* application_name, const char* engine_name, struct platform_state* plat_state, vulkan_options* opt, u32 w, u32 h);
b8 renderer_set_additional_parameters(void* texture_system, void* material_system, void* geometry_system);
void renderer_shutdown();

void renderer_on_resized(u16 width, u16 height);

b8 renderer_draw_frame(render_packet* packet);

KAPI void renderer_set_view(mat4 view);

void renderer_create_texture(const u8* pixels, struct texture* out_texture);

void renderer_destroy_texture(struct texture* texture);

b8 renderer_create_material(struct material* material);
void renderer_destroy_material(struct material* material);

b8 renderer_create_geometry(geometry* geometry, u32 vertex_count, const vertex_3d* vertices, u32 index_count, const u32* indices);
void renderer_destroy_geometry(geometry* geometry);