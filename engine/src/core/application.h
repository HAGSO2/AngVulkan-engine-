#pragma once

#include "defines.h"
#include "platform/platform.h"
#include "core/clock.h"
#include "core/event.h"
#include "core/input.h"

#include "config/renderer_options.h"

#include <string>

// struct game;

// Application configuration.
typedef struct application_config {
    // Window starting position x axis, if applicable.
    i16 start_pos_x;

    // Window starting position y axis, if applicable.
    i16 start_pos_y;

    // Window starting width, if applicable.
    i16 start_width;

    // Window starting height, if applicable.
    i16 start_height;

    // The application name used in windowing , if applicable.
    std::string name;

    // The name of the engine
    std::string engine;

    // Renderer options
    vulkan_options* vlk_opt;
    // application_config(i16 start_pos_x, i16 start_pos_y, i16 start_width, i16 start_height, std::string name, std::string engine) : 
    // start_pos_x{start_pos_x}, start_pos_y{start_pos_y}, start_width{start_width}, start_height{start_height}, name{name}, engine{engine}, vlk_opt{0} {};
} application_config;

// KAPI b8 application_create(struct game* game_inst);

// KAPI b8 application_run();

// void application_get_framebuffer_size(u32* width, u32* height);

class KAPI Application {
    typedef struct application_state {
        // game* game_inst; //If the game class
        b8 is_running;
        b8 is_suspended;
        platform_state platform;
        i16 width;
        i16 height;
        f64 last_time;
    } application_state;

    application_state state;
    application_config config;
    // renderer
    // input
    // events
    Clock clock;

   public:
    Application(i16 start_pos_x, i16 start_pos_y, i16 start_width, i16 start_height, std::string name, std::string engine);
    virtual ~Application() = default;

    b8 initialize();

    b8 run();
    void StopApplication() { state.is_running = FALSE; }
    // b8 TestScreenSize(u16 width, u16 height) { return (width != app_state.width || height != app_state.height); }

    // Event handlers
    virtual b8 on_event(u16 code, void* sender, void* listener_inst, event_context context);
    virtual b8 on_key_down(u16 key_code);
    virtual b8 on_key_up(u16 key_code);
    virtual b8 on_resized(u16 width, u16 height);

   protected:
    virtual b8 Init() = 0;
    virtual b8 Update(f32 delta_time) = 0;
    virtual b8 Draw(f32 delta_time) = 0;
    virtual void Shutdown() = 0;

   private:
    void application_get_framebuffer_size(u32* width, u32* height);
};