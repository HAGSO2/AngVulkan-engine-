
## [Operation name]

@ `[file.h/cpp]`
: `[function_name(parameters)]`

1. [Operation]
2. [Operation]
3. **[Important operation]**
   - `[function_name(...)]`
   - → `[output structure/reference]`
4. [Operation]
5. **[Important operation]**
   - `[function_name(...)]`

### [Important operation]

@ `[file.h/cpp]`
: `[function_name(parameters)]`

1. [Internal operation]
2. [Internal operation]
3. [Internal operation]

→ `[output structure/reference]`

# Entry (Side game)
@ `entry.cpp` : `main(void)`
1. Entrance . `entrance()`

# Entry (Side engine)
@ `entry.h` : `entrance(void)`
1. Create game : Asigns game fuction pointers
2. Test function pointers : Test whether the fuctions pointers have been asigned
3. **Application create** - `application_create(&game_inst)`
4. **Application run** - `applicaton_run()`

# Application create
@ `application.h/cpp` : `b8 application_create(game* game_inst)`
1. Set game instance and clock
2. Initialize logging and input
3. Event initialize
4. Event register:
    * Application quit
    * Key pressed
    * Key released
    * Application resized
5. Plataform starup
6. **Renderer initialize** - `renderer_initialize(...)`
7. Game initialize

## Render initialize
@ `renderer_fronted.h/cpp` : `renderer_initialize(...)`
1. Set renderer // now is set to be vulkan
2. **Initialize backend** - `vulkan_renderer_backend_initialize(...)`
3. Define near/far clip and projection
4. Define view

## Backend initialize (vulkan)
@ `vulkan_backend` : `vulkan_renderer_backend_initialize(...)`
1. Configure memory index function pointer
2. Get framebuffer_size
3. Create vulkan instance
4. Create vulkan surface - `platform_create_vulkan_surface(...)`
5. Create device - `vulkan_device_create(...)` -> `context.device`
6. Create swapchain - `vulkan_swapchain_create(...)` -> `context.swapchain`
7. Create renderpass - `vulkan_renderpass_create(...)` -> `context.main_renderpass`
8. Create command buffers
9. Sync objects
10. Create shaders - `vulkan_object_shader_create(...)` -> `context.object_shader`
    * Create pipeline

@ Temporal

11. Create and upload temporal geometry

@ Temporal

# Application run
@ `application.cpp` : `application_run()`
1. Start clock 
2. While app is running:
    1. Platform pump messages
    2. Game update **(update)** <-- user based logic
    3. Game render **(draw)** <-- user based logic
    4. **Renderer draw frame** - `renderer_draw_frame(...)`
    5. Control time
    6. Update input
7. Unregister events
8. Input shutdown
9. Platform shutdown - `platform_shutdown(...)`

# Renderer draw frame
@ `renderer_frontend.cpp` : `renderer_draw_frame(...)`
1. **Begin frame** - `renderer_begin_frame(...)`
2. **Update global state** - `update_global_state(...)`
3. Calculate perspective
4. **Update object** - `update_object(...)`
5. **End frame** - `renderer_end_frame(...)`

## Begin frame
@ `vulkan_backend.cpp` : `vulkan_renderer_backend_begin_frame(...)`
1. Recreating swapchain?
    * Wait
    * Succesful? -> No, end loop ->|
* Renderbuffer resized?
    * Yes: Recreating swapchains. Succesful?
        * No: end of loop ->|
* Wait fences
* Swapchains aquire next image
* Command buffer resset
* Command buffer begin
* Set viewport
* Set scissor
* Begin render pass (context.main_renderpas)
* Vulkan object shader use
* Bind Index Buffer
### Update globar state