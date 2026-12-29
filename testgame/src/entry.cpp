#include <entry.h>
#include "game.h"

int main(void) {
    entrance();
}

// Define the function to create a game.
std::unique_ptr<Application> create_game() {
    //TODO: Game options and engine options
    return std::make_unique<Game>(100, 100, 1280, 720, "First Vulkan Test", "Angel C++ Vulkan Engine");
}