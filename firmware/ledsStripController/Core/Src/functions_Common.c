/*
 * functions_Common.c
 *
 *  Created on: May 2, 2025
 *      Author: GauchoHP
 */

#include "functions_Common.h"
#include "debug.h"

void floatToStr(char* str, float num, uint8_t precision, uint8_t maxLen) {

    uint8_t i = 0;

    // Gestione dei casi speciali NaN e Inf
    if (num != num) {  // NaN check
        memset(&str[0], ' ', maxLen-1); //pad with spaces
        str[maxLen - 1] = '\0';
        return;
    }
    if (num == (float)INFINITY) {
        if (maxLen > 3) {
            str[0] = 'I'; str[1] = 'n'; str[2] = 'f'; str[3] = '\0';
        }
        return;
    }
    if (num == (float)-INFINITY) {
        if (maxLen > 4) {
            str[0] = '-'; str[1] = 'I'; str[2] = 'n'; str[3] = 'f'; str[4] = '\0';
        }
        return;
    }

    // Calcolo del fattore di arrotondamento corretto
    float roundingFactor = 0.5f;
    for (uint8_t j = 0; j < precision; j++) {
        roundingFactor /= 10.0f;
    }
    if (num < 0) {
        num -= roundingFactor;  // Arrotondamento corretto per numeri negativi
    } else {
        num += roundingFactor;  // Arrotondamento per numeri positivi
    }

    // Gestione del segno
    if (num < 0) {
        if (i < maxLen - 1) {
            str[i++] = '-';
        }
        num = -num;
    }

    // Parte intera e parte decimale
    uint32_t intPart = (uint32_t)num;
    uint32_t scale = 1;
    for (uint8_t j = 0; j < precision; j++) {
        scale *= 10;
    }
    uint32_t decPart = (uint32_t)((num - intPart) * scale);

    // Conversione della parte intera
    uint8_t intStart = i;
    if (intPart == 0) {
        if (i < maxLen - 1) {
            str[i++] = '0';
        }
    } else {
        uint8_t count = 0;
        uint32_t tmp = intPart;
        while (tmp > 0) {
            tmp /= 10;
            count++;
        }
        for (uint8_t j = count; j > 0; j--) {
            if (i + j - 1 < maxLen - 1) { //the old test (i < maxLen - 1) let a number wider than the field write past the buffer
                str[i + j - 1] = (intPart % 10) + '0';
            }
            intPart /= 10;
        }
        i += count;
        if (i > maxLen - 1) i = maxLen - 1; //number wider than the field, keep the leading digits and stay inside the buffer
    }

    // Conversione della parte decimale
    uint8_t dotWritten = 0;
    if (precision > 0 && i < maxLen - 1) {
        str[i++] = '.';
        dotWritten = 1;
        for (uint8_t j = 0; j < precision; j++) {
            if (i < maxLen - 1) {
                decPart *= 10;
                str[i++] = (decPart / scale) + '0';
                decPart %= scale;
            }
        }
    }

    // Rimuovere zeri finali superflui
    if (dotWritten) { //was (precision > 0), which also ate the zeros of an integer part with no dot after it
        while (i > intStart && str[i - 1] == '0') {
            str[--i] = '\0';
        }
        if (i > intStart && str[i - 1] == '.') {
            str[--i] = '\0';
        }
    }

    // Aggiungere terminatore di stringa
    if (i < maxLen) {
    	memset(&str[i], ' ', maxLen-i-1); //pad with spaces
        str[maxLen - 1] = '\0'; //if instead we want to close the string without padding, we would just need str[i] = '\0' without memset.
    } else if (maxLen > 0) {
        str[maxLen - 1] = '\0';
    }
}



uint8_t calculateCRC(uint8_t* data, uint8_t arraySize) {
	uint8_t crc = 0xFF;
	if(arraySize>1){
		//calculate sae_j1850 CRC-8 of the array (excluded last element, that will be used to store the final CRC
		for (uint8_t i=0;i<arraySize-1;i++){
			crc ^= data[i];
			for (int i = 0; i < 8; ++i){
				crc = (crc & 0x80) ? (crc << 1) ^ 0x1D : crc << 1;
			}
		}
		return (crc ^ 0xFF); //return calculated checksum
	}
	return 0; //nothing to calculate
}


//System Clock Configuration
void SystemClock_Config(void){
  HAL_Init();
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK){
    Error_Handler(2000);
  }

  // configure CRS to stabilize HSI48
  //__HAL_RCC_CRS_CLK_ENABLE();
  //
  //RCC_CRSInitTypeDef crs = {0};
  //crs.Prescaler = RCC_CRS_SYNC_DIV1;
  //crs.Source = RCC_CRS_SYNC_SOURCE_USB;
  //crs.Polarity = RCC_CRS_SYNC_POLARITY_RISING;
  //crs.ReloadValue = __HAL_RCC_CRS_RELOADVALUE_CALCULATE(48000000, 1000);
  //crs.ErrorLimitValue = RCC_CRS_ERRORLIMIT_DEFAULT;
  //crs.HSI48CalibrationValue = 0x20;
  //HAL_RCCEx_CRSConfig(&crs);



  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK){
    Error_Handler(1500);
  }

  //the following part is used by usb, used by canable

  // Set USB clock source to HSI48 (48 MHz)
  RCC_PeriphCLKInitTypeDef PeriphClkInit= {0};
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_HSI48;

  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK){
	  Error_Handler(1000);
  }
  __HAL_RCC_GPIOA_CLK_ENABLE();

}


void Error_Handler(uint16_t halfPeriod){
	//onboardLed_red_on();
	//LOGS("System error\r\n");
	//__disable_irq();
	//NVIC_SystemReset();



	RCC->AHBENR |=RCC_AHBENR_GPIOAEN; //ensure clock is enabled on port gpioA


	uint8_t tmpBool01=0;
	while (1){

		//now toggle leds without using HAL, to be more resilient
		if(tmpBool01){
			GPIOA->BSRR= GPIO_PIN_0 <<16; //set PA0 low (red led)

		}else{
			GPIOA->BSRR= GPIO_PIN_0 ; //set PA0 high (red led)
		}

		tmpBool01=!tmpBool01;

		for (volatile uint32_t i = 0; i < (12500*halfPeriod) ; i++){ //12500cycles=1msec
			__asm("nop");
		}
	}
}

// Disable all interrupts
void system_irq_disable(void){
	__disable_irq();
	__DSB();
	__ISB();
}


// Enable all interrupts
void system_irq_enable(void){
        __enable_irq();
}

void system_hex32(char *out, uint32_t val){
	char *p = out + 8;
	*p-- = 0;
	while (p >= out) {
		uint8_t nybble = val & 0x0F;
		if (nybble < 10)
			*p = '0' + nybble;
		else
			*p = 'A' + nybble - 10;
		val >>= 4;
		p--;
	}
}

void saveToFilesystem(void){
	#ifdef ENABLE_USB_MASS_STORAGE

		FIL fil;
		UINT bw;
		FRESULT res;

		res = f_mount(&fs, "", 1);
		if (res == FR_OK){
			res = f_open(&fil, "hello.txt", FA_WRITE|FA_OPEN_ALWAYS);
			if (res == FR_OK) {
				f_write(&fil, "Hello, World!\r\n", 15, &bw);
				f_sync(&fil);
				f_close(&fil);
				onboardLed_blue_on();
			}


		}
		f_unmount("");

	#endif
}


void storage_init(void){

	#ifdef ENABLE_USB_MASS_STORAGE
		//FATFS fs;
		FIL fil;
		UINT bw;
		FRESULT res;
		BYTE work[FF_MIN_SS];

		res = f_mount(&fs, "", 1);
		if (res != FR_OK){
			//onboardLed_blue_on();
			MKFS_PARM opt = {.fmt = FM_FAT | FM_SFD, .n_fat = 1, .align = 0, .n_root = 32, .au_size = FF_MIN_SS};
			res = f_mkfs("", &opt, work, FF_MIN_SS);
			if (res == FR_OK){
				res = f_setlabel("BACCABLE "
					#ifdef ACT_AS_CANABLE
						"Sniffer"
					#elif defined(C1baccable)
						"C1"
					#elif defined(C2baccable)
						"C2"
					#elif defined(BHbaccable)
						"BH"
					#endif
				);
				res = f_open(&fil, "Version.txt", FA_CREATE_ALWAYS | FA_WRITE);

				if (res == FR_OK){
					onboardLed_blue_on();

					f_write(&fil, _FW_VERSION, strlen(_FW_VERSION), &bw);
					f_close(&fil);
				}else{
					onboardLed_red_on();
				}
			}

		}

		res = f_unmount("");

	#endif
}

//sniffer function 24/08/2026 - BEGIN
#if defined(C1baccable) || defined(C2baccable) || defined(BHbaccable)
//Writes one 16 byte frame into the ring buffer: the part shared by received, transmitted and debug frames.
//Called from the main loop only, never from an interrupt, and must stay short.
//SNIFFER_BUFFER_SIZE is a multiple of SNIFFER_FRAME_SIZE and snifferRingHead only ever advances
//by whole frames, so it stays frame aligned: a single frame never wraps past the end of the
//array, and the wrap mask only needs to be applied once, after the whole frame has been written.
//sniffer tx/debug 27/09/2026 - was the body of snifferPushFrame(), now shared: the bytes written for a received frame are unchanged
static void snifferPushRaw(uint8_t snifferFirstByte, uint32_t snifferWord, uint8_t *snifferPayload, uint8_t snifferPayloadLength){
	uint16_t snifferBase;
	uint32_t snifferTimeStamp;
	uint8_t  snifferByteIndex;

	//as soon as there is room for the marker plus one more frame, report the frames lost during the overflow
	if(snifferDroppedFrames>0 && snifferRingCount<=(SNIFFER_BUFFER_SIZE-(2*SNIFFER_FRAME_SIZE))){
		snifferBase=snifferRingHead;
		snifferTimeStamp=currentTime;
		snifferRingBuffer[snifferBase+0]=SNIFFER_OVERFLOW_MARKER;
		snifferRingBuffer[snifferBase+1]=(uint8_t)(snifferTimeStamp);
		snifferRingBuffer[snifferBase+2]=(uint8_t)(snifferTimeStamp>>8);
		snifferRingBuffer[snifferBase+3]=(uint8_t)(snifferTimeStamp>>16);
		snifferRingBuffer[snifferBase+4]=(uint8_t)(snifferDroppedFrames);
		snifferRingBuffer[snifferBase+5]=(uint8_t)(snifferDroppedFrames>>8);
		snifferRingBuffer[snifferBase+6]=0;
		snifferRingBuffer[snifferBase+7]=0;
		for(snifferByteIndex=8; snifferByteIndex<SNIFFER_FRAME_SIZE; snifferByteIndex++){
			snifferRingBuffer[snifferBase+snifferByteIndex]=0;
		}
		snifferRingHead=(snifferBase+SNIFFER_FRAME_SIZE)&SNIFFER_BUFFER_MASK;
		snifferRingCount+=SNIFFER_FRAME_SIZE;
		snifferDroppedFrames=0;
	}

	//no room left for a whole frame: count it as lost and give up, the marker will report it later
	if(snifferRingCount>(SNIFFER_BUFFER_SIZE-SNIFFER_FRAME_SIZE)){
		if(snifferDroppedFrames<0xFFFF) snifferDroppedFrames++;
		return;
	}

	snifferTimeStamp=currentTime;
	snifferBase=snifferRingHead;

	snifferRingBuffer[snifferBase+0]=snifferFirstByte;
	snifferRingBuffer[snifferBase+1]=(uint8_t)(snifferTimeStamp);
	snifferRingBuffer[snifferBase+2]=(uint8_t)(snifferTimeStamp>>8);
	snifferRingBuffer[snifferBase+3]=(uint8_t)(snifferTimeStamp>>16);
	snifferRingBuffer[snifferBase+4]=(uint8_t)(snifferWord);
	snifferRingBuffer[snifferBase+5]=(uint8_t)(snifferWord>>8);
	snifferRingBuffer[snifferBase+6]=(uint8_t)(snifferWord>>16);
	snifferRingBuffer[snifferBase+7]=(uint8_t)(snifferWord>>24);
	for(snifferByteIndex=0; snifferByteIndex<8; snifferByteIndex++){
		snifferRingBuffer[snifferBase+8+snifferByteIndex]=(snifferByteIndex<snifferPayloadLength)?snifferPayload[snifferByteIndex]:0; //zero padding above DLC
	}
	snifferRingHead=(snifferBase+SNIFFER_FRAME_SIZE)&SNIFFER_BUFFER_MASK;
	snifferRingCount+=SNIFFER_FRAME_SIZE;
}

//Frame received from the bus: first byte 0xA0|DLC. Called from the can rx path.
void snifferPushFrame(CAN_RxHeaderTypeDef *snifferRxHeader, uint8_t *snifferRxData){
	uint8_t snifferDlc=snifferRxHeader->DLC;
	if(snifferDlc>8) snifferDlc=8;
	snifferPushRaw(SNIFFER_START_NIBBLE|snifferDlc, (snifferRxHeader->IDE==CAN_ID_EXT)?snifferRxHeader->ExtId:snifferRxHeader->StdId, snifferRxData, snifferDlc);
}

//sniffer tx/debug 27/09/2026 - frame sent on the bus by baccable: first byte 0xB0|DLC, same layout as a received frame.
//Called by can_process() right after the frame has been handed to a tx mailbox, so the timestamp is the real
//transmission time and a frame dropped by a full tx queue never shows up as sent.
void snifferPushTxFrame(CAN_TxHeaderTypeDef *snifferTxHeader, uint8_t *snifferTxData){
	uint8_t snifferDlc=snifferTxHeader->DLC;
	if(snifferDlc>8) snifferDlc=8;
	snifferPushRaw(SNIFFER_TX_NIBBLE|snifferDlc, (snifferTxHeader->IDE==CAN_ID_EXT)?snifferTxHeader->ExtId:snifferTxHeader->StdId, snifferTxData, snifferDlc);
}

//sniffer tx/debug 27/09/2026 - debug frame, baccable internal elaboration: first byte 0xC0|number of valid values,
//byte 4..5 the code point id, byte 8..11 and 12..15 the two values. Use it through the SNIFFER_DEBUG macros only.
void snifferPushDebug(uint16_t snifferPointId, uint8_t snifferValuesCount, uint32_t snifferValue1, uint32_t snifferValue2){
	uint8_t snifferValues[8];
	snifferValues[0]=(uint8_t)(snifferValue1);
	snifferValues[1]=(uint8_t)(snifferValue1>>8);
	snifferValues[2]=(uint8_t)(snifferValue1>>16);
	snifferValues[3]=(uint8_t)(snifferValue1>>24);
	snifferValues[4]=(uint8_t)(snifferValue2);
	snifferValues[5]=(uint8_t)(snifferValue2>>8);
	snifferValues[6]=(uint8_t)(snifferValue2>>16);
	snifferValues[7]=(uint8_t)(snifferValue2>>24);
	snifferPushRaw(SNIFFER_DEBUG_NIBBLE|(snifferValuesCount&0x0F), snifferPointId, snifferValues, 8);
}

//Moves buffered bytes to usb. Never waits on the usb: if the endpoint is busy we retry on the next loop.
//sniffer tx/debug 04/10/2026 - throughput fix: one 64 byte packet per main loop iteration (the old
//CDC_Transmit_FS path, bounded by its 64 byte linear buffer) caps the stream at 4 frames per loop, far
//below what a busy bus delivers, and the ring then overflows (0xAF markers on the host). The usb device
//library splits a long IN transfer into 64 byte packets by itself inside the endpoint interrupt, so the
//ring is now handed to the endpoint directly, up to SNIFFER_USB_CHUNK contiguous bytes per transfer and
//with no copy at all. The bytes in flight stay in the ring (still counted in snifferRingCount, so
//snifferPushRaw can never overwrite them) and are released only once the endpoint reports the transfer
//complete, on the next call.
void snifferFlush(void){
	uint16_t snifferSendLength;
	uint16_t snifferContiguousBytes;
	USBD_CDC_HandleTypeDef *snifferCdc;

	if(snifferUsbInited==0) return;
	if(hUsbDeviceFS.pClassData==NULL) return; //usb not enumerated yet
	snifferCdc=(USBD_CDC_HandleTypeDef*)hUsbDeviceFS.pClassData;
	if(snifferCdc->TxState) return; //transfer still in flight: nothing to do yet

	//the previous transfer is complete: release its bytes from the ring
	if(snifferInflightBytes){
		snifferRingTail=(snifferRingTail+snifferInflightBytes)&SNIFFER_BUFFER_MASK;
		snifferRingCount-=snifferInflightBytes;
		snifferInflightBytes=0;
	}
	if(snifferRingCount==0) return;

	snifferSendLength=snifferRingCount;
	//a partial buffer is sent only after a while, so that on a busy bus we always send full 64 byte packets
	if(snifferSendLength<SNIFFER_USB_PACKET && (currentTime-snifferLastFlushTime)<SNIFFER_FLUSH_TIMEOUT_MS) return;
	if(snifferSendLength>SNIFFER_USB_CHUNK) snifferSendLength=SNIFFER_USB_CHUNK;
	//never read across the end of the ring: the remaining part goes out on the next flush
	snifferContiguousBytes=SNIFFER_BUFFER_SIZE-snifferRingTail;
	if(snifferSendLength>snifferContiguousBytes) snifferSendLength=snifferContiguousBytes;

	USBD_CDC_SetTxBuffer(&hUsbDeviceFS, &snifferRingBuffer[snifferRingTail], snifferSendLength);
	if(USBD_CDC_TransmitPacket(&hUsbDeviceFS)==USBD_OK){
		snifferInflightBytes=snifferSendLength;
		snifferLastFlushTime=currentTime;
	}
}

//Starts the function. Only ram is touched here, so this is safe to call from the uart interrupt as well:
//the usb bring up blocks for a few milliseconds and is deferred to snifferUsbStartIfRequested().
void snifferStart(void){
	snifferRingHead=0;
	snifferRingTail=0;
	snifferRingCount=0;
	snifferInflightBytes=0; //sniffer tx/debug 04/10/2026 - the usb is restarted below, nothing can still be in flight
	snifferDroppedFrames=0;
	snifferLastFlushTime=currentTime;
	#if defined(SNIFFER_HOST_TX)
		snifferHostReset(); //every session starts disarmed
	#endif
	snifferUsbStartRequested=1;
	snifferInUse=1;
	snifferActivationConfirmed=0;
	snifferActivationTime=currentTime; //starts the host detection window (SNIFFER_ACTIVATION_TIMEOUT_MS), checked by snifferCheckActivationTimeout()
}

//sniffer host tx - frames asked by the usb host, see sniffer_host_tx.h. C2 and BH only: C1 has no ram left
//for it and its usb port is shared with the ELM327 interpreter.
#if defined(SNIFFER_HOST_TX)
uint8_t snifferHostSendFrame(uint32_t id, uint8_t extended, uint8_t dlc, const uint8_t *data){
	CAN_TxHeaderTypeDef snifferHostHeader={0};
	uint8_t snifferHostData[8];
	uint8_t snifferHostIndex;
	if(extended){
		snifferHostHeader.IDE=CAN_ID_EXT;
		snifferHostHeader.ExtId=id;
	}else{
		snifferHostHeader.IDE=CAN_ID_STD;
		snifferHostHeader.StdId=id;
	}
	snifferHostHeader.RTR=CAN_RTR_DATA;
	snifferHostHeader.DLC=dlc;
	for(snifferHostIndex=0; snifferHostIndex<8; snifferHostIndex++) snifferHostData[snifferHostIndex]=data[snifferHostIndex];
	return (can_tx(&snifferHostHeader, snifferHostData)==HAL_OK); //sent by can_process(), which also copies it back to the host as a 0xB record
}

void snifferHostAck(uint16_t code, uint32_t value1, uint32_t value2){
	snifferPushDebug(code, 2, value1, value2);
}
#endif

//Fully powers usb down: releases the D+ pull-up, tears down the class and the low level driver, and (on
//C2/BH) tells C1 this board's usb is no longer configured. This blocks for up to ~260ms (HAL_Delay plus the
//teardown itself), so it must only ever be called from the main loop, never from an interrupt - both call
//sites below (snifferUsbShutdownIfRequested and snifferCheckActivationTimeout) already run from there.
static void snifferUsbShutdown(void){
	if(snifferUsbInited==0) return; //already down, or never was up
	if(hUsbDeviceFS.pData!=NULL){
		HAL_PCD_DevDisconnect((PCD_HandleTypeDef*)hUsbDeviceFS.pData); //release the D+ pull-up: nothing is left attached from the host's point of view
		HAL_Delay(250);
	}
	if(hUsbDeviceFS.pClassData!=NULL){
		USBD_DeInit(&hUsbDeviceFS);
	}else{
		USBD_LL_Stop(&hUsbDeviceFS);
		USBD_LL_DeInit(&hUsbDeviceFS);
	}
	snifferUsbInited=0; //usb is fully off: a later activation must bring it back up from scratch

	#if defined(C2baccable) || defined(BHbaccable)
		//usbConnectedToSlave is this board's OWN "my usb is connected" flag, set by usbd_storage_if.c: with the
		//usb now off there is no pen drive/sniffer session left on this board to protect from sleep. C1's own
		//instance of the same named variable means something entirely different (a slave told me its usb is
		//connected) and must never be guessed from here - only the C1usbConnectedFrom/DisconnectedFrom commands, received over
		//uart, are allowed to change it, hence the notification right below. //sniffer function 24/08/2026
		usbConnectedToSlave=0;
		//own command per sender, so C1 tracks the two slaves independently, see uart.c //sniffer function 24/08/2026
		#if defined(C2baccable)
			uint8_t tmpArrUsbDisc[2]={C1BusID,C1usbDisconnectedFromC2};
		#else
			uint8_t tmpArrUsbDisc[2]={C1BusID,C1usbDisconnectedFromBH};
		#endif
		addToUARTSendQueue(tmpArrUsbDisc, 2);
	#endif
}

//Safe to call from the uart interrupt: only ram is touched here, the actual usb shutdown (which blocks) is
//deferred to snifferUsbShutdownIfRequested(), called from the main loop only - mirroring how snifferStart()
//defers its own usb bring up to snifferUsbStartIfRequested().
void snifferStop(void){
	snifferInUse=0;
	snifferActivationConfirmed=0;
	snifferUsbShutdownRequested=1;
}

//Brings usb down if snifferStop() requested it. Called from the main loop only: snifferUsbShutdown() waits on
//HAL_Delay().
void snifferUsbShutdownIfRequested(void){
	if(snifferUsbShutdownRequested==0) return;
	snifferUsbShutdownRequested=0;
	snifferUsbShutdown();
}

//Called every main loop iteration while the function is on. snifferActivationTime is a rolling "last time we
//saw the host" timestamp, refreshed every time dev_state reads CONFIGURED: if it falls behind by more than
//SNIFFER_ACTIVATION_TIMEOUT_MS, usb is fully powered down and we go back to being a plain baccable. This
//covers both the initial activation (host never showed up at all) and a later disconnect (host was there and
//went away): this mcu has no vbus sensing, so a genuine unplug and a routine host side usb suspend are
//indistinguishable to the peripheral - both are just "no bus activity" - and a sustained absence is the best
//available signal for either. The saved preference on flash is left untouched: the next power up, wake up, or
//menu toggle will attempt activation again the same way.
void snifferCheckActivationTimeout(void){
	if(snifferInUse==0) return;
	if(hUsbDeviceFS.dev_state==USBD_STATE_CONFIGURED){
		if(snifferActivationConfirmed==0){
			snifferActivationConfirmed=1;
			#if defined(C2baccable) || defined(BHbaccable)
				//Tell C1 this board's usb session is genuinely alive, once, the first time it is confirmed.
				//Without this, C1 only knows about this board's usb from STORAGE_Init_FS() (usbd_storage_if.c),
				//a callback of the pen drive class: once the sniffer switches this board away from mass storage
				//to cdc, that class is gone for good and its notification can never fire again for this board.
				//Left unnotified, C1's own usbConnectedToSlave (see lowConsume.c) would depend only on C1's own
				//local sniffer session, which can legitimately time out on its own (nobody plugged into C1's
				//port) while this board's session is still genuinely in use - and C1 would put everyone to
				//sleep despite this board still being actively read by a host. //sniffer function 24/08/2026
				usbConnectedToSlave=1;
				//own command per sender, so C1 tracks the two slaves independently, see uart.c //sniffer function 24/08/2026
				#if defined(C2baccable)
					uint8_t tmpArrUsbConn[2]={C1BusID,C1usbConnectedFromC2};
				#else
					uint8_t tmpArrUsbConn[2]={C1BusID,C1usbConnectedFromBH};
				#endif
				addToUARTSendQueue(tmpArrUsbConn, 2);
			#endif
		}
		snifferActivationTime=currentTime;
		return;
	}
	if(currentTime-snifferActivationTime<SNIFFER_ACTIVATION_TIMEOUT_MS) return; //still within the grace window

	snifferInUse=0;
	snifferActivationConfirmed=0;
	snifferUsbShutdown(); //already running from the main loop here, safe to call directly
}

//Brings the usb up as cdc. Called from the main loop only: MX_USB_DEVICE_Init() waits on HAL_Delay().
void snifferUsbStartIfRequested(void){
	if(snifferUsbStartRequested==0) return;
	snifferUsbStartRequested=0;
	if(usbDisabledUntilReboot) return; //usb irq storm protection 22/11/2026 - usb switched off until the next reset: no teardown, no bring up
	if(snifferUsbInited) return; //already running as cdc, nothing to do until the next power cycle. this is a one shot bring up: no retry if the host never configures us.

	//Any usb stack already running must be torn down before we come back as cdc. This is driven by the actual
	//state of the stack, not by the build flavor: besides the pen drive on C2/BH, C1 too can already have the usb
	//up at boot (main.c does that whenever ACT_AS_CANABLE, DEBUG_MODE, ENABLE_USB_MASS_STORAGE or
	//ACT_AS_SCHIZZAFORTE_SERIAL_CONTROLLER is defined). Without this teardown MX_USB_DEVICE_Init() would
	//re-initialize on top of a live stack, and HAL_PCD_Init() would skip HAL_PCD_MspInit() because the pcd state
	//is not HAL_PCD_STATE_RESET, leaving the peripheral half re-initialized and the host with no clean re-attach.
	//pClass is NULL only when MX_USB_DEVICE_Init() was never called at all, and then there is nothing to tear down.
	if(hUsbDeviceFS.pClass!=NULL){
		//The teardown below (USBD_DeInit / USBD_LL_Stop+DeInit) resets and powers down the usb core, but never
		//clears BCDR_DPPU: the D+ pull-up stays asserted the whole time. From the host's point of view the device
		//never actually detaches, it just goes quiet and comes back later announcing a completely different class
		//(pen drive -> cdc) without ever having been unplugged. Most usb stacks, Android included, do not reliably
		//re-enumerate a class change that was never preceded by a real disconnect. So the pull-up is explicitly
		//released here and held low long enough for the host to notice the removal, before anything else runs.
		if(hUsbDeviceFS.pData!=NULL){
			HAL_PCD_DevDisconnect((PCD_HandleTypeDef*)hUsbDeviceFS.pData);
			HAL_Delay(250);
		}

		//pClassData is allocated by the class Init(), which only runs when the host sends SET_CONFIGURATION: with no
		//cable attached (or a cable that never enumerated us) it is still NULL. USBD_DeInit() would then call
		//pClass->DeInit() -> MSC_BOT_DeInit(), which dereferences pClassData without any NULL check and writes to it,
		//hitting address 0x00000008 (flash alias, not writable) and hard faulting. So the class teardown is done only
		//when the class was actually initialized, while the low level driver is torn down either way.
		//note: USBD_DeInit() already performs USBD_LL_Stop()+USBD_LL_DeInit() internally, so it is not called twice here.
		if(hUsbDeviceFS.pClassData!=NULL){
			USBD_DeInit(&hUsbDeviceFS);
		}else{
			USBD_LL_Stop(&hUsbDeviceFS);
			USBD_LL_DeInit(&hUsbDeviceFS);
		}
	}
	usbdDescSelectCdcMode(); //descriptors must answer as cdc before the host re-enumerates us
	MX_USB_DEVICE_Init();
	snifferUsbInited=1;
}
#endif
//sniffer function 24/08/2026 - END
