/*
 * processingMessage0x00000226.c
 *
 *  Created on: May 3, 2025
 *      Author: GauchoHP
 */

#include "processingMessage0x000000FC.h"

void processingMessage0x000000FC(){

	//message to dashboard containing rpm speed and not only
	#if (defined(C1baccable) || defined(C2baccable))
		if(rx_msg_header.DLC>=2){
			currentRpmSpeed=(rx_msg_data[0] *256 + (rx_msg_data[1] & ~0x3) )/4; //extract rpm speed
			//onboardLed_blue_on();
			#if defined(C1baccable)
				nativeMaxHoldUpdate(1); //power CV depends on RPM: update max hold at extraction
				warmupTimerUpdate(currentTime, currentRpmSpeed, oilTemperature); //warm-up timer
				idleSpread=idleSpreadUpdate(currentTime, currentRpmSpeed, currentSpeed_km_h==0); //idle page
			#endif
		}
	#endif
	#if defined(C2baccable)
		if(currentRpmSpeed< 400 ){
			if(ESCandTCinversion!=0) ESCandTCinversion=0;
			if(DynoModeEnabled!=0){
				SNIFFER_DEBUG1(0x2205, currentRpmSpeed); //dyno: engine off, dyno status cleared (no command sent to ABS) //dyno debug 04/10/2026
				DynoModeEnabled=0;
				//engine off: tell C1 that Dyno is no longer active. Without this, DynoModeEnabledOnMaster
				//stays stale (still 1) on C1, so after restart the "ENABLE DYNO" warning on the Front
				//Brake page is skipped and Front Brake Assist is entered directly instead.
				uint8_t tmpArrDynoOff[2]={C1BusID,C1cmdDynoNotActive};
				addToUARTSendQueue(tmpArrDynoOff, 2);
			}
			if(front_brake_forced!=0) front_brake_forced=255;
		}
		// @netzmark: used by PDC DISABLE code (pdcAutoDisable)
		// Reverse gear on C2 detection
		if(rx_msg_header.DLC >= 4) {
			//bitmask fix 28/08/2026 - was &&, the logical AND: it collapsed the 2 bit field to 0 or 1 and left the
			//upper bits of the shifted byte unmasked, so any of bits 2..7 being set read as "reverse engaged".
			reverseGearActive=(rx_msg_data[3]>>2) & 0b00000011; //0=not inserted, 1=rear gear engaged, 2=not used
		}
		// @netzmark - end
	#endif
	#if defined(C1baccable)
		if(currentRpmSpeed<400){
			startAndStopEnabled=1; //if motor off, re-enable start&stop logic
			requestToDisableStartAndStop=0; //re set request trigger

			if(_4wd_disabled>0){
				//disable 4dw function
				_4wd_disabled=0; //disable 4dw function
				//4wd label fix 15/11/2026 - was [main_dashboardPageIndex]: here we are not inside the menu switch, so that index is
				//the page currently on screen, not the 4WD one. Leaving 4WD disabled, scrolling to another entry and dropping
				//below 400 rpm (engine off, start&stop) wrote " En" into that entry (e.g. "Togg EnDYNO") and left "4WD Disabled" stale.
				dashboard_main_menu_array[8][4]=' '; //enabled (page 8 = "4WD  Enabled", see case 8 in processingMessage0x000002FA.c)
				dashboard_main_menu_array[8][5]='E';
				dashboard_main_menu_array[8][6]='n';
				commandsMenuEnabled=1;//enable menu commands
			}

			if(baccableDashboardMenuVisible==1){
				if(shutdownDashboardMenuRequestTime==0) shutdownDashboardMenuRequestTime=currentTime; //save time. we will shut it off after one minute
			}

			engineOnSinceMoreThan5seconds=0; //engine is off
		}else{
			shutdownDashboardMenuRequestTime=0;
			if(baccabledashboardMenuWasVisible==1){
				baccableDashboardMenuVisible=1; //show menu
				baccabledashboardMenuWasVisible=0; //avoid to return here
			}

			if(engineOnSinceMoreThan5seconds<500) engineOnSinceMoreThan5seconds++; //engine is rotating. increase it (this message arrives each 10msec, so if >500, 5 seconds has elapsed)
		}
	#endif

	//engine speed fail is on byte1 bit 1.
	//engine StopStart Status is on byte 1 bit 0 and byte 2 bit 7
	//engine Status is on byte 2 bit 6 and bit 5.
	//gas pedal position is on byte 2 from bit 4 to 0 and byte 3 from bit 7 to 5.
	//gas pedal position fail is on byte3 bit 4.
	//reverse gear is on byte3, bit 3 and 2 (value 1=inserted). on C2
	//alternator fail is on byte 3, bit1.
	//stopStart status is on byte3 bit 0 and byte4 bit7.
	//CC brake intervention request is on byte 4, bit5
	//bank deactivation status is on byte5, bit 7 and 6
	//CC brake intervention is on byte 5 from bit 5 to 0 and byte 6 from bit 7 to 4.

}
