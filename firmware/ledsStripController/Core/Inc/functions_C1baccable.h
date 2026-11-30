/*
 * C1baccableFunctions.h
 *
 *  Created on: May 2, 2025
 *      Author: GauchoHP
 */

#ifndef INC_FUNCTIONS_C1BACCABLE_H_
	#define INC_FUNCTIONS_C1BACCABLE_H_
	#include "page_order.h"
	#include "menu_nav.h"
#include "globalVariables.h"
	#include "functions_Common.h"

	void C1baccableInitCheck(void);

	//elm327 function 26/08/2026 - lifecycle of the ELM327 mode, mirroring the sniffer one (see functions_C1baccable.c)
	void elm327Start(void);
	void elm327Stop(void);
	void elm327UsbStartIfRequested(void);
	void elm327CheckActivationTimeout(void);
	void setSchizzaforteMap(uint8_t map);
	void jingleStart(uint8_t blips); //jingle 28/11/2026
	void C1baccablePeriodicCheck(void);
	uint8_t mapCommandNotApplied(void);

	void sendMainDashboardPageToSlaveBaccable(void);
	void sendSetupDashboardPageToSlaveBaccable(void);
	void sendParamsSetupDashboardPageToSlaveBaccable(void);
	void sendDashboardPageToSlaveBaccable(void);
	float getNativeParam(uint8_t paramId);
	void buildLineWithFormat(const char* template, float values[PAGE_VALUES_MAX], const uint8_t paramId[PAGE_VALUES_MAX], char* result);
	uint8_t removePatterns(char *str);
	uint8_t udsPageBusy(void);
	uint8_t mainMenuMove(uint8_t row, int8_t delta);
	uint8_t setupMenuMove(uint8_t row, int8_t delta);
	uint8_t jumpShownPage(uint8_t cur, int8_t dir);
	uint8_t paramsMenuJump(uint8_t pos, int8_t dir);
	uint8_t menuConfirm(uint8_t row);
	uint8_t setupMenuDirty(void);
	void setupMenuReload(void);
	void menuTitleClear(void);
	//with 24 characters the senders that fill only the first 18 would leave the end of the previous line
	#if DASHBOARD_MESSAGE_MAX_LENGTH>18
		#define UART_TX_CLEAR_TAIL() memset(&uartTxMsg[19],' ',DASHBOARD_MESSAGE_MAX_LENGTH-18)
	#else
		#define UART_TX_CLEAR_TAIL()
	#endif
	uint32_t getFreeRAM(void);
	void clearDashboardBaccableMenu(void);
	float scaleVolume(uint8_t vol);
	uint8_t saveOnflash(void);
	uint8_t resetStatisticsOnFlash();
	uint8_t saveStatisticsOnFlash(void);
	uint8_t saveShownParamsOnflash(void);
	void compress_to_uint16(const uint8_t *input, size_t input_len, uint16_t *output);
	void decompress_from_uint16(const uint16_t *input, size_t input_len, uint8_t *output, size_t output_len);
	void readShownParamsFromFlash(void);
	uint16_t readFromFlash(uint8_t paramId);
	float readStatisticsFromFlash(uint8_t paramId);
	uint8_t getParamIndexFromReqId(uint32_t searchedReqId);
	void rebuildPageOrder(void);
	uint8_t stepShownPage(uint8_t cur, int8_t delta);
	uint8_t paramsSetupPage(uint8_t pos);
	void resetPageValues(void);
	void udsReplyReceived(void);
	void nativeMaxHoldUpdate(uint8_t paramId);
	float applyHold(uint8_t sel, float value); //hold mode
	void warningsAndPagesPeriodic(void);
	void dnaPageMenuText(uint8_t *row); //page by drive style
	void dnaPageBindToggle(void); //page by drive style
	void faultsStartEcuSession(uint8_t ecu); //readFaults ECM 10/10/2026
	void faultsEcuEnded(uint8_t failed); //readFaults ECM 10/10/2026
	void giuliaWatchPeriodic(void); //ECM watch
	void giuliaWatchOnEcmFrame(void); //ECM watch
	void faultsAbsProcess(void); //readFaults ABS 10/10/2026
	void exhaustValvesToggle(void); //exhaust valves memory 11/10/2026
	void exhaustValvesOnDNAmode(uint8_t mode); //exhaust valves DR 11/10/2026
#endif /* INC_FUNCTIONS_C1BACCABLE_H_ */
