#include "geometry_system.h"

#include "core/logger.h"
#include "core/Astring.h"

#include "systems/material_system.h"
#include "renderer/renderer_frontend.h"

Geometry_system::Geometry_system(u32 size)
    : material_system{nullptr}, registered_geometries{new geometry_reference[size]()}, max_geometry_count{size}, default_geometry{nullptr} {}

Geometry_system::~Geometry_system() {
    for (u32 i = 0; i < max_geometry_count; ++i) {
        if (registered_geometries[i].geometry.id != INVALID_ID) {
            destroy_geometry(&registered_geometries[i].geometry);
        }
    }

    delete[] registered_geometries;
    registered_geometries = nullptr;

    if (default_geometry != nullptr) {
        destroy_geometry(default_geometry);
        delete default_geometry;
        default_geometry = nullptr;
    }
    material_system = nullptr;
}

b8 Geometry_system::initialize(void* ms) {
    material_system = ms;
    for (u32 i = 0; i < max_geometry_count; ++i) {
        registered_geometries[i] = geometry_reference{0, geometry(INVALID_ID, INVALID_ID, INVALID_ID), false};
    }

    if (!create_default_geometry()) {
        KFATAL("Failed to create default geometry. Application cannot continue.");
        return FALSE;
    }

    return TRUE;
}

geometry* Geometry_system::acquire_by_id(u32 id) {
    if (id < 0 || id >= max_geometry_count) {
        KERROR("geometry_acquire_by_id cannot load invalid geometry id. Returning nullptr.");
        return 0;
    }

    if (id != INVALID_ID && registered_geometries[id].geometry.id != INVALID_ID) {
        registered_geometries[id].reference_count++;
        return &registered_geometries[id].geometry;
    }

    KERROR("geometry_acquire_by_id cannot load invalid geometry id. Returning nullptr.");
    return 0;
}

geometry* Geometry_system::acquire_from_config(geometry_config config, b8 auto_release) {
    geometry* g = 0;
    for (u32 i = 0; i < max_geometry_count; ++i) {
        if (registered_geometries[i].geometry.id == INVALID_ID) {
            // Found empty slot.
            registered_geometries[i].auto_release = auto_release;
            registered_geometries[i].reference_count = 1;
            g = &registered_geometries[i].geometry;
            g->id = i;
            break;
        }
    }

    if (!g) {
        KERROR("Unable to obtain free slot for geometry. Adjust configuration to allow more space. Returning nullptr.");
        return 0;
    }

    if (!create_geometry(config, g)) {
        KERROR("Failed to create geometry. Returning nullptr.");
        return 0;
    }

    return g;
}

void Geometry_system::release(geometry* geometry) {
    if (geometry && geometry->id != INVALID_ID) {
        geometry_reference* ref = &registered_geometries[geometry->id];

        if (ref->geometry.id == geometry->id) {
            if (ref->reference_count > 0) {
                ref->reference_count--;
            }

            // Also blanks out the geometry id.
            if (ref->reference_count < 1 && ref->auto_release) {
                destroy_geometry(&ref->geometry);
                ref->reference_count = 0;
                ref->auto_release = false;
            }
        } else {
            KFATAL("Geometry id mismatch. Check registration logic, as this should never occur.");
        }
        return;
    }

    KWARN("geometry_release cannot release invalid geometry id. Nothing was done.");
}

geometry* Geometry_system::get_default() {
    if (default_geometry == nullptr) {
        KWARN("geometry_get_default called before system was initialized. Returning nullptr.");
    }
    return default_geometry;
}

geometry_config Geometry_system::generate_plane_config(f32 width, f32 height, u32 x_segment_count, u32 y_segment_count, f32 tile_x, f32 tile_y, const char* name, const char* material_name) {
    if (width == 0) {
        KWARN("Width must be nonzero. Defaulting to one.");
        width = 1.0f;
    }
    if (height == 0) {
        KWARN("Height must be nonzero. Defaulting to one.");
        height = 1.0f;
    }
    if (x_segment_count < 1) {
        KWARN("x_segment_count must be a positive number. Defaulting to one.");
        x_segment_count = 1;
    }
    if (y_segment_count < 1) {
        KWARN("y_segment_count must be a positive number. Defaulting to one.");
        y_segment_count = 1;
    }

    if (tile_x == 0) {
        KWARN("tile_x must be nonzero. Defaulting to one.");
        tile_x = 1.0f;
    }
    if (tile_y == 0) {
        KWARN("tile_y must be nonzero. Defaulting to one.");
        tile_y = 1.0f;
    }

    geometry_config config = {};
    config.vertex_count = x_segment_count * y_segment_count * 4;  // 4 verts per segment
    config.vertices = new vertex_3d[config.vertex_count];
    config.index_count = x_segment_count * y_segment_count * 6;  // 6 indices per segment
    config.indices = new u32[config.index_count];

    // TODO: This generates extra vertices, but we can always deduplicate them later.
    f32 seg_width = width / x_segment_count;
    f32 seg_height = height / y_segment_count;
    f32 half_width = width * 0.5f;
    f32 half_height = height * 0.5f;
    for (u32 y = 0; y < y_segment_count; ++y) {
        for (u32 x = 0; x < x_segment_count; ++x) {
            // Generate vertices
            f32 min_x = (x * seg_width) - half_width;
            f32 min_y = (y * seg_height) - half_height;
            f32 max_x = min_x + seg_width;
            f32 max_y = min_y + seg_height;
            f32 min_uvx = (x / (f32)x_segment_count) * tile_x;
            f32 min_uvy = (y / (f32)y_segment_count) * tile_y;
            f32 max_uvx = ((x + 1) / (f32)x_segment_count) * tile_x;
            f32 max_uvy = ((y + 1) / (f32)y_segment_count) * tile_y;

            u32 v_offset = ((y * x_segment_count) + x) * 4;
            vertex_3d* mutable_vertices = const_cast<vertex_3d*>(config.vertices);
            vertex_3d* v0 = &mutable_vertices[v_offset + 0];
            vertex_3d* v1 = &mutable_vertices[v_offset + 1];
            vertex_3d* v2 = &mutable_vertices[v_offset + 2];
            vertex_3d* v3 = &mutable_vertices[v_offset + 3];

            v0->position.x = min_x;
            v0->position.y = min_y;
            v0->texcoord.x = min_uvx;
            v0->texcoord.y = min_uvy;

            v1->position.x = max_x;
            v1->position.y = max_y;
            v1->texcoord.x = max_uvx;
            v1->texcoord.y = max_uvy;

            v2->position.x = min_x;
            v2->position.y = max_y;
            v2->texcoord.x = min_uvx;
            v2->texcoord.y = max_uvy;

            v3->position.x = max_x;
            v3->position.y = min_y;
            v3->texcoord.x = max_uvx;
            v3->texcoord.y = min_uvy;

            // Generate indices
            u32 i_offset = ((y * x_segment_count) + x) * 6;
            u32* mutable_indices = const_cast<u32*>(config.indices);
            mutable_indices[i_offset + 0] = v_offset + 0;
            mutable_indices[i_offset + 1] = v_offset + 1;
            mutable_indices[i_offset + 2] = v_offset + 2;
            mutable_indices[i_offset + 3] = v_offset + 0;
            mutable_indices[i_offset + 4] = v_offset + 3;
            mutable_indices[i_offset + 5] = v_offset + 1;
        }
    }

    if (name && string_length(name) > 0) {
        string_ncopy(config.name, name, GEOMETRY_NAME_MAX_LENGTH);
    } else {
        string_ncopy(config.name, DEFAULT_GEOMETRY_NAME, GEOMETRY_NAME_MAX_LENGTH);
    }

    if (material_name && string_length(material_name) > 0) {
        string_ncopy(config.material_name, material_name, MATERIAL_NAME_MAX_LENGTH);
    } else {
        string_ncopy(config.material_name, DEFAULT_MATERIAL_NAME, MATERIAL_NAME_MAX_LENGTH);
    }

    return config;
}

b8 Geometry_system::create_default_geometry() {
    default_geometry = new geometry();
    vertex_3d verts[4] = {vertex_3d{}};

    const f32 f = 10.0f;

    verts[0].position.x = -0.5 * f;  // 0    3
    verts[0].position.y = -0.5 * f;  //
    verts[0].texcoord.x = 0.0f;      //
    verts[0].texcoord.y = 0.0f;      // 2    1

    verts[1].position.y = 0.5 * f;
    verts[1].position.x = 0.5 * f;
    verts[1].texcoord.x = 1.0f;
    verts[1].texcoord.y = 1.0f;

    verts[2].position.x = -0.5 * f;
    verts[2].position.y = 0.5 * f;
    verts[2].texcoord.x = 0.0f;
    verts[2].texcoord.y = 1.0f;

    verts[3].position.x = 0.5 * f;
    verts[3].position.y = -0.5 * f;
    verts[3].texcoord.x = 1.0f;
    verts[3].texcoord.y = 0.0f;

    u32 indices[6] = {0, 1, 2, 0, 3, 1};

    // Send the geometry off to the renderer to be uploaded to the GPU.
    if (!renderer_create_geometry(default_geometry, 4, verts, 6, indices)) {
        KFATAL("Failed to create default geometry. Application cannot continue.");
        return false;
    }

    // Acquire the default material.
    default_geometry->material = ((Material_system*)material_system)->get_default_material();

    return true;
}

b8 Geometry_system::create_geometry(geometry_config config, geometry* g) {
    // Send the geometry off to the renderer to be uploaded to the GPU.
    if (!renderer_create_geometry(g, config.vertex_count, config.vertices, config.index_count, config.indices)) {
        // Invalidate the entry.
        registered_geometries[g->id].reference_count = 0;
        registered_geometries[g->id].auto_release = false;
        g->id = INVALID_ID;
        g->generation = INVALID_ID;
        g->internal_id = INVALID_ID;

        return false;
    }

    // Acquire the material
    if (string_length(config.material_name) > 0) {
        g->material = ((Material_system*)material_system)->acquire(config.material_name);
        if (!g->material) {
            g->material = ((Material_system*)material_system)->get_default_material();
        }
    }

    return TRUE;
}

void Geometry_system::destroy_geometry(geometry* g) {
    renderer_destroy_geometry(g);
    g->internal_id = INVALID_ID;
    g->generation = INVALID_ID;
    g->id = INVALID_ID;

    string_empty(g->name);

    // Release the material.
    if (g->material && string_length(g->material->name) > 0) {
        ((Material_system*)material_system)->release(g->material->name);
        g->material = 0;
    }
}