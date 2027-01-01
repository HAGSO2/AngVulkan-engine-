#pragma once

#include "defines.h"

#include "resources/resource_types.h"

typedef struct geometry_config {
    u32 vertex_count;
    const vertex_3d* vertices;
    u32 index_count;
    const u32* indices;
    char name[GEOMETRY_NAME_MAX_LENGTH];
    char material_name[MATERIAL_NAME_MAX_LENGTH];
} geometry_config;

#define DEFAULT_GEOMETRY_NAME "default"

class Geometry_system {
    typedef struct geometry_reference {
        u64 reference_count;
        geometry geometry;
        b8 auto_release;
    } geometry_reference;
    void* material_system;
    // Max number of geometries that can be loaded at once.
    // NOTE: Should be significantly greater than the number of static meshes because
    // the there can and will be more than one of these per mesh.
    // Take other systems into account as well
    u32 max_geometry_count;
    geometry_reference* registered_geometries;

    geometry* default_geometry;

   public:
    Geometry_system(u32 size);
    ~Geometry_system();

    /** @brief Initializes the geometry system.
     *
     *  @return TRUE if successful, FALSE otherwise.
     *  WARNING: The system cannot be initialized before the renderer
     *  is initialized, as it relies on the renderer for geometry creation and management.
     */
    b8 initialize(void* ms);

    /**
     * @brief Acquires an existing geometry by id.
     *
     * @param id The geometry identifier to acquire by.
     * @return A pointer to the acquired geometry or nullptr if failed.
     */
    geometry* acquire_by_id(u32 id);
    /**
     * @brief Registers and acquires a new geometry using the given config.
     *
     * @param config The geometry configuration.
     * @param auto_release Indicates if the acquired geometry should be unloaded when its reference count reaches 0.
     * @return A pointer to the acquired geometry or nullptr if failed.
     */
    geometry* acquire_from_config(geometry_config config, b8 auto_release);
    /**
     * @brief Releases a reference to the provided geometry.
     *
     * @param geometry The geometry to be released.
     */
    void release(geometry* geometry);
    /**
     * @brief Obtains a pointer to the default geometry.
     *
     * @return A pointer to the default geometry.
     */
    geometry* get_default();
    /**
     * @brief Generates configuration for plane geometries given the provided parameters.
     * NOTE: vertex and index arrays are dynamically allocated and should be freed upon object disposal.
     * Thus, this should not be considered production code.
     *
     * @param width The overall width of the plane. Must be non-zero.
     * @param height The overall height of the plane. Must be non-zero.
     * @param x_segment_count The number of segments along the x-axis in the plane. Must be non-zero.
     * @param y_segment_count The number of segments along the y-axis in the plane. Must be non-zero.
     * @param tile_x The number of times the texture should tile across the plane on the x-axis. Must be non-zero.
     * @param tile_y The number of times the texture should tile across the plane on the y-axis. Must be non-zero.
     * @param name The name of the generated geometry.
     * @param material_name The name of the material to be used.
     * @return A geometry configuration which can then be fed into geometry_system_acquire_from_config().
     */
    geometry_config generate_plane_config(f32 width, f32 height, u32 x_segment_count, u32 y_segment_count, f32 tile_x, f32 tile_y, const char* name, const char* material_name);

   private:
    b8 create_default_geometry();
    b8 create_geometry(geometry_config config, geometry* g);
    void destroy_geometry(geometry* g);
};