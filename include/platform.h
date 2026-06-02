#ifndef PLATFORM_H
	#define PLATFORM_H

	#include <stdbool.h>
	#include <stdint.h>

	typedef void (*DrawFrame)();

	typedef struct {
		int32_t display_width;
		int32_t display_height;
		uint32_t fps;

		DrawFrame draw_frame;
	} PlatformConfig;

	bool platform_init(const PlatformConfig *platform_config);
	void platform_run();
	void platform_shutdown();
#endif
