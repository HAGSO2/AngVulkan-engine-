#include "application.h"

#include "logger.h"
#include "input.h"

#include "renderer/renderer_frontend.h"

// typedef struct application_state {
//     game* game_inst;
//     b8 is_running;
//     b8 is_suspended;
//     platform_state platform;
//     i16 width;
//     i16 height;
//     clock clock;
//     f64 last_time;
// } application_state;

// static b8 initialized = FALSE;
// static application_state app_state = application_state{};

// Event handlers
b8 application_on_event(u16 code, void* sender, void* listener_inst, event_context context);
b8 application_on_key(u16 code, void* sender, void* listener_inst, event_context context);
b8 application_on_resized(u16 code, void* sender, void* listener_inst, event_context context);
b8 event_on_debug(u16 code, void* sender, void* listener_inst, event_context context);

// void options_initialize(game* game_inst) {
//     game_inst->app_config.vlk_opt = new vulkan_options();
//     game_inst->app_config.vlk_opt->sampler_anisotropy = TRUE;
//     game_inst->app_config.vlk_opt->discrete_gpu = FALSE;

//     // app_state.width = game_inst->app_config.start_width;
//     // app_state.height = game_inst->app_config.start_height;
// }

Application::Application(i16 start_pos_x, i16 start_pos_y, i16 start_width, i16 start_height, std::string name, std::string engine)
    : state{FALSE, FALSE, 0, start_width, start_height, 0}, config{start_pos_x, start_pos_y, start_width, start_height, name, engine, nullptr}, texture_system{new Texture_system(640)}, material_system{new Material_system(640)}, geometry_system{new Geometry_system(640)}, clock{Clock()} {}

b8 Application::initialize() {
    // config = application_config(start_pos_x, start_pos_y, start_width, start_height, name, engine);
    // config = {start_pos_x, start_pos_y, start_width, start_height, name, engine, nullptr};

    // Initialize subsystems.
    initialize_logging();
    input_initialize();

    state.is_running = TRUE;
    state.is_suspended = FALSE;

    if (!event_initialize()) {
        KERROR("Event system failed initialization. Application cannot continue.");
    }

    event_register(EVENT_CODE_APPLICATION_QUIT, this, application_on_event);
    event_register(EVENT_CODE_KEY_PRESSED, this, application_on_key);
    event_register(EVENT_CODE_KEY_RELEASED, this, application_on_key);
    event_register(EVENT_CODE_RESIZED, this, application_on_resized);
    event_register(EVENT_CODE_DEBUG0, this, event_on_debug);

    if (!platform_startup(
            &state.platform,
            config.name.c_str(),
            config.start_pos_x,
            config.start_pos_y,
            config.start_width,
            config.start_height)) {
    }

    config.vlk_opt = new vulkan_options{0};
    config.vlk_opt->sampler_anisotropy = TRUE;
    config.vlk_opt->discrete_gpu = FALSE;

    // Renderer startup -> Renderer init()
    if (!renderer_initialize(config.name.c_str(), config.engine.c_str(), &state.platform, config.vlk_opt, state.width, state.height)) {
        KFATAL("Failed to initialize renderer. Aborting application.");
    }

    texture_system->initialize();
    material_system->initialize(texture_system);
    geometry_system->initialize(material_system);

    if (!renderer_set_additional_parameters(texture_system, material_system, geometry_system)) {
        KFATAL("Failed to set additional parameters for renderer. Aborting application.");
    }

    on_resized(state.width, state.height);

    //TODO: temp
    //Default geometry for testing purposes
    test_geometry = geometry_system->system_get_default();
    // Load up a plane configuration, and load geometry from it.
    // geometry_config g_config = geometry_system->generate_plane_config(10.0f, 5.0f, 5, 5, 5.0f, 2.0f, "test geometry", "test_material");
    // test_geometry = geometry_system->acquire_from_config(g_config, true);

    // delete[] g_config.vertices;
    // delete[] g_config.indices;
    //TODO: end temp

    return TRUE;
}

b8 Application::run() {
    Init();

    clock.start();
    state.last_time = clock.update();
    f64 running_time = 0;
    u8 frame_count = 0;
    f64 target_frame_seconds = 1.0f / 60;
    while (state.is_running) {
        if (!platform_pump_messages(&state.platform)) {
            state.is_running = FALSE;
        }

        if (!state.is_suspended) {
            // Update clock and get delta time.
            f64 current_time = clock.update();
            f64 delta = (current_time - state.last_time);
            f64 frame_start_time = platform_get_absolute_time();

            // Game update
            if (!Update((f32)delta)) {
                KFATAL("Game update failed, shutting down.");
                state.is_running = FALSE;
                break;
            }
            // Call the game's render routine.
            if (!Draw((f32)delta)) {
                KFATAL("Game render failed, shutting down.");
                state.is_running = FALSE;
                break;
            }

            // TODO: refactor packet creation
            render_packet packet;
            packet.delta_time = delta;

            // TODO: temp
            geometry_render_data geom_data;
            geom_data.model = mat4::identity();
            geom_data.geometry = test_geometry;

            packet.geometry_count = 1;
            packet.geometries = &geom_data;
            // TODO: end temporal
            if (!renderer_draw_frame(&packet))  // -> renderer.Draw()
            {
                state.is_running = FALSE;
                break;
            }

            // Figure out how long the frame took and, if below
            f64 frame_end_time = platform_get_absolute_time();
            f64 frame_elapsed_time = frame_end_time - frame_start_time;
            running_time += frame_elapsed_time;
            f64 remaining_seconds = target_frame_seconds - frame_elapsed_time;

            if (remaining_seconds > 0) {
                u64 remaining_ms = (remaining_seconds * 1000);

                // If there is time left, give it back to the OS.
                b8 limit_frames = FALSE;
                if (remaining_ms > 0 && limit_frames) {
                    platform_sleep(remaining_ms - 1);
                }

                frame_count++;
            }

            // NOTE: Input update/state copying should always be handled
            // after any input should be recorded; I.E. before this line.
            // As a safety, input is the last thing to be updated before
            // this frame ends.
            input_update(delta);

            // Update last time
            state.last_time = current_time;
        }
    }

    Shutdown();

    state.is_running = FALSE;

    delete geometry_system;
    delete material_system;
    delete texture_system;

    renderer_shutdown();

    // Shutdown event system.
    event_unregister(EVENT_CODE_APPLICATION_QUIT, this, application_on_event);
    event_unregister(EVENT_CODE_KEY_PRESSED, this, application_on_key);
    event_unregister(EVENT_CODE_KEY_RELEASED, this, application_on_key);
    event_unregister(EVENT_CODE_RESIZED, this, application_on_resized);
    event_unregister(EVENT_CODE_DEBUG0, this, event_on_debug);

    event_shutdown();
    input_shutdown();

    platform_shutdown(&state.platform);

    return TRUE;
}

void Application::get_framebuffer_size(u32* width, u32* height) {
    *width = state.width;
    *height = state.height;
}

b8 application_on_event(u16 code, void* sender, void* listener_inst, event_context context) {
    return ((Application*)listener_inst)->on_event(code, sender, listener_inst, context);
}

b8 Application::on_event(u16 code, void* sender, void* listener_inst, event_context context) {
    switch (code) {
        case EVENT_CODE_APPLICATION_QUIT: {
            KINFO("EVENT_CODE_APPLICATION_QUIT recieved, shutting down.\n");
            StopApplication();
            return TRUE;
        }
    }
    return FALSE;
}

b8 application_on_key(u16 code, void* sender, void* listener_inst, event_context context) {
    u16 key_code = context.data.u16[0];
    if (code == EVENT_CODE_KEY_PRESSED) {
        return ((Application*)listener_inst)->on_key_down(key_code);
    } else if (code == EVENT_CODE_KEY_RELEASED) {
        return ((Application*)listener_inst)->on_key_up(key_code);
    }
    return FALSE;
}

b8 Application::on_key_down(u16 key_code) {
    if (key_code == KEY_ESCAPE) {
        // NOTE: Technically firing an event to itself, but there may be other listeners.
        event_context data = {};
        event_fire(EVENT_CODE_APPLICATION_QUIT, 0, data);

        // Block anything else from processing this.
        return TRUE;
    } else if (key_code == KEY_A) {
        // Example on checking for a key
        KDEBUG("Explicit - A key pressed!");
    } else {
        KDEBUG("'%c' key pressed in window.", key_code);
    }
    return TRUE;
}

b8 Application::on_key_up(u16 key_code) {
    if (key_code == KEY_B) {
        // Example on checking for a key
        KDEBUG("Explicit - B key released!");
    } else {
        KDEBUG("'%c' key released in window.", key_code);
    }
    return TRUE;
}

b8 application_on_resized(u16 code, void* sender, void* listener_inst, event_context context) {
    if (code == EVENT_CODE_RESIZED) {
        u16 width = context.data.u16[0];
        u16 height = context.data.u16[1];
        return ((Application*)listener_inst)->on_resized(width, height);
    }

    // Event purposely not handled to allow other listeners to get this.
    return FALSE;
}

b8 Application::on_resized(u16 width, u16 height) {
    // Check if different. If so, trigger a resize event.
    if (width != state.width || height != state.height) {
        state.width = width;
        state.height = height;

        KDEBUG("Window resize: %i, %i", width, height);

        // Handle minimization
        if (width == 0 || height == 0) {
            KINFO("Window minimized, suspending application.");
            state.is_suspended = TRUE;
            return TRUE;
        } else {
            if (state.is_suspended) {
                KINFO("Window restored, resuming application.");
                state.is_suspended = FALSE;
            }
            // Called by inherritance
            // app_state.game_inst->on_resize(app_state.game_inst, width, height);
            renderer_on_resized(width, height);
        }
    }
    return FALSE;
}

b8 event_on_debug(u16 code, void* sender, void* listener_inst, event_context context) {
    return ((Application*)listener_inst)->on_debug();
}

b8 Application::on_debug() {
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
    if (test_geometry) {
        test_geometry->material->diffuse_map.texture = texture_system->acquire(names[choice], true);
        if (!test_geometry->material->diffuse_map.texture) {
            KWARN("event_on_debug_event no texture! using default");
            test_geometry->material->diffuse_map.texture = texture_system->get_default_texture();
        }

        // Release the old texture.
        texture_system->release(old_name);
    }

    return true;
}