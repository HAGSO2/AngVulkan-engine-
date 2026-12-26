#pragma once

#include <memory>

#include "core/application.h"
#include "core/logger.h"
#include "game_types.h"

// Externally-defined function to create a game.
extern std::unique_ptr<Application> create_game();

/**
 * The main entry point of the application.
 */
int entrance(){

    // Request the game instance from the application.
    std::unique_ptr<Application> game_inst = create_game();
    // if(!game_inst){
    //     KFATAL("Could not create game!");
    //     return -1;
    // }

    // Initialization.
    if(!game_inst->initialize()){
        KINFO("Application failed to create!");
        return 1;
    }

    // Begin the game loop.
    if(!game_inst->run()){
        KINFO("Application did not shutdown gracefully");
        return 2;
    }
    
    

    return 0;
}