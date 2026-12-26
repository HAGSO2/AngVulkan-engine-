# Why objects?
To make use of C++, to structurize, encapsulate different behaveours. To make easier the comprehension of the vulkan renderer. 
## Quick resume
Make all both posible and logical changes to structs and convert them into classes encapsulating all methods.
### Which objects?
* Core
    * Application
    * Input
    * Event
    * Clock
    * Logger
### Which objects NOT?
* Platform


# Application / Game
En entry.cpp se ejecuta la función del motor entry(void). Esta función ejecuta la creación del juego, la aplicación y la posterior application run.
* Para la creación del juego, se ejecuta una función del cliente que ajusta los métodos del juego
* Para iniciar la aplicación y correrla, lo hace solo.

Es decir, que ahora application y game son cosas diferentes. ¿Cómo me gustaría?
Game dentro de Aplicación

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