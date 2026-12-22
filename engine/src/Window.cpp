#include "Window.h"
#include "WindowHelper.h"

#include <cstring>
#include <wayland-client-protocol.h>
#include <wayland-client-protocol.h>
#include <sys/mman.h>
#include <iostream>

constexpr int width = 1920, height = 1080;
constexpr int stride = width * 4;
constexpr int shm_pool_size = height * stride * 2;

struct window_state {
    wl_compositor* compositor;
    wl_shm* shared_memory;
};

static void handle_global(
    void *data,
    wl_registry *wl_registry,
    uint32_t name,
    const char *interface,
    uint32_t version) {
    auto* state = static_cast<window_state*>(data);
    if (strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositor = static_cast<wl_compositor *>(wl_registry_bind(wl_registry, name, &wl_compositor_interface, 4));
    }
    if (strcmp(interface, wl_shm_interface.name) == 0) {
        state->shared_memory = static_cast<wl_shm*>(wl_registry_bind(wl_registry, name, &wl_shm_interface, 1));
    }
}

static void handle_global_remove(
    void *data,
    wl_registry *wl_registry,
    uint32_t name) {

}

Window::Window() {

    wl_display* display = wl_display_connect(nullptr);

    wl_registry* registry = wl_display_get_registry(display);
    constexpr wl_registry_listener registry_listener = {
        .global = handle_global,
        .global_remove = handle_global_remove
    };

    window_state state = { .compositor = nullptr };
    wl_registry_add_listener(registry, &registry_listener, &state);
    const int fd = WindowHelper::allocate_shm_file(shm_pool_size);
    auto* pool_data = static_cast<int8_t *>(mmap(nullptr, shm_pool_size,PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    int index = 0;
    int offset = height * stride * index;
    wl_display_roundtrip(display);
    wl_shm_pool *pool = wl_shm_create_pool(state.shared_memory, fd, shm_pool_size);
    wl_buffer *buffer = wl_shm_pool_create_buffer(pool, offset,
        width, height, stride, WL_SHM_FORMAT_XRGB8888);

    auto *pixels = &pool_data[offset];
    memset(pixels, 0, width * height * 4);






    if (!display) {
        fprintf(stderr, "Failed to connect to the Wayland display!\n");
    }

    fprintf(stdout, "Connection established!\n");


    wl_surface* surface = wl_compositor_create_surface(state.compositor);

    wl_surface_commit(surface);
    wl_surface_

    wl_surface_attach(surface, buffer, 0, 0);
    wl_surface_damage(surface, 0, 0, UINT32_MAX, UINT32_MAX);
    wl_surface_commit(surface);

    while (wl_display_dispatch(display) != -1) {}
    wl_display_disconnect(display);
}