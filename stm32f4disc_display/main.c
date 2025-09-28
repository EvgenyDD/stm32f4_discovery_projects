#include "platform.h"
#include "prof.h"
#include "r61509v.h"
#include "stm32f4xx.h"
#include "touch.h"

#define SYSTICK_IN_US (168000000 / 1000000)
#define SYSTICK_IN_MS (168000000 / 1000)

volatile uint32_t system_time_ms = 0;
static int32_t prev_systick = 0;

void delay_ms(volatile uint32_t delay_ms)
{
	volatile uint32_t start = 0;
	int32_t mark_prev = 0;
	prof_mark(&mark_prev);
	const uint32_t time_limit = delay_ms * SYSTICK_IN_MS;
	for(;;)
	{
		start += (uint32_t)prof_mark(&mark_prev);
		if(start >= time_limit) return;
	}
}

void main(void)
{
	prof_init();
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);

	GPIO_InitTypeDef GPIO_InitStructure = {0};
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_12 | GPIO_Pin_13;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	GPIOD->BSRRH = GPIO_Pin_12 | GPIO_Pin_13;

	lcd_init();
	touch_init();

	lcd_rect(0, 0, 400, 240, VGA_GREEN);
	lcd_rect(1, 1, 400 - 2, 240 - 2, VGA_GREEN);
	lcd_rect(2, 2, 400 - 4, 240 - 4, VGA_GREEN);

	lcd_set_font(font5x8);

	uint8_t var = 0;
	uint16_t x = 0, y = 0;
	while(1)
	{
		// time diff
		uint32_t time_diff_systick = (uint32_t)prof_mark(&prev_systick);

		static uint32_t remain_systick_us_prev = 0, remain_systick_ms_prev = 0;
		uint32_t diff_us = (time_diff_systick + remain_systick_us_prev) / (SYSTICK_IN_US);
		remain_systick_us_prev = (time_diff_systick + remain_systick_us_prev) % SYSTICK_IN_US;

		uint32_t diff_ms = (time_diff_systick + remain_systick_ms_prev) / (SYSTICK_IN_MS);
		remain_systick_ms_prev = (time_diff_systick + remain_systick_ms_prev) % SYSTICK_IN_MS;

		system_time_ms += diff_ms;

		if((system_time_ms % 2000) > 200 && (system_time_ms % 2000) < 1200)
			GPIOD->BSRRL = GPIO_Pin_12;
		else
			GPIOD->BSRRH = GPIO_Pin_12;

		if((system_time_ms % 2000) > 400 && (system_time_ms % 2000) < 1400)
			GPIOD->BSRRL = GPIO_Pin_13;
		else
			GPIOD->BSRRH = GPIO_Pin_13;

		lcd_print(10, 10, VGA_LIME, VGA_BLACK, true, "Tick: %ld  ", system_time_ms);

		int sts = touch_get_coord(&x, &y);
		lcd_print(10, 24, VGA_WHITE, VGA_BLACK, true, "%d %d %d   ", sts, x, y);
	}
}