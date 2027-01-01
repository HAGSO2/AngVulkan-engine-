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

$\color{red}{\text{Temporal definition made by the engine, DANGER!}}$
3. Define near/far clip and projection
4. Define view

$\color{red}{\text{Temporal definition made by the engine, DANGER!}}$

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
10. Create shaders - `vulkan_material_shader_create(...)` -> `context.material_shader`
    * Create pipeline
    
$\color{red}{\text{Temporal definition made by the engine, DANGER!}}$

11. Create and upload temporal geometry

$\color{red}{\text{Temporal definition made by the engine, DANGER!}}$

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
7. Renderer shutdown - `vulkan_renderer_backend_shutdown`
8. Unregister events
9. Input shutdown
10. Platform shutdown - `platform_shutdown(...)`

# Renderer draw frame
@ `renderer_frontend.cpp` : `renderer_draw_frame(...)`
1. **Begin frame** - `renderer_begin_frame(...)`
2. **Update global state** - `update_global_state(...)`
3. Calculate perspective
4. **Update object** - `update_object(...)`
5. **End frame** - `renderer_end_frame(...)`

## Begin frame
@ `vulkan_backend.cpp` : `vulkan_renderer_backend_begin_frame(...)`
1. Check if swapchain recreation is required.
   - Wait for the required operations.
   - If recreation fails, terminate the frame.
2. Check if the renderbuffer has been resized.
   - Recreate swapchain if required.
   - If recreation fails, terminate the frame.
3. Wait for fences.
4. Acquire next swapchain image.
5. Reset command buffer.
6. Begin command buffer.
7. Set viewport.
8. Set scissor.
9. Begin render pass → `context.main_renderpass`
10. Use Vulkan object shader.
11. Bind index buffer.


## Update globar state
@ `vulkan_backend.cpp` : `vulkan_renderer_update_global_state(...)`
1. **Object shader use** - `vulkan_material_shader_use(...)` -> `context.material_shader`
2. Set shader projection and view
3. **Object shader update** - `vulkan_material_shader_update_global_state(...)` -> `context.material_shader`

### Object shader use
@ `vulkan_material_shader.cpp` : `vulkan_material_shader_use(...)`
1. Get image index
2. Bind pipeline - `vulkan_pipeline_bind(&context->graphics_command_buffers[image_index], VK_PIPELINE_BIND_POINT_GRAPHICS, &shader->pipeline);`

### Bind pipeline
@ `vulkan_pipeline.cpp` : `vulkan_pipeline_bind`
1. Bind pipeline

### Object shader use
@ `vulkan_backend.cpp` : `vulkan_material_shader_update_global_state(...)`
1. Get image index, command_buffer and global descriptor
2. Check descriptor not updated
	1. Copy data to the buffer
	2. Set descriptor write structure
	3. Update descriptor sets
3. Bind descriptor set

## Update object
@ `vulkan_backend.cpp` : `vulkan_backend_update_object(...)`
1. Get command buffer
2. Object shader update object
	- Command push Constants
3. Bind vertex buffer
4. Bind index buffer
5. Draw indexed

## End frame
@ `vulkan_backend.cpp` : `vulkan_backend_update_object(...)`
1. Get command buffer
2. Renderpass end
3. Command buffer end
4. Wait fences
5. Resset the fence for the current frame
6. Set submit info structure
7. Submit queue
8. Present swapchain - `vulkan_swapchain_present(...)`