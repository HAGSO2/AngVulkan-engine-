#pragma once

#include "defines.h"
#include "platform/platform.h"
#include "core/clock.h"
#include "core/event.h"
#include "systems/texture_system.h"
#include "systems/material_system.h"
#include "systems/geometry_system.h"

#include "config/renderer_options.h"

#include <string>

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
    
    geometry* test_geometry;
    Geometry_system* geometry_system = nullptr;
    Material_system* material_system = nullptr;
    Texture_system* texture_system = nullptr;

   public:
    Application(i16 start_pos_x, i16 start_pos_y, i16 start_width, i16 start_height, std::string name, std::string engine);
    virtual ~Application() = default;

    // Used to initialize all applications systems
    b8 initialize();
    // Used to execute application loop.
    b8 run();

    // Event handlers
    virtual b8 on_event(u16 code, void* sender, void* listener_inst, event_context context);
    virtual b8 on_key_down(u16 key_code);
    virtual b8 on_key_up(u16 key_code);
    virtual b8 on_resized(u16 width, u16 height);
    virtual b8 on_debug();

   protected:
    // Called at the start of the program
    virtual b8 Init() = 0;
    // TODO: Control time to execute it on a smooth thread
    // Called before each frame to update logic. False return will end the game
    virtual b8 Update(f32 delta_time) = 0;
    // Called before rendering a frame. False return will end the game
    virtual b8 Draw(f32 delta_time) = 0;
    // Called at the end of the program
    virtual void Shutdown() = 0;

    void StopApplication() { state.is_running = FALSE; }

   private:
    void get_framebuffer_size(u32* width, u32* height);
};