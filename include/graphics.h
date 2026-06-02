#ifndef GRAPHICS_H
    #define GRAPHICS_H

    #include <stdint.h>

    #define COLOR(R,G,B,A) ((A << 24) | (R << 16) | (G << 8) | B)

    typedef struct {
        int32_t x;
        int32_t y;
    } Vertex2D;

    void clear(uint32_t color);
    void draw_triangle(const Vertex2D *vertices, uint32_t color);

    void translateX(Vertex2D *vertices, int32_t offset);
    void translateY(Vertex2D *vertices, int32_t offset);
    void rotate(Vertex2D *vertices, double angle_in_radians);
    void scale(Vertex2D *vertices,  int32_t factor);
#endif
