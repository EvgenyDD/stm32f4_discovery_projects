#include "r61509v.h"
#include "platform.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

// R61509V display shield for STM32F4_DISCOVERY

#define LCD_WIDTH 400
#define LCD_HEIGHT 240

static struct
{
	const uint8_t *font;
	uint8_t x_size;
	uint8_t y_size;
	uint8_t offset;
	uint8_t numchars;
	uint8_t inverse;
} cfont;

static char buf_print[255];

#define UPD_BL(x) /* 0-100 */  \
	TIM1->CR1 |= TIM_CR1_UDIS; \
	TIM1->CCR3 = (x);          \
	TIM1->CR1 &= ~TIM_CR1_UDIS;

typedef struct
{
	__IO uint16_t LCD_REG;
	__IO uint16_t LCD_RAM;
} LCD_TypeDef;

/* Note: LCD /CS is NE1 - Bank 1 of NOR/SRAM Bank 1~4 */
#define LCD_BASE ((uint32_t)(0x60000000 | 0x0001fffE))
#define LCD ((LCD_TypeDef *)LCD_BASE)

static void bl_init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure = {0};
	TIM_OCInitTypeDef TIM_OCInitStructure = {0};
	GPIO_InitTypeDef GPIO_InitStructure = {0};

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15; // B15 - BL PWM (TIM1 CH3N)
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_TIM1);

	TIM_TimeBaseStructure.TIM_Period = 100;
	TIM_TimeBaseStructure.TIM_Prescaler = (uint16_t)((SystemCoreClock) / 100000) - 1;
	TIM_TimeBaseStructure.TIM_ClockDivision = 0;
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure);

	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStructure.TIM_Pulse = 0;
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Enable;
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_High;
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Set;
	TIM_OC3Init(TIM1, &TIM_OCInitStructure);

	TIM_OC3PreloadConfig(TIM1, TIM_OCPreload_Enable);
	TIM_ARRPreloadConfig(TIM1, ENABLE);

	TIM_Cmd(TIM1, ENABLE);
	TIM_CtrlPWMOutputs(TIM1, ENABLE);
}

static void write_reg(uint16_t reg, uint16_t data)
{
	LCD->LCD_REG = reg;
	LCD->LCD_RAM = data;
}

// static uint16_t read_reg(uint16_t reg)
// {
// 	LCD->LCD_REG = reg;
// 	return LCD->LCD_RAM;
// }

void lcd_init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOB | RCC_AHB1Periph_GPIOC | RCC_AHB1Periph_GPIOD, ENABLE);

	bl_init();

	GPIO_InitTypeDef GPIO_InitStructure = {0};
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4; // B4 - reset
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_Init(GPIOB, &GPIO_InitStructure);

	GPIOB->BSRRL = GPIO_Pin_4;
	delay_ms(2);
	GPIOB->BSRRH = GPIO_Pin_4;
	delay_ms(2);
	GPIOB->BSRRL = GPIO_Pin_4;
	delay_ms(2);

	UPD_BL(50);

	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD | RCC_AHB1Periph_GPIOE, ENABLE);
	RCC_AHB3PeriphClockCmd(RCC_AHB3Periph_FSMC, ENABLE);

	//      PD0 D2
	//      PD1 D3
	// PD4 NOE RD
	// PD5 NWE WR
	// PD7 NE1 CS
	//      PD8 D13
	//      PD9 D14
	//      PD10 D15
	// PD11 A16 RS (DC)
	//      PD14 D0
	//      PD15 D1
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_7 | GPIO_Pin_8 |
								  GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOD, &GPIO_InitStructure);

	//      PE7 D4
	//      PE8 D5
	//      PE9 D6
	//      PE10 D7
	//      PE11 D8
	//      PE12 D9
	//      PE13 D10
	//      PE14 D11
	//      PE15 D12
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 |
								  GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_14 | GPIO_Pin_15;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOE, &GPIO_InitStructure);

	GPIO_PinAFConfig(GPIOD, GPIO_PinSource0, GPIO_AF_FSMC);	 // D2
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource1, GPIO_AF_FSMC);	 // D3
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource4, GPIO_AF_FSMC);	 // nOE - RD
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource5, GPIO_AF_FSMC);	 // nWE - WR
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource7, GPIO_AF_FSMC);	 // nE1 - CS
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource8, GPIO_AF_FSMC);	 // D13
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource9, GPIO_AF_FSMC);	 // D14
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource10, GPIO_AF_FSMC); // D10
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource11, GPIO_AF_FSMC); // RS (DC)
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource14, GPIO_AF_FSMC); // D0
	GPIO_PinAFConfig(GPIOD, GPIO_PinSource15, GPIO_AF_FSMC); // D1

	GPIO_PinAFConfig(GPIOE, GPIO_PinSource7, GPIO_AF_FSMC);	 // D4
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource8, GPIO_AF_FSMC);	 // D5
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource9, GPIO_AF_FSMC);	 // D6
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource10, GPIO_AF_FSMC); // D7
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource11, GPIO_AF_FSMC); // D8
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource12, GPIO_AF_FSMC); // D9
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource13, GPIO_AF_FSMC); // D10
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource14, GPIO_AF_FSMC); // D11
	GPIO_PinAFConfig(GPIOE, GPIO_PinSource15, GPIO_AF_FSMC); // D12

	FSMC_NORSRAMInitTypeDef FSMC_NORSRAMInitStructure = {0};
	FSMC_NORSRAMTimingInitTypeDef FSMC_NORSRAMTimingInitStructureRead = {0};
	FSMC_NORSRAMTimingInitTypeDef FSMC_NORSRAMTimingInitStructureWrite = {0};

	/* Define Read timing parameters */
	FSMC_NORSRAMTimingInitStructureRead.FSMC_AddressSetupTime = 3; // 3
	FSMC_NORSRAMTimingInitStructureRead.FSMC_AddressHoldTime = 0;  // 0
	FSMC_NORSRAMTimingInitStructureRead.FSMC_DataSetupTime = 15;   // 15
	FSMC_NORSRAMTimingInitStructureRead.FSMC_BusTurnAroundDuration = 0;
	FSMC_NORSRAMTimingInitStructureRead.FSMC_CLKDivision = 0;
	FSMC_NORSRAMTimingInitStructureRead.FSMC_DataLatency = 0;
	FSMC_NORSRAMTimingInitStructureRead.FSMC_AccessMode = FSMC_AccessMode_A;

	/* Define Write Timing parameters */
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_AddressSetupTime = 4; // 4
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_AddressHoldTime = 0;	// 0
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_DataSetupTime = 5;	// 5
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_BusTurnAroundDuration = 0;
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_CLKDivision = 0;
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_DataLatency = 0;
	FSMC_NORSRAMTimingInitStructureWrite.FSMC_AccessMode = FSMC_AccessMode_A;

	/* Define protocol type */
	FSMC_NORSRAMInitStructure.FSMC_Bank = FSMC_Bank1_NORSRAM1;						 // Bank1
	FSMC_NORSRAMInitStructure.FSMC_DataAddressMux = FSMC_DataAddressMux_Disable;	 // No mux
	FSMC_NORSRAMInitStructure.FSMC_MemoryType = FSMC_MemoryType_SRAM;				 // SRAM type
	FSMC_NORSRAMInitStructure.FSMC_MemoryDataWidth = FSMC_MemoryDataWidth_16b;		 // 16 bits wide
	FSMC_NORSRAMInitStructure.FSMC_BurstAccessMode = FSMC_BurstAccessMode_Disable;	 // No Burst
	FSMC_NORSRAMInitStructure.FSMC_AsynchronousWait = FSMC_AsynchronousWait_Disable; // No wait
	FSMC_NORSRAMInitStructure.FSMC_WrapMode = FSMC_WrapMode_Disable;				 // No wrap mode
	FSMC_NORSRAMInitStructure.FSMC_ExtendedMode = FSMC_ExtendedMode_Enable;			 // Allow distinct Read/Write parameters
	FSMC_NORSRAMInitStructure.FSMC_WriteOperation = FSMC_WriteOperation_Enable;
	FSMC_NORSRAMInitStructure.FSMC_WaitSignalPolarity = FSMC_WaitSignalPolarity_Low;
	FSMC_NORSRAMInitStructure.FSMC_WaitSignalActive = FSMC_WaitSignalActive_BeforeWaitState;
	FSMC_NORSRAMInitStructure.FSMC_WaitSignal = FSMC_WaitSignal_Disable;
	FSMC_NORSRAMInitStructure.FSMC_WriteBurst = FSMC_WriteBurst_Disable;
	FSMC_NORSRAMInitStructure.FSMC_ReadWriteTimingStruct = &FSMC_NORSRAMTimingInitStructureRead;
	FSMC_NORSRAMInitStructure.FSMC_WriteTimingStruct = &FSMC_NORSRAMTimingInitStructureWrite;
	FSMC_NORSRAMInit(&FSMC_NORSRAMInitStructure);

	FSMC_NORSRAMCmd(FSMC_Bank1_NORSRAM1, ENABLE);

	write_reg(0x0000, 0x0000);
	write_reg(0x0000, 0x0000);
	write_reg(0x0000, 0x0000);
	write_reg(0x0000, 0x0000);
	delay_ms(15);
	write_reg(0x0400, 0x6200);
	write_reg(0x0008, 0x0808);

	write_reg(0x0300, 0x0C00);
	write_reg(0x0301, 0x5A0B);
	write_reg(0x0302, 0x0906);
	write_reg(0x0303, 0x1017);
	write_reg(0x0304, 0x2300);
	write_reg(0x0305, 0x1700);
	write_reg(0x0306, 0x6309);
	write_reg(0x0307, 0x0C09);
	write_reg(0x0308, 0x100C);
	write_reg(0x0309, 0x2232);

	write_reg(0x0010, 0x0016);
	write_reg(0x0011, 0x0101);
	write_reg(0x0012, 0x0000);
	write_reg(0x0013, 0x0001);

	write_reg(0x0100, 0x0330);
	write_reg(0x0101, 0x0237);
	write_reg(0x0103, 0x0D00);
	write_reg(0x0280, 0x6100);
	write_reg(0x0102, 0xC1B0);
	delay_ms(50);

	write_reg(0x0001, 0x0100);
	write_reg(0x0002, 0x0100);
	write_reg(0x0003, 0x1030);
	write_reg(0x0009, 0x0001);
	write_reg(0x000C, 0x0000);
	write_reg(0x0090, 0x8000);
	write_reg(0x000F, 0x0000);

	write_reg(0x0210, 0x0000);
	write_reg(0x0211, 0x00EF);
	write_reg(0x0212, 0x0000);
	write_reg(0x0213, 0x018F);
	write_reg(0x0500, 0x0000);
	write_reg(0x0501, 0x0000);
	write_reg(0x0502, 0x005F);
	write_reg(0x0401, 0x0000);
	write_reg(0x0404, 0x0000);
	delay_ms(50);

	write_reg(0x0001, 0x0000);
	write_reg(0x003, 0x1038);

	write_reg(0x0007, 0x0100);
	delay_ms(50);

	write_reg(0x0200, 0x0000);
	write_reg(0x0201, 0x0000);

	lcd_fill(VGA_BLACK);
}

static void set_range(uint16_t x1, uint16_t x2, uint16_t y1, uint16_t y2)
{
	write_reg(0x0200, y1);
	write_reg(0x0201, x1);

	write_reg(0x0212, x1);
	write_reg(0x0210, y1);

	write_reg(0x0213, x2);
	write_reg(0x0211, y2);

	LCD->LCD_REG = 0x0202;
}

void lcd_fill(uint16_t color)
{
	uint32_t pixelSum = LCD_WIDTH * LCD_HEIGHT;
	set_range(0, LCD_WIDTH - 1, 0, LCD_HEIGHT - 1);
	for(uint32_t i = 0; i < pixelSum; i++)
	{
		LCD->LCD_RAM = color;
	}
}

void lcd_block(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
	uint32_t pixelSum = width * height;
	set_range(x, x + width - 1, y, y + height - 1);
	for(uint32_t i = 0; i < pixelSum; i++)
	{
		LCD->LCD_RAM = color;
	}
}

void lcd_rect(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color)
{
	lcd_block(x, y, width, 1, color);
	lcd_block(x, y, 1, height, color);
	lcd_block(x, y + height - 1, width, 1, color);
	lcd_block(x + width - 1, y, 1, height, color);
}

void lcd_pixel(uint16_t x, uint16_t y, uint16_t color)
{
	if(x >= LCD_WIDTH || y >= LCD_HEIGHT) return;
	// x = 71 - x;
	y = LCD_HEIGHT - 1 - y;
	// en ? (buffer[1 + 28 + ((y >> 3) << 7) + x] |= (1 << (y & 0x7)))
	//    : (buffer[1 + 28 + ((y >> 3) << 7) + x] &= ~(1 << (y & 0x7)));
	set_range(x, x, y, y);
	LCD->LCD_RAM = color;
}

void lcd_set_font(const uint8_t *font)
{
	cfont.font = font;
	cfont.x_size = cfont.font[0];
	cfont.y_size = cfont.font[1];
	cfont.offset = cfont.font[2];
	cfont.numchars = cfont.font[3];
	cfont.inverse = cfont.font[4];
}

#define BitIsSet(x, y) ((x) & (1 << (y)))

void lcd_char(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, char s, uint8_t *act_width)
{
#define FONT_WIDTH cfont.x_size
#define FONT_HEIGHT cfont.y_size
	*act_width = 0;
	if(s >= cfont.offset + cfont.numchars) return;

	uint8_t scale = 1;
	uint8_t _transparent = 0;

	uint32_t temp = (uint32_t)((s - cfont.offset) * FONT_WIDTH * (FONT_HEIGHT < 8 ? 8 : FONT_HEIGHT) / 8) + 5;

	if(BitIsSet(cfont.inverse, 7))
	{ // STD FONTS
		for(int16_t j = FONT_HEIGHT * scale - 1; j > -1; j--)
		{
			for(int8_t k = 0; k < FONT_WIDTH / 8; k++)
			{
				char frame = cfont.font[temp++];
				for(uint8_t i = 0; i < 8 * scale; i++)
				{
					if(BitIsSet(frame, cfont.inverse & 0x01 ? (7 - i) : (i)))
					{
						lcd_pixel(x + k * 8 * scale + 8 * scale - 1 - i, y + j, color);
						if(*act_width < k * 8 * scale + 8 * scale - 1 - i) *act_width = k * 8 * scale + 8 * scale - 1 - i;
					}
					else if(!_transparent)
					{
						lcd_pixel(x + k * 8 * scale + 8 * scale - 1 - i, y + j, color_bg);
					}
				}
			}
			if(j % (scale) != 0) temp -= 2;
		}
	}
	else
	{
		for(uint16_t j = 0; j < FONT_WIDTH * (FONT_HEIGHT / 8 + FONT_HEIGHT % 8 ? 1 : 0) * scale; j++)
		{
			char frame = cfont.font[temp];

			for(uint8_t i = 0; i < FONT_HEIGHT * scale; i++)
			{
				if(BitIsSet(frame, cfont.inverse & 0x01 ? (7 - i / scale) : (i / scale)))
				{
					lcd_pixel(x + j, y + i, color);
					if(*act_width < j) *act_width = j;
				}
				else if(!_transparent)
				{
					lcd_pixel(x + j, y + i, color_bg);
				}
			}
			if(j % scale == (scale - 1)) temp++;
		}
	}
}

void lcd_print_str(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *s)
{
	for(const char *it = s; *it; it++)
	{
		uint8_t act_width;
		lcd_char(x, y, color, color_bg, *it, &act_width);
		x += (monospace ? cfont.x_size : (act_width + 1)) + 1;
	}
}

void lcd_print_str_n(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *s, uint32_t len)
{
	for(uint32_t i = 0; i < len; i++)
	{
		uint8_t act_width;
		lcd_char(x, y, color, color_bg, s[i], &act_width);
		x += (monospace ? cfont.x_size : (act_width + 1)) + 1;
	}
}

void lcd_print(uint16_t x, uint16_t y, uint16_t color, uint16_t color_bg, bool monospace, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vsnprintf(buf_print, sizeof(buf_print) + 1, format, args);
	va_end(args);
	lcd_print_str(x, y, color, color_bg, monospace, buf_print);
}

void lcd_bitmap(uint16_t x, uint16_t y, uint16_t sx, uint16_t sy, unsigned int *data, uint32_t scale)
{
	uint16_t color;
	bool orient = 1;

	if(scale == 1) // default
	{
		if(orient)
		{
			set_range(x, y, x + sx - 1, y + sy - 1);
			for(uint32_t tc = 0; tc < (sx * sy); tc++)
			{
				color = data[tc];
				LCD->LCD_RAM = color;
			}
		}
		else
		{
			for(uint32_t ty = 0; ty < sy; ty++)
			{
				set_range(x, y + ty, x + sx - 1, y + ty);
				for(int tx = sx; tx >= 0; tx--)
				{
					color = data[(ty * sx) + tx];
					LCD->LCD_RAM = color;
				}
			}
		}
	}
	else
	{
		if(orient)
		{
			for(uint32_t ty = 0; ty < sy; ty++)
			{
				set_range(x, y + (ty * scale), x + ((sx * scale) - 1), y + (ty * scale) + scale);
				for(uint32_t tsy = 0; tsy < scale; tsy++)
				{
					for(int tx = 0; tx < sx; tx++)
					{
						color = data[(ty * sx) + tx];
						for(uint32_t tsx = 0; tsx < scale; tsx++)
							LCD->LCD_RAM = color;
					}
				}
			}
		}
		else
		{
			for(uint32_t ty = 0; ty < sy; ty++)
			{
				for(uint32_t tsy = 0; tsy < scale; tsy++)
				{
					set_range(x, y + (ty * scale) + tsy, x + ((sx * scale) - 1), y + (ty * scale) + tsy);

					for(int tx = sx; tx >= 0; tx--)
					{
						color = data[(ty * sx) + tx];
						for(uint32_t tsx = 0; tsx < scale; tsx++)
							LCD->LCD_RAM = color;
					}
				}
			}
		}
	}
}

void lcd_circle(uint16_t x, uint16_t y, uint16_t radius, uint16_t color)
{
	int32_t D, CurX = 0, CurY = radius;
	D = 3 - (radius << 1);

	while(CurX <= CurY)
	{
		lcd_pixel(x + CurX, y + CurY, color);
		lcd_pixel(x + CurX, y - CurY, color);
		lcd_pixel(x - CurX, y + CurY, color);
		lcd_pixel(x - CurX, y - CurY, color);
		lcd_pixel(x + CurY, y + CurX, color);
		lcd_pixel(x + CurY, y - CurX, color);
		lcd_pixel(x - CurY, y + CurX, color);
		lcd_pixel(x - CurY, y - CurX, color);

		if(D < 0)
		{
			D += (CurX << 2) + 6;
		}
		else
		{
			D += ((CurX - CurY) << 2) + 10;
			CurY--;
		}
		CurX++;
	}
}

void lcd_circle_fill(uint16_t x, uint16_t y, uint16_t radius, uint16_t color)
{
	for(int y1 = -radius; y1 <= 0; y1++)
		for(int x1 = -radius; x1 <= 0; x1++)
			if(x1 * x1 + y1 * y1 <= radius * radius)
			{
				lcd_block(x + x1, LCD_HEIGHT - 1 - y + y1, 2 * -x1, 1, color);
				lcd_block(x + x1, LCD_HEIGHT - 1 - y - y1, 2 * -x1, 1, color);
				break;
			}
}