#pragma once

#include <defines.h>
#include <core/application.h>
#include <math/kmath.h>

// b8 game_initialize(game* game_inst);

// b8 game_update(game* game_inst, f32 delta_time);

// b8 game_render(game* game_inst, f32 delta_time);

// void game_on_resize(game* game_inst, u32 width, u32 height);

class Game : public Application {
    typedef struct game_state {
        f32 delta_time;
        mat4 view;

        vec3 camera_position;
        vec3 camera_euler;
        b8 camera_view_dirty;

    } game_state;
    game_state* state;

   public:
    Game(i16 start_pos_x, i16 start_pos_y, i16 start_width, i16 start_height, std::string name, std::string engine);
    ~Game() override { delete state; };
    b8 Init() override;
    b8 Update(f32 delta_time) override;
    b8 Draw(f32 delta_time) override { return TRUE; };
    void Shutdown() override {};

   private:
    // b8 on_key_down(u16 key_code) override;
    // b8 on_resized(u16 width, u16 height) override;
    void recalculate_view_matrix();
    void camera_yaw(f32 amount);
    void camera_pitch(f32 amount);

    // b8 game_initialize(game* game_inst);

    // b8 game_update(game* game_inst, f32 delta_time);

    // b8 game_render(game* game_inst, f32 delta_time);

    // void game_on_resize(game* game_inst, u32 width, u32 height);
};