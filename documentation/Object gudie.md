# Why objects?
To make use of C++, to structurize, encapsulate different behaveours. To make easier the comprehension of the vulkan renderer. 

Make all both posible and logical changes to structs and convert them into classes encapsulating all methods.

### Which objects?
* Core
    * Application
    * ¿Input?
    * ¿Event?
    * Clock
* **Renderer**
    * Generic renderer
    * All its parts
    * Vulkan renderer
    * All its parts

### Which objects NOT?
* Platform
* Logger


# Application / Game
@ `engine/src/core/application.h/cpp` : `game/src/game.h/cpp`
The program starts from entry.cpp from the game folder. Then executes entrance() function of the engine that calls create_game(). This function must return a pointer to a application or some inherritanced class. The virtual functions of applications will be defined by the user. The general behaveour of the application will execute all this functions when they should be called eventually.

## Application based functions
```C++
    // Used to initialize all applications systems
    b8 initialize();
    // Used to execute application loop.
    b8 run();

    // Event handlers
    virtual b8 on_event(u16 code, void* sender, void* listener_inst, event_context context);
    virtual b8 on_key_down(u16 key_code);
    virtual b8 on_key_up(u16 key_code);
    virtual b8 on_resized(u16 width, u16 height);
```

## Pure virtual application functions
```C++
    // Called at the start of the program
    virtual b8 Init() = 0;
    // TODO: Control time to execute it on a smooth thread
    // Called before each frame to update logic. False return will end the game
    virtual b8 Update(f32 delta_time) = 0;
    // Called before rendering a frame. False return will end the game
    virtual b8 Draw(f32 delta_time) = 0;
    // Called at the end of the program
    virtual void Shutdown() = 0;
```

# Renderer
El renderer es estático y parte de ésta definición:
```C
typedef struct renderer_system_state {
    renderer_backend backend;
    mat4 projection;
    mat4 view;
    f32 near_clip;
    f32 far_clip;

    texture default_texture;

    texture test_diffuse = {};
} renderer_system_state;

// Backend render context.
static renderer_system_state* state_ptr = 0;
```

How the render is initialized? Need a width and height?
**A render by camera or a render for all?** It will be easy to change player's camera to or even render the scene from other camera at other point. However if the developer will want at least 2 views in the same scene, like a security camera, it will be needed to have a render to view all from player's camera and other to see what the security cam is recording.
Will be exportable from a render class, images from both vulkan and OpenGl image texture?