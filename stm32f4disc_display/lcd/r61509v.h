#ifndef R61509V_LCD_H__
#define R61509V_LCD_H__

#include <stdbool.h>
#include <stdint.h>

#define VGA_BLACK 0x0000
#define VGA_WHITE 0xFFFF
#define VGA_RED 0xF800
#define VGA_GREEN 0x07E0
#define VGA_BLUE 0x001F
#define VGA_SILVER 0xC618
#define VGA_GRAY 0x8410
#define VGA_MAROON 0x8000
#define VGA_YELLOW 0xFFE0
#define VGA_OLIVE 0x8400
#define VGA_LIME 0x07E0
#define VGA_AQUA 0x07FF
#define VGA_TEAL 0x0410
#define VGA_NAVY 0x0010
#define VGA_FUCHSIA 0xF81F
#define VGA_PURPLE 0x8010

void lcd_init(void);

void lcd_fill(uint16_t color);
void lcd_block(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void lcd_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color);
void lcd_pixel(uint16_t x, uint16_t y, uint16_t color);

void lcd_set_font(const uint8_t *font);
void lcd_char(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, char s, uint8_t *act_width);
void lcd_print_str(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *s);
void lcd_print_str_n(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *s, uint32_t len);
void lcd_print(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *format, ...) __attribute__((format(printf, 6, 7)));

void lcd_bitmap(uint16_t x, uint16_t y, uint16_t sx, uint16_t sy, unsigned int *data, uint32_t scale);
void lcd_circle(uint16_t x, uint16_t y, uint16_t radius, uint16_t color);
void lcd_circle_fill(uint16_t x, uint16_t y, uint16_t radius, uint16_t color);

extern const unsigned char font3x5[];
extern const unsigned char font5x8[];
extern const unsigned char font16x24[];
extern const unsigned char fontSTD_swiss721_outline[];
extern const unsigned char font8x12[];
extern const unsigned char font16x16[];
extern const unsigned char font8x16[];

#endif // R61509V_LCD_H__