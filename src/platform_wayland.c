#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <fcntl.h> // O_RDWR, O_CREAT, O_EXCL
#include <sys/mman.h> // shm_open, mmap
#include <unistd.h> // ftruncate
#include <xdg-shell-client-protocol.h>

#include <platform.h>
#include <private-graphics.h>

#define BYTES_PER_PIXEL 4

typedef struct {
	PlatformConfig config;

	size_t pixels_shm_buffer_size;
	uint32_t *pixels_shm_buffer;

	struct wl_display *w_display;
	struct wl_registry *w_registry; // can be local
	struct wl_compositor *w_compositor; // has to be global
	struct wl_shm *w_shm; // has to be global
	struct xdg_wm_base *w_xdg_wm_base; // has to be global

	struct wl_surface *w_surface; // has to be global
	struct xdg_surface *w_xdg_surface; // can be local
	struct xdg_toplevel *w_xdg_toplevel; // can be local
	struct wl_buffer *w_buffer; // has to be global

	uint32_t last_frame_timestamp_in_ms;
} WaylandClientState;

/* ---------- begin wayland events handlers prototypes ---------- */
static void handle_registry_global(
	void *data,
	struct wl_registry *registry,
	uint32_t name,
	const char *interface,
	uint32_t version);

static void handle_registry_global_remove(
	void *data,
	struct wl_registry *registry,
	uint32_t name);

static void handle_xdg_wm_base_ping(
	void *data, struct xdg_wm_base *w_xdg_wm_base, uint32_t serial);

static void handle_xdg_surface_configure(
	void *data, struct xdg_surface *w_xdg_surface, uint32_t serial);

static void handle_surface_frame_callback_done(
	void *data, struct wl_callback *surface_frame_callback,
	uint32_t timestamp_in_ms);

static struct wl_buffer *shared_memory_init();

/* ---------- end wayland events handlers prototypes ---------- */

/* ---------- begin global listeners ---------- */
const struct wl_registry_listener registry_listener = {
	.global = handle_registry_global,
	.global_remove = handle_registry_global_remove
};

const struct xdg_wm_base_listener x_wm_base_listener = {
	.ping = handle_xdg_wm_base_ping
};

const struct xdg_surface_listener x_surface_listener = {
	.configure = handle_xdg_surface_configure
};

const struct wl_callback_listener surface_frame_callback_listener = {
	.done = handle_surface_frame_callback_done
};
/* ---------- end global listeners ---------- */

static WaylandClientState wayland_client_state;

/* ---------- begin platform implementations ---------- */
bool platform_init(const PlatformConfig *platform_config)
{
	wayland_client_state.config = *platform_config;

	wayland_client_state.w_display = wl_display_connect(NULL);

	if (wayland_client_state.w_display == NULL)
	{
		fprintf(stderr, "failed to connect to the wayland display server\n");
		return false;
	}

	wayland_client_state.w_registry = wl_display_get_registry(wayland_client_state.w_display);

	wl_registry_add_listener(wayland_client_state.w_registry, &registry_listener, NULL);

	/*
	 * query the display server to check if it has executed the requests we sent
	 * instruct the server to process the requests we have sent and block until then
	 * invoke the dispatch function
	 */
	wl_display_roundtrip(wayland_client_state.w_display);

	xdg_wm_base_add_listener(wayland_client_state.w_xdg_wm_base, &x_wm_base_listener, NULL);

	wayland_client_state.w_surface = wl_compositor_create_surface(wayland_client_state.w_compositor);

	wayland_client_state.w_xdg_surface = xdg_wm_base_get_xdg_surface(
		wayland_client_state.w_xdg_wm_base, wayland_client_state.w_surface);

	xdg_surface_add_listener(wayland_client_state.w_xdg_surface, &x_surface_listener, NULL);

	wayland_client_state.w_xdg_toplevel = xdg_surface_get_toplevel(wayland_client_state.w_xdg_surface);

	xdg_toplevel_set_title(wayland_client_state.w_xdg_toplevel, "my-wayland-client"); //TODO change

	struct wl_callback *surface_frame_callback = wl_surface_frame(
		wayland_client_state.w_surface);

	wl_callback_add_listener(
		surface_frame_callback,
		&surface_frame_callback_listener,
		NULL);

	return true;
}

void platform_run()
{
	// - signal the compositor that we are ready to be configured
	wl_surface_commit(wayland_client_state.w_surface);
	// - await until the configure event is received
	wl_display_roundtrip(wayland_client_state.w_display);
	// - allocate the shared memory pixels buffer
	wayland_client_state.w_buffer = shared_memory_init();
	set_frame_buffer(
		wayland_client_state.pixels_shm_buffer,
		wayland_client_state.config.display_width,
		wayland_client_state.config.display_height);
	wayland_client_state.config.draw_frame();
	// - buffer can only be attached after receiving the configure event
	wl_surface_attach(
			wayland_client_state.w_surface,
			wayland_client_state.w_buffer, 0, 0);
	wl_surface_commit(wayland_client_state.w_surface);
	// - the window will not appear unless we continously dispatch
	while (wl_display_dispatch(wayland_client_state.w_display)) {}
}

void platform_shutdown()
{
	wl_display_disconnect(wayland_client_state.w_display);
}

/* ---------- end platform implementations ---------- */

static void handle_registry_global(
	void *data,
	struct wl_registry *registry,
	uint32_t name,
	const char *interface,
	uint32_t version)
{
	if (strcmp(interface, wl_compositor_interface.name) == 0)
	{
		wayland_client_state.w_compositor = wl_registry_bind(
			registry, name, &wl_compositor_interface, version);
	} else if (strcmp(interface, wl_shm_interface.name) == 0)
	{
		wayland_client_state.w_shm = wl_registry_bind(
			registry, name, &wl_shm_interface, version);
	} else if (strcmp(interface, xdg_wm_base_interface.name) == 0)
	{
		wayland_client_state.w_xdg_wm_base = wl_registry_bind(
			registry, name, &xdg_wm_base_interface, version);
	}
}

static void handle_registry_global_remove(
	void *data,
	struct wl_registry *registry,
	uint32_t name)
{
}

static void handle_xdg_wm_base_ping(
	void *data, struct xdg_wm_base *w_xdg_wm_base, uint32_t serial)
{
	xdg_wm_base_pong(w_xdg_wm_base, serial);
}

static void handle_xdg_surface_configure(
	void *data, struct xdg_surface *w_xdg_surface, uint32_t serial)
{
	xdg_surface_ack_configure(w_xdg_surface, serial);
}

static void handle_surface_frame_callback_done(
	void *data, struct wl_callback *surface_frame_callback,
	uint32_t timestamp_in_ms)
{
	uint32_t elapsed_time_in_ms = timestamp_in_ms - wayland_client_state.last_frame_timestamp_in_ms;

	printf("%u ms\n", elapsed_time_in_ms);

	wl_callback_destroy(surface_frame_callback);

	surface_frame_callback = wl_surface_frame(wayland_client_state.w_surface);

	wl_callback_add_listener(surface_frame_callback, &surface_frame_callback_listener, NULL);

	if (elapsed_time_in_ms >= (1000.0 / wayland_client_state.config.fps)) {
		wayland_client_state.last_frame_timestamp_in_ms = timestamp_in_ms;

		wayland_client_state.config.draw_frame();
	}
	/* attaching the buffer is mandatory */

	wl_surface_attach(
		wayland_client_state.w_surface,
		wayland_client_state.w_buffer, 0, 0);

	wl_surface_damage_buffer(
		wayland_client_state.w_surface, 0, 0,
		wayland_client_state.config.display_width,
		wayland_client_state.config.display_height);

	wl_surface_commit(wayland_client_state.w_surface);
}

static struct wl_buffer *shared_memory_init()
{
	if (wayland_client_state.pixels_shm_buffer != NULL) return NULL;

	int shm_fd = shm_open("/shm_file", O_RDWR | O_CREAT | O_EXCL, 0600);
	if (shm_fd < 0)
	{
		perror("failed to create the shared memory object");
		exit(EXIT_FAILURE); // cleanup before exit ?
	}

	wayland_client_state.pixels_shm_buffer_size =
	wayland_client_state.config.display_height *wayland_client_state.config.display_width * 4;

	if (ftruncate(shm_fd, wayland_client_state.pixels_shm_buffer_size) != 0)
	{
		perror("failed to increase the size of the shared memory object");
		close(shm_fd);
		shm_unlink("/shm_file");
		exit(EXIT_FAILURE); // cleanup before exit ?
	}

	wayland_client_state.pixels_shm_buffer = mmap(
		NULL, wayland_client_state.pixels_shm_buffer_size,
		PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
	if (wayland_client_state.pixels_shm_buffer == MAP_FAILED)
	{
		perror("failed to allocate shared memory");
		close(shm_fd);
		shm_unlink("/shm_file");
		exit(EXIT_FAILURE);
	}

	struct wl_shm_pool *shm_pool = wl_shm_create_pool(
		wayland_client_state.w_shm, shm_fd, wayland_client_state.pixels_shm_buffer_size);

	int32_t stride = wayland_client_state.config.display_width * BYTES_PER_PIXEL;

	struct wl_buffer *buffer = wl_shm_pool_create_buffer(
		shm_pool, 0,
		wayland_client_state.config.display_width, wayland_client_state.config.display_height,
		stride, WL_SHM_FORMAT_ARGB8888);

	wl_shm_pool_destroy(shm_pool);

	close(shm_fd);

	shm_unlink("/shm_file");

	return buffer;
}

