#include "touch.h"
#include "platform.h"

struct
{
	float A;
	float B;
	float C;
	float D;
	float E;
	float F;
} Calibr;

static uint8_t spi_rw(uint8_t num)
{
	uint8_t Data = 0;
	while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_TXE) == RESET)
		;
	SPI_I2S_SendData(SPI1, num);
	while(SPI_I2S_GetFlagStatus(SPI1, SPI_I2S_FLAG_RXNE) == RESET)
		;
	return SPI_I2S_ReceiveData(SPI1);
}

static uint16_t get_data(uint8_t control)
{
	uint8_t tData[3] = {control, 0, 0};
	uint8_t rData[3] = {0};

	GPIOC->BSRRH = GPIO_Pin_2;
	for(uint8_t i = 0; i < 3; i++)
		rData[i] = spi_rw(tData[i]);
	GPIOC->BSRRL = GPIO_Pin_2;

	if((control & 0x08) == 0) return (rData[1] << 5) | (rData[2] >> 3);
	return (rData[1] << 4) | (rData[2] >> 4);
}

void touch_init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1, ENABLE);
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA | RCC_AHB1Periph_GPIOC, ENABLE);

	// Initialise SPI
	SPI_InitTypeDef SPIInitStructure = {0};
	SPIInitStructure.SPI_DataSize = SPI_DataSize_8b;
	SPIInitStructure.SPI_FirstBit = SPI_FirstBit_MSB;
	SPIInitStructure.SPI_Mode = SPI_Mode_Master;
	SPIInitStructure.SPI_NSS = SPI_NSS_Soft;
	SPIInitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
	SPIInitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_64;
	SPIInitStructure.SPI_CPHA = SPI_CPHA_1Edge;
	SPIInitStructure.SPI_CPOL = SPI_CPOL_Low;
	SPI_Init(SPI1, &SPIInitStructure);

	GPIO_PinAFConfig(GPIOA, GPIO_PinSource5, GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource6, GPIO_AF_SPI1);
	GPIO_PinAFConfig(GPIOA, GPIO_PinSource7, GPIO_AF_SPI1);

	GPIO_InitTypeDef GPIO_InitStructure = {0};
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1; // IRQ
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOC, &GPIO_InitStructure);

	SPI_Cmd(SPI1, ENABLE);

	// Read a sample, leaving PENIRQ active
	get_data(0x90);

	/* calibr points
	 *
	ILI9327_Circle(25,25, 2);
	ILI9327_Circle(215,25, 2);
	ILI9327_Circle(120,200, 2);
	ILI9327_Circle(25,375, 2);
	ILI9327_Circle(215,375, 2);

	ILI9327_Circle(25,200, 2);
	ILI9327_Circle(215,200, 2);
	 */
	// Calibr.A = 0.080486;
	// Calibr.B = -0.001254;
	// Calibr.C = -32.1536;
	// Calibr.D = 0.00076;
	// Calibr.E = 0.111572;
	// Calibr.F = -32.6017;
}

int touch_get_coord(uint16_t *px, uint16_t *py)
{
	uint32_t allX[7], allY[7];
	get_data(0xd1);
	get_data(0x91);
	for(uint32_t i = 0; i < 7; i++)
	{
		allY[i] = get_data(0xd1);
		allX[i] = get_data(0x91);
	}

	for(uint32_t i = 0; i < 4; i++)
	{
		for(uint32_t j = i; j < 7; j++)
		{
			uint32_t temp = allX[i];
			if(temp > allX[j])
			{
				allX[i] = allX[j];
				allX[j] = temp;
			}
			temp = allY[i];
			if(temp > allY[j])
			{
				allY[i] = allY[j];
				allY[j] = temp;
			}
		}
	}
	get_data(0x90);

	if(GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_1)) return 0;

	*px = 4095 - allX[3];
	*py = 4095 - allY[3];

	return 1;
}

int touch_get_avg_coord(uint16_t *px, uint16_t *py, int samples)
{
	int nRead = 0;
	uint32_t xAcc = 0, yAcc = 0;
	uint16_t x, y;

	while(nRead < samples)
	{
		if(!touch_get_coord(&x, &y)) break;
		xAcc += x;
		yAcc += y;
		nRead++;
	}

	if(nRead == 0) return 0;

	*px = xAcc / nRead;
	*py = yAcc / nRead;
	return 1;
}

int touch_get_cursor(uint16_t *px, uint16_t *py)
{
	uint16_t xx = 0, yy = 0;

	if(touch_get_avg_coord(&yy, &xx, 3) == 0) return 0;

	float x = xx, y = yy;

	*px = (int)(Calibr.A * x + Calibr.B * y + Calibr.C);
	*py = (int)(Calibr.D * x + Calibr.E * y + Calibr.F);

	if((*py) > 500) *py = 0;
	if((*px) > 500) *px = 0;
	return 1;
}
