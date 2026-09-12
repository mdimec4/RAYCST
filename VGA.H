#ifndef VGA_H
#define VGA_H

#include <dos.h>
#include <conio.h>
#include <string.h>

#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 200

void vga_setup(void);
void vga_restore(void);
void set_mode13h(void);
void restore_text_mode(void);
void draw_pixel(int x, int y, unsigned char color);
void draw_rectangle(int x0, int y0, int width, int height, unsigned char color);
void draw_circle(int x_centre, int y_centre, int r, unsigned char color);
void draw_circle_fill(int x_centre, int y_centre, int r, unsigned char color);
void clear_vga(unsigned char color);
void display(void);
void draw_char(int cx, int cy, unsigned char ch, unsigned char color, unsigned char bg_color);
void draw_string(int x, int y, const char *s, unsigned char color, unsigned char bg_color);
#endif