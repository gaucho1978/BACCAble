/*
 * C1baccableFunctions.h
 *
 *  Created on: May 2, 2025
 *      Author: GauchoHP
 */

#ifndef INC_FUNCTIONS_C1BACCABLE_H_
	#define INC_FUNCTIONS_C1BACCABLE_H_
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
	void buildLineWithFormat(const char* template, float values[2], const uint8_t paramId[2], char* result);
	uint8_t removePatterns(char *str);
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
	uint8_t getNextVisibleParam(uint8_t curIndex);
	uint8_t getPreviousVisibleParam(uint8_t curIndex);
	void nativeMaxHoldUpdate(uint8_t paramId);
	void faultsStartEcuSession(uint8_t ecu); //readFaults ECM 10/10/2026
	void faultsEcuEnded(uint8_t failed); //readFaults ECM 10/10/2026
	void faultsAbsProcess(void); //readFaults ABS 10/10/2026
	void exhaustValvesToggle(void); //exhaust valves memory 11/10/2026
	void oilPressAlertReset(); //oil press alert 30/12/2026
	void oilPressAlertOnPressure(); //called at each 0x4B2 //oil press alert 30/12/2026
	uint8_t oilPressAlertIconNeeded(); //called at each 0x5AE //oil press alert 30/12/2026
	void fourWdSetDisabled(uint8_t disable); //4wd disabler R 30/12/2026
	void fourWdOnDNAmode(uint8_t mode); //4wd disabler R 30/12/2026
	void exhaustValvesOnDNAmode(uint8_t mode); //exhaust valves DR 11/10/2026
#endif /* INC_FUNCTIONS_C1BACCABLE_H_ */
