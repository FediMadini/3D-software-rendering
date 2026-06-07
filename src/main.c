#include "graphics.h"
#include <platform-api.h>

void _draw_frame();

Vertex2D top_left_triangle[] = {
	{.x = 0, .y = 239},
	{.x = 319, .y = 0},
	{.x = 319, .y = 239}
};

Vertex2D bottom_right_triangle[] = {
	{.x = 319, .y = 479},
	{.x = 319, .y = 239},
	{.x = 639, .y = 479}
};

Vertex2D equilateral_triangle[] = {
	{.x = 320, .y = 100},
	{.x = 220, .y = 273},
	{.x = 420, .y = 273}
};

int main()
{
	PlatformConfig platform_config = {
		.display_width = 640,
		.display_height = 480,
		.fps = 1,
		.draw_frame = _draw_frame
	};

	if (!platform_init(&platform_config)) return -1;

	platform_run();

	platform_shutdown();

	return 0;
}

const Vertex2D vertex1 = {.x = 0, .y = 0};
const Vertex2D vertex2 = {.x = 639, .y = 479};

void _draw_frame()
{
	clear(COLOR(0, 0, 0, 255));
	draw_line(&vertex1, &vertex2, COLOR(255, 0, 0, 255));
	draw_triangle(top_left_triangle, COLOR(255, 0, 0, 255));
	draw_triangle(equilateral_triangle, COLOR(0, 255, 0, 255));
	draw_triangle(bottom_right_triangle, COLOR(0, 0, 255, 255));
	//rotate(equilateral_triangle, 3.14159265 / 8);
}
