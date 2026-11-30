// USB and linker symbols the firmware references. No firmware header on purpose: only the names matter.
#include <stdint.h>
uint8_t hUsbDeviceFS[4096];
volatile uint8_t usbDisabledUntilReboot=0;
volatile uint8_t usbStormIrqCount=0;
uint32_t _end;
uint8_t CDC_Transmit_FS(uint8_t *b, uint16_t n){ (void)b;(void)n; return 0; }
void MX_USB_DEVICE_Init(void){}
uint8_t USBD_CDC_SetTxBuffer(void *d, uint8_t *b, uint32_t n){ return 0; }
uint8_t USBD_CDC_TransmitPacket(void *d){ return 0; }
uint8_t USBD_DeInit(void *d){ return 0; }
uint8_t USBD_LL_DeInit(void *d){ return 0; }
uint8_t USBD_LL_Stop(void *d){ return 0; }
void cdc_process(void){}
void usb_device_attach(void){}
void usb_device_detach(void){}
void usbdDescSelectCdcMode(uint8_t m){ (void)m; }
int HAL_PCD_DevDisconnect(void *h){ return 0; }
void _putchar(char c){ (void)c; }
