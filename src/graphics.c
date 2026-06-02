#include <math.h>
#include <stdint.h>
#include <stdio.h> // to be removed

#include <graphics.h>
#include <private-graphics.h>

#define MAX(A,B) ((A > B) ? A : B)
#define MIN(A,B) ((A < B) ? A : B)

typedef struct {
    int32_t display_width;
    int32_t display_height;
    uint32_t *pixels_buffer;
} FrameBuffer;

static FrameBuffer frame_buffer;

// invoked by the platform code
void set_frame_buffer(uint32_t *pixels_buffer, int32_t display_width, int32_t display_height)
{
    // check
   frame_buffer.display_width = display_width; 
   frame_buffer.display_height = display_height; 
   frame_buffer.pixels_buffer = pixels_buffer; 
}

void clear(uint32_t color)
{
    const int32_t size = frame_buffer.display_width * frame_buffer.display_height;
    for (uint32_t i = 0; i < size; i++)
    {
        *(frame_buffer.pixels_buffer + i) = color;
    }
}
void draw_triangle(const Vertex2D *vertices, uint32_t color)
{
    int32_t triangle_min_y = MIN(vertices[0].y, MIN(vertices[1].y, vertices[2].y));
    int32_t triangle_max_y = MAX(vertices[0].y, MAX(vertices[1].y, vertices[2].y));

    int32_t triangle_min_x = MIN(vertices[0].x, MIN(vertices[1].x, vertices[2].x));
    int32_t triangle_max_x = MAX(vertices[0].x, MAX(vertices[1].x, vertices[2].x));

    // is triangle outside of the display screen
    if (
        triangle_max_y < 0 || triangle_min_y > frame_buffer.display_height - 1 ||
        triangle_max_x < 0 || triangle_min_x > frame_buffer.display_width - 1)
        {
            return;
        }

    // some part of the triangle is inside display and some is outside
    triangle_min_y = MAX(triangle_min_y, 0);
    triangle_max_y = MIN(triangle_max_y, frame_buffer.display_height - 1);

    for (int32_t y = triangle_min_y; y <= triangle_max_y; y++)
    {
        int32_t x_begin = ~(1 << 31);
        int32_t x_end = -1;

        edge_loop:
        for (uint32_t i = 0; i < 2; i++)
        {
            for (uint32_t j = i + 1; j < 3; j++)
            {
                int32_t triangle_edge_min_y = MIN(vertices[i].y, vertices[j].y);
                int32_t triangle_edge_max_y = MAX(vertices[i].y, vertices[j].y);

                if (y <  triangle_edge_min_y || triangle_edge_max_y < y)
                {
                    continue;
                }

                // is horizontal line
                if (vertices[i].y == vertices[j].y)
                {
                    x_begin = MIN(vertices[i].x, vertices[j].x);
                    x_end = MAX(vertices[i].x, vertices[j].x);
                    break edge_loop;
                }

                int32_t x;
                // is vertical straight line
                if (vertices[i].x == vertices[j].x)
                {
                    x = vertices[i].x;
                } else
                {
                    double nominator = (y - vertices[j].y) * (vertices[j].x - vertices[i].x);
                    double denominator = vertices[j].y - vertices[i].y;
                    x = (int32_t) round(nominator / denominator + vertices[j].x);
                }

                x_begin = MIN(x_begin, x);
                x_end = MAX(x_end, x);
            }
        }
        // 0 <= x <= frame_buffer.display_width - 1 : clipping
        x_begin = MAX(x_begin, 0);
        x_end = MIN(x_end, frame_buffer.display_width - 1);

        printf("y = %d, x_begin = %d, x_end = %d\n", y, x_begin, x_end);
        for (int32_t x = x_begin; x <= x_end; x++)
        {
            *(frame_buffer.pixels_buffer + y * frame_buffer.display_width + x) = color;
        }
    }
}

void translateX(Vertex2D *vertices, int32_t offset)
{
    for (uint32_t i = 0; i < 3; i++)
    {
        (vertices + i)->x += offset;
    }
}

void translateY(Vertex2D *vertices, int32_t offset)
{
    for (uint32_t i = 0; i < 3; i++)
    {
        (vertices + i)->y += offset;
    }
}

// angle is clockwise
void rotate(Vertex2D *vertices, double angle_in_radians)
{
    const double cosine = cos(angle_in_radians);
    const double sine = sin(angle_in_radians);

    for (uint32_t i = 0; i < 3; i++)
    {
        (vertices + i)->x = (int32_t) round(vertices[i].x * cosine - vertices[i].y * sine);
        (vertices + i)->y = (int32_t) round(vertices[i].x * sine + vertices[i].y * cosine);
    }
}

void scale(Vertex2D *vertices, int32_t factor)
{
    for (uint32_t i = 0; i < 3; i++)
    {
        (vertices + i)->x *= factor;
        (vertices + i)->y *= factor;
    }
}