#include <math.h>
#include <stdint.h>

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
    Vertex2D vertex;
    for (vertex.y = 0; vertex.y < frame_buffer.display_height; vertex.y++)
    {
        for (vertex.x = 0; vertex.x < frame_buffer.display_width; vertex.x++)
        {
            draw_point(&vertex, color);
        }
    }
}

void draw_point(const Vertex2D *vertex, uint32_t color)
{
    // point is outside of screen​
    if (
        vertex->x >= frame_buffer.display_width ||
        vertex->y >= frame_buffer.display_height ||
        vertex->x < 0 ||
        vertex->y < 0)
        return;

    const int32_t offset = vertex->y * frame_buffer.display_width + vertex->x;

    *(frame_buffer.pixels_buffer + offset) = color;
}

// TODO make the function shorter
void draw_line(const Vertex2D *vertex_1, const Vertex2D *vertex_2, uint32_t color)
{      
    const int32_t x1 = vertex_1->x;
    const int32_t x2 = vertex_2->x;
    const int32_t y1 = vertex_1->y;
    const int32_t y2 = vertex_2->y;
    // vertical line
    if (x1 == x2)
    {
        const int32_t y_min = MIN(y1, y2);
        const int32_t y_max = MAX(y1, y2);

        Vertex2D vertex = {.x = x1};
        for (vertex.y = y_min; vertex.y <= y_max; vertex.y++)
        {
            draw_point(&vertex, color);
        }
        return;
    }
    const int32_t x_min = MIN(x1, x2);
    const int32_t x_max = MAX(x1, x2);
    // horizontal line
    if (y1 == y2)
    {
        Vertex2D vertex = {.y = y1};
        for (vertex.x = x_min; vertex.x <= x_max; vertex.x++)
        {
           draw_point(&vertex, color);
        }
        return;
    }
    // normal line
    Vertex2D vertex = {0};
    for (vertex.x = x_min; vertex.x <= x_max; vertex.x++)
    {
        double y_nominator = (y2 - y1) * (vertex.x - x2) + y2 * (x2 - x1);
        vertex.y = (int32_t) round(y_nominator / (x2 - x1));
        draw_point(&vertex, color);
    }
}

void draw_triangle(const Vertex2D *vertices, uint32_t color)
{
    const int32_t triangle_y_min = MIN(vertices[0].y, MIN(vertices[1].y, vertices[2].y));
    const int32_t triangle_y_max = MAX(vertices[0].y, MAX(vertices[1].y, vertices[2].y));
    // TODO stop iteration after x_begin & x_end are found
    for (int32_t y = triangle_y_min; y <= triangle_y_max; y++)
    {
        int32_t x_begin = ~(1 << 31);
        int32_t x_end = -1;
        // iterate over the triangle edges: 0,1 .. 1,2 .. 2,0
        for (uint32_t i = 0; i < 3; i++)
        {
            const int32_t x1 = vertices[i].x;
            const int32_t y1 = vertices[i].y;
            const int32_t x2 = vertices[(i + 1) % 3].x;
            const int32_t y2 = vertices[(i + 1) % 3].y;
            // no intersection with edge i,j
            if (y < MIN(y1, y2) || y > MAX(y1, y2))
            {
                continue;
            }
            // horizontal edge 
            if (y1 == y2)
            {
                x_begin = MIN(x1, x2);
                x_end = MAX(x1, x2);
                break;
            }
            // vertical edge
            if (x1 == x2)
            {
                x_begin = MIN(x1, x_begin);
                x_end = MAX(x1, x_end);
                continue;
            }
            // normal edge
            double nominator = (y - y2) * (x2 - x1);
            int32_t x = (int32_t) round(nominator / (y2 - y1) + x2);

            x_begin = MIN(x, x_begin);
            x_end = MAX(x, x_end);
        }
        // clipping is done by draw_point
        draw_line(
            &(Vertex2D) {.x = x_begin, .y = y},
            &(Vertex2D) {.x = x_end, .y = y},
            color);
    }
}

Vertex2D translateX(Vertex2D *vertex, int32_t offset)
{
    return (Vertex2D) {
        .x = vertex->x + offset, 
        .y = vertex->y
    };
}

Vertex2D translateY(Vertex2D *vertex, int32_t offset)
{
    return (Vertex2D) {
        .x = vertex->x,
        .y = vertex->y + offset 
    };
}

// angle is clockwise
Vertex2D rotate(Vertex2D *vertex, double angle_in_radians)
{
    const double cosine = cos(angle_in_radians);
    const double sine = sin(angle_in_radians);

    return (Vertex2D) {
        .x = (int32_t) round(vertex->x * cosine - vertex->y * sine),
        .y = (int32_t) round(vertex->x * sine + vertex->y * cosine)
    };
}

Vertex2D scale(Vertex2D *vertex, int32_t factor)
{
    return (Vertex2D) {
        .x = vertex->x * factor,
        .y = vertex->y * factor
    };
}

Vertex2D project(Vertex3D *vertex)
{
    // TODO divion by z looses precision use round instead ?
    return (Vertex2D) {
        .x = vertex->x / vertex->z,
        .y = vertex->y / vertex->z
    };
}
// test if 2*(x-xmin)/(xmax-xmin)+1 is more precise
void canonical_view_volume(Vertex3D *vertex_3d, Vertex3D *volume_min_vertex, Vertex3D *volume_max_vertex)
{
    const int32_t x_min = volume_min_vertex->x;
    const int32_t x_max = volume_max_vertex->x;
    vertex_3d->x = (2 * vertex_3d->x - x_min -x_max ) / (x_max - x_min);

    const int32_t y_min = volume_min_vertex->y;
    const int32_t y_max = volume_max_vertex->y;
    vertex_3d->y = (2 * vertex_3d->y - y_min - y_max) / (y_max - y_min);
    // vertex_3d->z = (2 * vertex_3d->z - volume_min_vertex->z - volume_max_vertex->z) / (volume_max_vertex->z - volume_min_vertex->z);
}
// from [-1, 1] to [0, w]
Vertex2D screen(Vertex3D *vertex_3d)
{
    return (Vertex2D) {
        .x = (vertex_3d->x + 1) / 2 * frame_buffer.display_width,
        .y = (vertex_3d->y + 1) / 2 * frame_buffer.display_height
    };
}