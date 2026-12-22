#include <cstring>
#include <wayland-client-protocol.h>
#include <sys/mman.h>
#include <iostream>
#include <errno.h>
#include <fcntl.h>
#include <time.h>
#include <unistd.h>
#include "xdg-shell-client-protocol.h"

#include "Window.h"

constexpr int width = 1920, height = 1080;
constexpr int stride = width * 4;
constexpr int shm_pool_size = height * stride * 2;

namespace {
    struct client_state {
        /* Globals */
        wl_display* display;
        wl_registry* registry;
        wl_shm* shared_memory;
        wl_compositor* compositor;
        xdg_wm_base* shell_base;

        /* Objects */
        wl_surface* wayland_surface;
        xdg_surface* shell_surface;
        xdg_toplevel* shell_toplevel;
    };
}

static void rand_name(char *buf)
{
    timespec ts{};
    clock_gettime(CLOCK_REALTIME, &ts);
    long r = ts.tv_nsec;
    for (int i = 0; i < 6; ++i) {
        buf[i] = 'A'+(r&15)+(r&16)*2;
        r >>= 5;
    }
}

static int create_shm_file()
{
    int retries = 100;
    do {
        char name[] = "/wl_shm-XXXXXX";
        rand_name(name + sizeof(name) - 7);
        --retries;
        int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
        if (fd >= 0) {
            shm_unlink(name);
            return fd;
        }
    } while (retries > 0 && errno == EEXIST);
    return -1;
}

static int allocate_shm_file(size_t size)
{
    int fd = create_shm_file();
    if (fd < 0)
        return -1;
    int ret;
    do {
        ret = ftruncate(fd, size);
    } while (ret < 0 && errno == EINTR);
    if (ret < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

static wl_display* connect_display() {
    wl_display* display = wl_display_connect(nullptr);

    if (!display) {
        fprintf(stderr, "Failed to connect to the Wayland display!\n");
    }

    fprintf(stdout, "Connection established!\n");
    return display;
}


static void wl_buffer_release(void *data, wl_buffer *wl_buffer)
{
    /* Sent by the compositor when it's no longer using this buffer */
    wl_buffer_destroy(wl_buffer);
}

static constexpr wl_buffer_listener wl_buffer_listener = {
    .release = wl_buffer_release,
};

static wl_buffer* draw_frame(client_state* state)
{
    constexpr int size = stride * height;

    const int fd = allocate_shm_file(size);
    if (fd == -1) {
        return nullptr;
    }

    auto *data = static_cast<uint32_t*>(mmap(nullptr, size,
            PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
    if (data == MAP_FAILED) {
        close(fd);
        return nullptr;
    }

    wl_shm_pool *pool = wl_shm_create_pool(state->shared_memory, fd, size);
    wl_buffer *buffer = wl_shm_pool_create_buffer(pool, 0, width, height, stride, WL_SHM_FORMAT_XRGB8888);
    wl_shm_pool_destroy(pool);
    close(fd);

    /* Draw checker-boxed background */
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if ((x + y / 8 * 8) % 16 < 8)
                data[y * width + x] = 0xFF666666;
            else
                data[y * width + x] = 0xFFEEEEEE;
        }
    }

    munmap(data, size);
    wl_buffer_add_listener(buffer, &wl_buffer_listener, nullptr);
    return buffer;
}

static void xdg_surface_configure(void *data, xdg_surface* xdg_surface, uint32_t serial)
{
    auto* state = static_cast<client_state*>(data);
    xdg_surface_ack_configure(xdg_surface, serial);

    wl_buffer* buffer = draw_frame(state);
    wl_surface_attach(state->wayland_surface, buffer, 0, 0);
    wl_surface_commit(state->wayland_surface);
}

static void xdg_wm_base_ping(void* data, xdg_wm_base* xdg_wm_base, uint32_t serial)
{
    xdg_wm_base_pong(xdg_wm_base, serial);
}

static constexpr xdg_surface_listener shell_surface_listener = {
    .configure = xdg_surface_configure,
};

static constexpr xdg_wm_base_listener xdg_wm_base_listener = {
    .ping = xdg_wm_base_ping,
};

static void registry_global(void *data, wl_registry *wl_registry, uint32_t name, const char *interface, uint32_t version)
{
    auto* state = static_cast<client_state*>(data);
    if (strcmp(interface, wl_shm_interface.name) == 0) {
        state->shared_memory = static_cast<wl_shm*>(wl_registry_bind(
                wl_registry, name, &wl_shm_interface, 1));
    } else if (strcmp(interface, wl_compositor_interface.name) == 0) {
        state->compositor = static_cast<wl_compositor*>(wl_registry_bind(
                wl_registry, name, &wl_compositor_interface, 4));
    } else if (strcmp(interface, xdg_wm_base_interface.name) == 0) {
        state->shell_base = static_cast<xdg_wm_base*>(wl_registry_bind(
                wl_registry, name, &xdg_wm_base_interface, 1));
        xdg_wm_base_add_listener(state->shell_base,
                &xdg_wm_base_listener, state);
    }
}

static void registry_global_remove(void *data, wl_registry *wl_registry, uint32_t name)
{
    /* This space deliberately left blank */
}

static constexpr wl_registry_listener wl_registry_listener = {
    .global = registry_global,
    .global_remove = registry_global_remove,
};

Window::Window() {
    client_state state = {
        .display = nullptr,
        .registry = nullptr,
        .shared_memory = nullptr,
        .compositor = nullptr,
        .shell_base = nullptr,
        .wayland_surface = nullptr,
        .shell_surface = nullptr,
        .shell_toplevel = nullptr
    };

    state.display = connect_display();
    state.registry = wl_display_get_registry(state.display);
    wl_registry_add_listener(state.registry, &wl_registry_listener, &state);
    wl_display_roundtrip(state.display);

    state.wayland_surface = wl_compositor_create_surface(state.compositor);
    state.shell_surface = xdg_wm_base_get_xdg_surface(state.shell_base, state.wayland_surface);
    xdg_surface_add_listener(state.shell_surface, &shell_surface_listener, &state);
    state.shell_toplevel = xdg_surface_get_toplevel(state.shell_surface);
    xdg_toplevel_set_title(state.shell_toplevel, "Example client");
    wl_surface_commit(state.wayland_surface);

    while (wl_display_dispatch(state.display)) {}
    wl_display_disconnect(state.display);
}