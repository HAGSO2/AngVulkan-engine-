#include "renderer_frontend.h"

#include "renderer_backend.h"

#include "core/logger.h"
#include "math/kmath.h"

#include "resources/resource_types.h"

// TODO: temporary
#include "core/Astring.h"
#include "core/event.h"
// TODO: end temporary

typedef struct renderer_system_state {
    renderer_backend backend;
    mat4 projection;
    mat4 view;
    f32 near_clip;
    f32 far_clip;

    texture default_texture;

    // TODO: temporary
    texture* test_diffuse = nullptr;
    // TODO: end temporary
    Texture_system* texture_system = nullptr;
} renderer_system_state;

// Backend render context.
static renderer_system_state* state_ptr = 0;

// TODO: temp
b8 event_on_debug_event(u16 code, void* sender, void* listener_inst, event_context data) {
    const char* names[3] = {
        "cobblestone",
        "paving",
        "paving2"};
    static i8 choice = 2;
    // Save off the old name.
    const char* old_name = names[choice];
    choice++;
    choice %= 3;

    // Acquire the new texture.
    state_ptr->test_diffuse = state_ptr->texture_system->system_acquire(names[choice], true);
    KDEBUG("Texture difuse pointer: %p",state_ptr->test_diffuse);

    // Release the old texture.
    state_ptr->texture_system->system_release(old_name);

    return true;
}
// TODO: end temp

b8 renderer_initialize(const char* application_name, const char* engine_name, struct platform_state* plat_state, vulkan_options* opt, u32 w, u32 h) {
    state_ptr = new renderer_system_state{0};
    state_ptr->texture_system = new Texture_system(640);
    state_ptr->backend.texture_system = state_ptr->texture_system;

    // TODO: temp
    event_register(EVENT_CODE_DEBUG0, state_ptr, event_on_debug_event);
    // TODO: end temp

    // TODO: make this configurable.
    renderer_backend_create(RENDERER_BACKEND_TYPE_VULKAN, plat_state, &state_ptr->backend);

    state_ptr->backend.frame_number = 0;

    if (!state_ptr->backend.initialize(&state_ptr->backend, application_name, engine_name, plat_state, opt, w, h)) {
        KFATAL("Renderer backend failed to initialize. Shutting down.");
        return FALSE;
    }

    // TODO: make this configurable QUIT THIS!!!
    state_ptr->near_clip = 0.1f;
    state_ptr->far_clip = 1000.0f;
    state_ptr->projection = mat4::perspective(deg_to_rad(45.0f), 1280 / 720.0f, state_ptr->near_clip, state_ptr->far_clip);

    state_ptr->view = mat4::translation((vec3){0, 0, -30.0f});
    state_ptr->view = state_ptr->view.inverse();

    if (!state_ptr->texture_system->system_initialize())
        KWARN("Texture system initialization failed!");

    return TRUE;
}

void renderer_shutdown() {
    if (state_ptr) {
        // TODO: temp
        delete state_ptr->texture_system;
        event_unregister(EVENT_CODE_DEBUG0, state_ptr, event_on_debug_event);
        // TODO: end temp

        state_ptr->backend.shutdown(&state_ptr->backend);
    }
    state_ptr = 0;
}

b8 renderer_begin_frame(f32 delta_time) {
    if (!state_ptr) {
        return false;
    }
    return state_ptr->backend.begin_frame(&state_ptr->backend, delta_time);
}

b8 renderer_end_frame(f32 delta_time) {
    if (!state_ptr) {
        return false;
    }
    b8 result = state_ptr->backend.end_frame(&state_ptr->backend, delta_time);
    state_ptr->backend.frame_number++;
    return result;
}

void renderer_on_resized(u16 width, u16 height) {
    if (state_ptr) {
        state_ptr->projection = mat4::perspective(deg_to_rad(45.0f), width / (f32)height, state_ptr->near_clip, state_ptr->far_clip);
        state_ptr->backend.resized(&state_ptr->backend, width, height);
    } else {
        KWARN("renderer backend does not exist to accept resize: %i %i", width, height);
    }
}

b8 renderer_draw_frame(render_packet* packet) {
    // If the begin frame returned successfully, mid-frame operations may continue.
    if (renderer_begin_frame(packet->delta_time)) {
        state_ptr->backend.update_global_state(state_ptr->projection, state_ptr->view, vec3::zero(), vec4::one(), 0);

        mat4 model = mat4::translation((vec3){0, 0, 0});
        geometry_render_data data = {};
        data.object_id = 0;  // TODO: actual object id
        data.model = model;
        // TODO: temporary.
        // Grab the default if does not exist.
        if (!state_ptr->test_diffuse) {
            state_ptr->test_diffuse = state_ptr->texture_system->system_get_default_texture();
        }
        data.textures[0] = state_ptr->test_diffuse;
        state_ptr->backend.update_object(data);

        // End the frame. If this fails, it is likely unrecoverable.
        b8 result = renderer_end_frame(packet->delta_time);

        if (!result) {
            KERROR("renderer_end_frame failed. Application shutting down...");
            return FALSE;
        }
    }
    else{
        KERROR("renderer_begin_frame failed. Application shutting down");
        return FALSE;
    }

    return TRUE;
}

void renderer_set_view(mat4 view) {
    state_ptr->view = view;
}

void renderer_create_texture(const char* name, i32 width, i32 height, i32 channel_count, const u8* pixels, b8 has_transparency, struct texture* out_texture) {
    state_ptr->backend.create_texture(name, width, height, channel_count, pixels, has_transparency, out_texture);
}

void renderer_destroy_texture(struct texture* texture) {
    state_ptr->backend.destroy_texture(texture);
}