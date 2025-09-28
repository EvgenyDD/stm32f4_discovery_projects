#ifndef __USB_AUDIO_H
#define __USB_AUDIO_H

#include "usbd_ioreq.h"

// #define MIC_IS_16BIT // comment to define 32-bit

#ifndef USBD_AUDIO_FREQ
/* AUDIO Class Config */
#define USBD_AUDIO_FREQ 48000U
#endif /* USBD_AUDIO_FREQ */

#ifndef USBD_MAX_NUM_INTERFACES
#define USBD_MAX_NUM_INTERFACES 1U
#endif /* USBD_AUDIO_FREQ */

#ifndef AUDIO_HS_BINTERVAL
#define AUDIO_HS_BINTERVAL 0x01U
#endif /* AUDIO_HS_BINTERVAL */

#ifndef AUDIO_FS_BINTERVAL
#define AUDIO_FS_BINTERVAL 0x01U
#endif /* AUDIO_FS_BINTERVAL */

#ifndef AUDIO_OUT_EP
#define AUDIO_OUT_EP 0x01U
#endif /* AUDIO_OUT_EP */

#ifndef AUDIO_IN_EP
#define AUDIO_IN_EP 0x81U
#endif /* AUDIO_OUT_EP */

#define USB_AUDIO_CONFIG_DESC_SIZ 0x64U
#define AUDIO_INTERFACE_DESC_SIZE 0x09U
#define USB_AUDIO_DESC_SIZ 0x09U
#define AUDIO_STANDARD_ENDPOINT_DESC_SIZE 0x09U
#define AUDIO_STREAMING_ENDPOINT_DESC_SIZE 0x07U

#define AUDIO_DESCRIPTOR_TYPE 0x21U
#define USB_DEVICE_CLASS_AUDIO 0x01U
#define AUDIO_SUBCLASS_AUDIOCONTROL 0x01U
#define AUDIO_SUBCLASS_AUDIOSTREAMING 0x02U
#define AUDIO_PROTOCOL_UNDEFINED 0x00U
#define AUDIO_STREAMING_GENERAL 0x01U
#define AUDIO_STREAMING_FORMAT_TYPE 0x02U

/* Audio Descriptor Types */
#define AUDIO_INTERFACE_DESCRIPTOR_TYPE 0x24U
#define AUDIO_ENDPOINT_DESCRIPTOR_TYPE 0x25U

/* Audio Control Interface Descriptor Subtypes */
#define AUDIO_CONTROL_HEADER 0x01U
#define AUDIO_CONTROL_INPUT_TERMINAL 0x02U
#define AUDIO_CONTROL_OUTPUT_TERMINAL 0x03U

#define AUDIO_INPUT_TERMINAL_DESC_SIZE 0x0CU
#define AUDIO_STREAMING_INTERFACE_DESC_SIZE 0x07U

#define AUDIO_FORMAT_TYPE_I 0x01U

#define AUDIO_ENDPOINT_GENERAL 0x01U

#define AUDIO_REQ_GET_CUR 0x81U
#define AUDIO_REQ_SET_CUR 0x01U

#define AUDIO_OUT_STREAMING_CTRL 0x02U

#define AUDIO_DEFAULT_VOLUME 70U

/* Audio Commands enumeration */
typedef enum
{
	AUDIO_CMD_START = 1,
	AUDIO_CMD_PLAY,
	AUDIO_CMD_STOP,
} AUDIO_CMD_TypeDef;

typedef enum
{
	AUDIO_OFFSET_NONE = 0,
	AUDIO_OFFSET_HALF,
	AUDIO_OFFSET_FULL,
	AUDIO_OFFSET_UNKNOWN,
} AUDIO_OffsetTypeDef;

typedef struct
{
	uint8_t cmd;
	uint8_t data[USB_MAX_EP0_SIZE];
	uint8_t len;
	uint8_t unit;
} USBD_AUDIO_ControlTypeDef;

typedef struct
{
	uint32_t alt_setting;
	AUDIO_OffsetTypeDef offset;
	uint8_t rd_enable;
	uint16_t rd_ptr;
	uint16_t wr_ptr;
	USBD_AUDIO_ControlTypeDef control;

	uint8_t buffer[26880];

	uint32_t frequency;
	__IO int16_t timeout;
	uint16_t buffer_length;
	uint16_t dataAmount;
	uint16_t paketDimension;
	uint8_t state;
	uint8_t upper_treshold;
	uint8_t lower_treshold;
} USBD_AUDIO_HandleTypeDef;

typedef struct
{
	int8_t (*Init)(uint32_t AudioFreq, uint32_t Volume, uint32_t options);
	int8_t (*DeInit)(uint32_t options);
	int8_t (*AudioCmd)(uint8_t *pbuf, uint32_t size, uint8_t cmd);
	int8_t (*VolumeCtl)(uint8_t vol);
	int8_t (*MuteCtl)(uint8_t cmd);
	int8_t (*PeriodicTC)(uint8_t *pbuf, uint32_t size, uint8_t cmd);
	int8_t (*GetState)(void);
} USBD_AUDIO_ItfTypeDef;

extern USBD_ClassTypeDef USBD_AUDIO;
#define USBD_AUDIO_CLASS &USBD_AUDIO

uint8_t USBD_AUDIO_RegisterInterface(USBD_HandleTypeDef *pdev, USBD_AUDIO_ItfTypeDef *fops);

int audio_start(void);
int audio_stop(void);

#endif /* __USB_AUDIO_H */
