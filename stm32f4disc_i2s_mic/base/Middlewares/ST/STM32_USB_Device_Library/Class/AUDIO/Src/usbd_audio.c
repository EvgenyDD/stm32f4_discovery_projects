#include "usbd_audio.h"
#include "usbd_ctlreq.h"
#include <stdbool.h>

#ifdef MIC_IS_16BIT
#define MULT 2
#else
#define MULT 4
#endif

extern I2S_HandleTypeDef hi2s2;

static USBD_AUDIO_HandleTypeDef haudio = {0};

#define AUDIO_SAMPLE_FREQ(freq) \
	(uint8_t)(freq), (uint8_t)((freq >> 8)), (uint8_t)((freq >> 16))

#define AUDIO_PACKET_SZE(freq) \
	((freq / 1000 + 2) * 1 * MULT) & 0xFF, ((freq / 1000 + 2) * 1 * MULT) >> 8

#define AUDIO_IN_PACKET(freq) (uint32_t)((((freq / 1000) + 2) * 8) * MULT)

bool _running = false;

#define MIC_MS_PER_PACKET 20
#define MIC_SAMPLES_PER_PACKET (USBD_AUDIO_FREQ / 1000 * MIC_MS_PER_PACKET) // == 960

static int32_t _sampleBuffer[MIC_SAMPLES_PER_PACKET * 2 * 2];
static uint8_t _sendBuffer[MIC_SAMPLES_PER_PACKET * 2 * MULT];

static uint8_t IsocInBuffDummy[48 * 4 * MULT] = {0};

/* USB AUDIO device Configuration Descriptor */
__ALIGN_BEGIN static uint8_t USBD_AUDIO_CfgDesc[USB_AUDIO_CONFIG_DESC_SIZ] __ALIGN_END = {
	/* Configuration 1 */
	0x09,							   /* bLength */
	USB_DESC_TYPE_CONFIGURATION,	   /* bDescriptorType */
	LOBYTE(USB_AUDIO_CONFIG_DESC_SIZ), /* wTotalLength */
	HIBYTE(USB_AUDIO_CONFIG_DESC_SIZ),
	0x02, /* bNumInterfaces */
	0x01, /* bConfigurationValue */
	0x00, /* iConfiguration */
#if (USBD_SELF_POWERED == 1U)
	0xC0, /* bmAttributes: Bus Powered according to user configuration */
#else
	0x80, /* bmAttributes: Bus Powered according to user configuration */
#endif				/* USBD_SELF_POWERED */
	USBD_MAX_POWER, /* MaxPower (mA) */
	/* 09 byte*/

	/* USB Speaker Standard interface descriptor */
	AUDIO_INTERFACE_DESC_SIZE,	 /* bLength */
	USB_DESC_TYPE_INTERFACE,	 /* bDescriptorType */
	0x00,						 /* bInterfaceNumber */
	0x00,						 /* bAlternateSetting */
	0x00,						 /* bNumEndpoints */
	USB_DEVICE_CLASS_AUDIO,		 /* bInterfaceClass */
	AUDIO_SUBCLASS_AUDIOCONTROL, /* bInterfaceSubClass */
	AUDIO_PROTOCOL_UNDEFINED,	 /* bInterfaceProtocol */
	0x00,						 /* iInterface */
	/* 09 byte*/

	/* USB Speaker Class-specific AC Interface Descriptor */
	AUDIO_INTERFACE_DESC_SIZE,		 /* bLength */
	AUDIO_INTERFACE_DESCRIPTOR_TYPE, /* bDescriptorType */
	AUDIO_CONTROL_HEADER,			 /* bDescriptorSubtype */
	0x00, /* 1.00 */				 /* bcdADC */
	0x01,
	0x1E, /* wTotalLength */
	0x00,
	0x01, /* bInCollection */
	0x01, /* baInterfaceNr */
	/* 09 byte*/

	/* USB Speaker Input Terminal Descriptor */
	AUDIO_INPUT_TERMINAL_DESC_SIZE,	 /* bLength */
	AUDIO_INTERFACE_DESCRIPTOR_TYPE, /* bDescriptorType */
	AUDIO_CONTROL_INPUT_TERMINAL,	 /* bDescriptorSubtype */
	0x01,							 /* bTerminalID */
	0x01,							 /* wTerminalType Microphone 0x0201 */
	0x02,
	0x00, /* bAssocTerminal */
	0x01, /* bNrChannels */
	0x00, /* wChannelConfig 0x0000  Mono */
	0x00,
	0x00, /* iChannelNames */
	0x00, /* iTerminal */
	/* 12 byte*/

	/* Mic Output Terminal Descriptor */
	0x09,							 /* bLength */
	AUDIO_INTERFACE_DESCRIPTOR_TYPE, /* bDescriptorType */
	AUDIO_CONTROL_OUTPUT_TERMINAL,	 /* bDescriptorSubtype */
	0x02,							 /* bTerminalID */
	0x01,							 /* wTerminalType  0x0101 */
	0x01,
	0x00, /* bAssocTerminal */
	0x01, /* bSourceID */
	0x00, /* iTerminal */
	/* 09 byte */

	/* USB Speaker Standard AS Interface Descriptor - Audio Streaming Zero Bandwidth */
	/* Interface 1, Alternate Setting 0                                              */
	AUDIO_INTERFACE_DESC_SIZE,	   /* bLength */
	USB_DESC_TYPE_INTERFACE,	   /* bDescriptorType */
	0x01,						   /* bInterfaceNumber */
	0x00,						   /* bAlternateSetting */
	0x00,						   /* bNumEndpoints */
	USB_DEVICE_CLASS_AUDIO,		   /* bInterfaceClass */
	AUDIO_SUBCLASS_AUDIOSTREAMING, /* bInterfaceSubClass */
	AUDIO_PROTOCOL_UNDEFINED,	   /* bInterfaceProtocol */
	0x00,						   /* iInterface */
	/* 09 byte*/

	/* USB Speaker Standard AS Interface Descriptor - Audio Streaming Operational */
	/* Interface 1, Alternate Setting 1                                           */
	AUDIO_INTERFACE_DESC_SIZE,	   /* bLength */
	USB_DESC_TYPE_INTERFACE,	   /* bDescriptorType */
	0x01,						   /* bInterfaceNumber */
	0x01,						   /* bAlternateSetting */
	0x01,						   /* bNumEndpoints */
	USB_DEVICE_CLASS_AUDIO,		   /* bInterfaceClass */
	AUDIO_SUBCLASS_AUDIOSTREAMING, /* bInterfaceSubClass */
	AUDIO_PROTOCOL_UNDEFINED,	   /* bInterfaceProtocol */
	0x00,						   /* iInterface */
	/* 09 byte*/

	/* USB Speaker Audio Streaming Interface Descriptor */
	AUDIO_STREAMING_INTERFACE_DESC_SIZE, /* bLength */
	AUDIO_INTERFACE_DESCRIPTOR_TYPE,	 /* bDescriptorType */
	AUDIO_STREAMING_GENERAL,			 /* bDescriptorSubtype */
	0x02,								 /* bTerminalLink */
	0x01,								 /* bDelay */
	0x01,								 /* wFormatTag AUDIO_FORMAT_PCM  0x0001 */
	0x00,
	/* 07 byte*/

	/* USB Speaker Audio Type I Format Interface Descriptor */
	0x0B,								/* bLength */
	AUDIO_INTERFACE_DESCRIPTOR_TYPE,	/* bDescriptorType */
	AUDIO_STREAMING_FORMAT_TYPE,		/* bDescriptorSubtype */
	AUDIO_FORMAT_TYPE_I,				/* bFormatType */
	0x01,								/* bNrChannels */
	MULT,								/* bSubFrameSize 2/4 Bytes per frame */
	8 * MULT,							/* bBitResolution */
	0x01,								/* bSamFreqType only one frequency supported */
	AUDIO_SAMPLE_FREQ(USBD_AUDIO_FREQ), /* Audio sampling frequency coded on 3 bytes */
	/* 11 byte*/

	/* Endpoint 1 - Standard Descriptor */
	AUDIO_STANDARD_ENDPOINT_DESC_SIZE, /* bLength */
	USB_DESC_TYPE_ENDPOINT,			   /* bDescriptorType */
	AUDIO_IN_EP,					   /* bEndpointAddress 1 out endpoint */
	0x05,							   /* bmAttributes */
	AUDIO_PACKET_SZE(USBD_AUDIO_FREQ), /* wMaxPacketSize in Bytes (Freq(Samples)*1(Mono)*2(HalfWord)) */
	AUDIO_FS_BINTERVAL,				   /* bInterval */
	0x00,							   /* bRefresh */
	0x00,							   /* bSynchAddress */
	/* 09 byte*/

	/* Endpoint - Audio Streaming Descriptor */
	AUDIO_STREAMING_ENDPOINT_DESC_SIZE, /* bLength */
	AUDIO_ENDPOINT_DESCRIPTOR_TYPE,		/* bDescriptorType */
	AUDIO_ENDPOINT_GENERAL,				/* bDescriptor */
	0x00,								/* bmAttributes */
	0x00,								/* bLockDelayUnits */
	0x00,								/* wLockDelay */
	0x00,
	/* 07 byte*/
};

/* USB Standard Device Descriptor */
__ALIGN_BEGIN static uint8_t USBD_AUDIO_DeviceQualifierDesc[USB_LEN_DEV_QUALIFIER_DESC] __ALIGN_END = {
	USB_LEN_DEV_QUALIFIER_DESC,
	USB_DESC_TYPE_DEVICE_QUALIFIER,
	0x00,
	0x02,
	0x00,
	0x00,
	0x00,
	0x40,
	0x01,
	0x00,
};

static uint8_t USBD_AUDIO_Init(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
	memset(&haudio, 0, sizeof(USBD_AUDIO_HandleTypeDef));

	haudio.paketDimension = (USBD_AUDIO_FREQ / 1000 * 1 * MULT);
	haudio.frequency = USBD_AUDIO_FREQ;
	haudio.buffer_length = haudio.paketDimension * AUDIO_IN_PACKET_NUM;
	haudio.upper_treshold = 5;
	haudio.lower_treshold = 2;
	haudio.state = STATE_USB_WAITING_FOR_INIT;
	haudio.wr_ptr = 3 * haudio.paketDimension;
	haudio.rd_ptr = 0;
	haudio.dataAmount = 0;

	/* Initialize the Audio output Hardware layer */
	if(((USBD_AUDIO_ItfTypeDef *)pdev->pUserData[pdev->classId])->Init(USBD_AUDIO_FREQ, AUDIO_DEFAULT_VOLUME, 0U) != 0U) return USBD_FAIL;

	USBD_LL_OpenEP(pdev, AUDIO_IN_EP, USBD_EP_TYPE_ISOC, AUDIO_IN_PACKET(USBD_AUDIO_FREQ));
	USBD_LL_FlushEP(pdev, AUDIO_IN_EP);
	USBD_LL_Transmit(pdev, AUDIO_IN_EP, IsocInBuffDummy, haudio.paketDimension);

	haudio.state = STATE_USB_IDLE;

	return USBD_OK;
}

static uint8_t USBD_AUDIO_DeInit(USBD_HandleTypeDef *pdev, uint8_t cfgidx)
{
	USBD_LL_CloseEP(pdev, AUDIO_IN_EP);
	return USBD_OK;
}

static void AUDIO_REQ_GetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
	memset(haudio.control.data, 0, USB_MAX_EP0_SIZE);
	(void)USBD_CtlSendData(pdev, haudio.control.data, MIN(req->wLength, USB_MAX_EP0_SIZE)); /* Send the current mute state */
}

static void AUDIO_REQ_SetCurrent(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
	if(req->wLength != 0U)
	{
		haudio.control.cmd = AUDIO_REQ_SET_CUR;									/* Set the request value */
		haudio.control.len = (uint8_t)MIN(req->wLength, USB_MAX_EP0_SIZE);		/* Set the request data length */
		haudio.control.unit = HIBYTE(req->wIndex);								/* Set the request target unit */
		(void)USBD_CtlPrepareRx(pdev, haudio.control.data, haudio.control.len); /* Prepare the reception of the buffer over EP0 */
	}
}

static void *USBD_AUDIO_GetAudioHeaderDesc(uint8_t *pConfDesc)
{
	USBD_ConfigDescTypeDef *desc = (USBD_ConfigDescTypeDef *)(void *)pConfDesc;
	USBD_DescHeaderTypeDef *pdesc = (USBD_DescHeaderTypeDef *)(void *)pConfDesc;
	uint8_t *pAudioDesc = NULL;
	uint16_t ptr;

	if(desc->wTotalLength > desc->bLength)
	{
		ptr = desc->bLength;

		while(ptr < desc->wTotalLength)
		{
			pdesc = USBD_GetNextDesc((uint8_t *)pdesc, &ptr);
			if((pdesc->bDescriptorType == AUDIO_INTERFACE_DESCRIPTOR_TYPE) &&
			   (pdesc->bDescriptorSubType == AUDIO_CONTROL_HEADER))
			{
				pAudioDesc = (uint8_t *)pdesc;
				break;
			}
		}
	}
	return pAudioDesc;
}

static uint8_t USBD_AUDIO_Setup(USBD_HandleTypeDef *pdev, USBD_SetupReqTypedef *req)
{
	uint16_t len;
	uint8_t *pbuf;
	uint16_t status_info = 0U;
	USBD_StatusTypeDef ret = USBD_OK;

	switch(req->bmRequest & USB_REQ_TYPE_MASK)
	{
	case USB_REQ_TYPE_CLASS:
		switch(req->bRequest)
		{
		case AUDIO_REQ_GET_CUR: AUDIO_REQ_GetCurrent(pdev, req); break;
		case AUDIO_REQ_SET_CUR: AUDIO_REQ_SetCurrent(pdev, req); break;

		default:
			USBD_CtlError(pdev, req);
			ret = USBD_FAIL;
			break;
		}
		break;

	case USB_REQ_TYPE_STANDARD:
		switch(req->bRequest)
		{
		case USB_REQ_GET_STATUS:
			if(pdev->dev_state == USBD_STATE_CONFIGURED)
			{
				(void)USBD_CtlSendData(pdev, (uint8_t *)&status_info, 2U);
			}
			else
			{
				USBD_CtlError(pdev, req);
				ret = USBD_FAIL;
			}
			break;

		case USB_REQ_GET_DESCRIPTOR:
			if((req->wValue >> 8) == AUDIO_DESCRIPTOR_TYPE)
			{
				pbuf = (uint8_t *)USBD_AUDIO_GetAudioHeaderDesc(pdev->pConfDesc);
				if(pbuf != NULL)
				{
					len = MIN(USB_AUDIO_DESC_SIZ, req->wLength);
					(void)USBD_CtlSendData(pdev, pbuf, len);
				}
				else
				{
					USBD_CtlError(pdev, req);
					ret = USBD_FAIL;
				}
			}
			break;

		case USB_REQ_GET_INTERFACE:
			if(pdev->dev_state == USBD_STATE_CONFIGURED)
			{
				(void)USBD_CtlSendData(pdev, (uint8_t *)&haudio.alt_setting, 1U);
			}
			else
			{
				USBD_CtlError(pdev, req);
				ret = USBD_FAIL;
			}
			break;

		case USB_REQ_SET_INTERFACE:
			if(pdev->dev_state == USBD_STATE_CONFIGURED)
			{
				if((uint8_t)(req->wValue) <= USBD_MAX_NUM_INTERFACES)
				{
					haudio.alt_setting = (uint8_t)(req->wValue);
				}
				else
				{
					/* Call the error management function (command will be NAKed) */
					USBD_CtlError(pdev, req);
					ret = USBD_FAIL;
				}
			}
			else
			{
				USBD_CtlError(pdev, req);
				ret = USBD_FAIL;
			}
			break;

		case USB_REQ_CLEAR_FEATURE: break;

		default:
			USBD_CtlError(pdev, req);
			ret = USBD_FAIL;
			break;
		}
		break;
	default:
		USBD_CtlError(pdev, req);
		ret = USBD_FAIL;
		break;
	}

	return ret;
}

static uint8_t *USBD_AUDIO_GetCfgDesc(uint16_t *length)
{
	*length = (uint16_t)sizeof(USBD_AUDIO_CfgDesc);
	return USBD_AUDIO_CfgDesc;
}

void USBD_AUDIO_Data_Transfer(void *audioData, uint16_t PCMSamples)
{
	uint16_t dataAmount = PCMSamples * MULT;
	uint16_t true_dim = haudio.buffer_length;
	uint16_t packet_dim = haudio.paketDimension;

	if(haudio.state == STATE_USB_REQUESTS_STARTED || haudio.dataAmount != dataAmount)
	{
		/*USB parameters definition, based on the amount of data passed*/
		haudio.dataAmount = dataAmount;
		uint16_t wr_rd_offset = (AUDIO_IN_PACKET_NUM / 2) * dataAmount / packet_dim;
		haudio.wr_ptr = wr_rd_offset * packet_dim;
		haudio.rd_ptr = 0;
		haudio.upper_treshold = wr_rd_offset + 1;
		haudio.lower_treshold = wr_rd_offset - 1;
		haudio.buffer_length = (packet_dim * (dataAmount / packet_dim) * AUDIO_IN_PACKET_NUM);

		if(sizeof(haudio.buffer) < haudio.buffer_length + haudio.dataAmount) Error_Handler();
		memset(haudio.buffer, 0, (haudio.buffer_length + haudio.dataAmount));
		haudio.state = STATE_USB_BUFFER_WRITE_STARTED;
	}
	else if(haudio.state == STATE_USB_BUFFER_WRITE_STARTED)
	{
		if(haudio.timeout++ == TIMEOUT_VALUE)
		{
			haudio.state = STATE_USB_IDLE;
			audio_stop();
			haudio.timeout = 0;
		}
		memcpy((uint8_t *)&haudio.buffer[haudio.wr_ptr], audioData, dataAmount);
		haudio.wr_ptr += dataAmount;
		haudio.wr_ptr = haudio.wr_ptr % (true_dim);
		if((haudio.wr_ptr - dataAmount) == 0)
		{
			memcpy((uint8_t *)(((uint8_t *)haudio.buffer) + true_dim), (uint8_t *)haudio.buffer, dataAmount);
		}
	}
}

void sendData(volatile int32_t *data_in, uint8_t *data_out)
{
	if(_running)
	{
		uint8_t *dest2 = data_out;
		for(uint32_t i = 0; i < MIC_SAMPLES_PER_PACKET / 2; i++)
		{
			int32_t val24 = (data_in[4 * i + 0] << 8) + (data_in[4 * i + 1] >> 8);
			int32_t val32 = (val24 & 0x800000) ? (0xff000000 | val24) : val24;
#ifdef MIC_IS_16BIT
			int16_t v16 = val32 / 256;
			memcpy(dest2, &v16, sizeof(v16));
#else
			val32 *= 256;
			memcpy(dest2, &val32, sizeof(val32));
#endif
			dest2 += MULT;
		}

		USBD_AUDIO_Data_Transfer(data_out, MIC_SAMPLES_PER_PACKET / 2); // send the adjusted data to the host
	}
}

int audio_start(void)
{
	GPIOD->BSRR = 1 << 15;
	if(HAL_I2S_Receive_DMA(&hi2s2, (uint16_t *)_sampleBuffer, MIC_SAMPLES_PER_PACKET * 2) == HAL_OK) _running = true;
	return 0;
}

int audio_stop(void)
{
	GPIOD->BSRR = 1 << (15 + 16);
	if(HAL_I2S_DMAStop(&hi2s2) == HAL_OK) _running = false;
	return 0;
}

void HAL_I2S_RxHalfCpltCallback(I2S_HandleTypeDef *hi2s)
{
	sendData(_sampleBuffer, _sendBuffer);
}

void HAL_I2S_RxCpltCallback(I2S_HandleTypeDef *hi2s)
{
	sendData(&_sampleBuffer[MIC_SAMPLES_PER_PACKET * 2], &_sendBuffer[MIC_SAMPLES_PER_PACKET * MULT / 2]);
}

static uint8_t USBD_AUDIO_DataIn(USBD_HandleTypeDef *pdev, uint8_t epnum)
{
	uint16_t app;
	uint16_t IsocInWr_app = haudio.wr_ptr;
	uint16_t true_dim = haudio.buffer_length;
	uint16_t channels = 1;
	uint32_t length_usb_pck = haudio.paketDimension;
	haudio.timeout = 0;

	if(epnum == (AUDIO_IN_EP & 0x7F))
	{
		if(haudio.state == STATE_USB_IDLE)
		{
			haudio.state = STATE_USB_REQUESTS_STARTED;
			audio_start();
		}
		if(haudio.state == STATE_USB_BUFFER_WRITE_STARTED)
		{
			haudio.rd_ptr = haudio.rd_ptr % (true_dim);
			if(IsocInWr_app < haudio.rd_ptr)
			{
				app = ((true_dim)-haudio.rd_ptr) + IsocInWr_app;
			}
			else
			{
				app = IsocInWr_app - haudio.rd_ptr;
			}
			if(app >= (haudio.paketDimension * haudio.upper_treshold))
			{
				length_usb_pck += channels * MULT;
			}
			else if(app <= (haudio.paketDimension * haudio.lower_treshold))
			{
				length_usb_pck -= channels * MULT;
			}
			USBD_LL_Transmit(pdev, AUDIO_IN_EP, (uint8_t *)(&haudio.buffer[haudio.rd_ptr]), length_usb_pck);

			haudio.rd_ptr += length_usb_pck;

			if(app < haudio.buffer_length / 10)
			{
				audio_stop();
				haudio.state = STATE_USB_IDLE;
				haudio.timeout = 0;
				memset(haudio.buffer, 0, (haudio.buffer_length + haudio.dataAmount));
			}
		}
		else
		{
			USBD_LL_Transmit(pdev, AUDIO_IN_EP, IsocInBuffDummy, haudio.paketDimension);
		}
	}
	return USBD_OK;
}

static uint8_t USBD_AUDIO_EP0_RxReady(USBD_HandleTypeDef *pdev)
{
	if(haudio.control.cmd == AUDIO_REQ_SET_CUR)
	{
		if(haudio.control.unit == AUDIO_OUT_STREAMING_CTRL)
		{
			((USBD_AUDIO_ItfTypeDef *)pdev->pUserData[pdev->classId])->MuteCtl(haudio.control.data[0]);
			haudio.control.cmd = 0U;
			haudio.control.len = 0U;
		}
	}
	return USBD_OK;
}

static uint8_t USBD_AUDIO_EP0_TxReady(USBD_HandleTypeDef *pdev) { return USBD_OK; }
static uint8_t USBD_AUDIO_SOF(USBD_HandleTypeDef *pdev) { return USBD_OK; }
static uint8_t USBD_AUDIO_IsoINIncomplete(USBD_HandleTypeDef *pdev, uint8_t epnum) { return USBD_OK; }
static uint8_t USBD_AUDIO_IsoOutIncomplete(USBD_HandleTypeDef *pdev, uint8_t epnum) { return USBD_OK; }
static uint8_t USBD_AUDIO_DataOut(USBD_HandleTypeDef *pdev, uint8_t epnum) { return USBD_OK; }

static uint8_t *USBD_AUDIO_GetDeviceQualifierDesc(uint16_t *length)
{
	*length = (uint16_t)sizeof(USBD_AUDIO_DeviceQualifierDesc);
	return USBD_AUDIO_DeviceQualifierDesc;
}

uint8_t USBD_AUDIO_RegisterInterface(USBD_HandleTypeDef *pdev, USBD_AUDIO_ItfTypeDef *fops)
{
	if(fops == NULL) return USBD_FAIL;
	pdev->pUserData[pdev->classId] = fops;
	return USBD_OK;
}

USBD_ClassTypeDef USBD_AUDIO = {
	USBD_AUDIO_Init,
	USBD_AUDIO_DeInit,
	USBD_AUDIO_Setup,
	USBD_AUDIO_EP0_TxReady,
	USBD_AUDIO_EP0_RxReady,
	USBD_AUDIO_DataIn,
	USBD_AUDIO_DataOut,
	USBD_AUDIO_SOF,
	USBD_AUDIO_IsoINIncomplete,
	USBD_AUDIO_IsoOutIncomplete,
	USBD_AUDIO_GetCfgDesc,
	USBD_AUDIO_GetCfgDesc,
	USBD_AUDIO_GetCfgDesc,
	USBD_AUDIO_GetDeviceQualifierDesc,
};