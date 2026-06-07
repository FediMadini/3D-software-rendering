#ifndef GRAPHICS_H
    #define GRAPHICS_H

    #include <stdint.h>

    #define COLOR(R,G,B,A) ((A << 24) | (R << 16) | (G << 8) | B)

    typedef struct {
        int32_t x;
        int32_t y;
    } Vertex2D;

    typedef struct {
        int32_t x;
        int32_t y;
        int32_t z;
    } Vertex3D;

    void clear(uint32_t color);

    void draw_point(const Vertex2D *vertex, uint32_t color);
    void draw_line(const Vertex2D *vertex_1, const Vertex2D *vertex_2, uint32_t color);
    void draw_triangle(const Vertex2D *vertices, uint32_t color);

    Vertex2D translateX(Vertex2D *vertex, int32_t offset);
    Vertex2D translateY(Vertex2D *vertex, int32_t offset);
    Vertex2D rotate(Vertex2D *vertex, double angle_in_radians);
    Vertex2D scale(Vertex2D *vertex, int32_t factor);
#endif
