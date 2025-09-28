#ifndef TOUCH_H__
#define TOUCH_H__

#include <stdint.h>

void touch_init(void);
int touch_get_coord(uint16_t *px, uint16_t *py);
int touch_get_avg_coord(uint16_t *px, uint16_t *py, int samples);
int touch_get_cursor(uint16_t *px, uint16_t *py);

#endif // TOUCH_H__