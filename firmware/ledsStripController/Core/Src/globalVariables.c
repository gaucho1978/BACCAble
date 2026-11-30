/*
 * globalVariables.c
 *
 *  Created on: Apr 27, 2025
 *      Author: GauchoHP
 */
#include "globalVariables.h"


const char *FW_VERSION=_FW_VERSION;

// force print
#pragma message ("FW_VERSION: " _FW_VERSION)

#if defined(UCAN_BOARD_LED_INVERSION)
	const uint8_t led_light_on_bit=1;
#else
	const uint8_t led_light_on_bit=0;
#endif



#if defined(C1baccable) || defined (ACT_AS_SCHIZZAFORTE_SERIAL_CONTROLLER)
	UART_HandleTypeDef huart1; // this is the serial line toward schizzaforte
	uint8_t currentSchizzaforteMap='-';
	int8_t pedal_map_power=0; //pedal map amplification, between -10 and +10
	uint8_t pedal_map_power_adapted=0; //adaptation depending on current map
	uint32_t last_queued_serial_to_schizzaForte_msg_time=TIMING__ALL___SERIAL_IGNORE_WINDOW_MS;
	//jingle rhythm 28/11/2026 - BEGIN: rhythms of the JINGLE function of the MAIN SETUP MENU (tunable defines in globalVariables.h).
	//Each beat: accelerator at JINGLE_ACCELERATOR_LEVEL at startMs, back to 0% after durationMs. "pa"=short beat, "pam"=long beat.
	uint8_t playMotorJingle=0; //1=jingle playing, 0=not playing
	uint8_t jingleBlipsPlaying=0; //jingle being played: 1 to 5
	uint8_t jingleBeatIndex=0; //beat being played
	uint8_t jingleBeatOn=0; //1=accelerator level sent for the current beat, waiting to send 0%
	uint32_t jingleStartTime=0; //moment the jingle started
	uint32_t jingleLastMsgTime=0; //moment the last jingle message was queued
	uint8_t function_jingle_enabled=0; //JINGLE of the MAIN SETUP MENU: 0=off, 1 to 5=selected jingle. saved on flash (slot 34)
	#define PA(eighth)	{(eighth)*JINGLE_EIGHTH_MS, JINGLE_PA_MS,  JINGLE_ACCELERATOR_LEVEL} //short beat starting at the given eighth
	#define PAM(eighth)	{(eighth)*JINGLE_EIGHTH_MS, JINGLE_PAM_MS, JINGLE_ACCELERATOR_LEVEL} //long beat starting at the given eighth
	const uint8_t jingleBeatsCount[JINGLE_MAX_BLIPS]={1,2,3,4,5};
	const jingleBeat_t jingleBeats[JINGLE_MAX_BLIPS][JINGLE_MAX_BEATS]={
		{PAM(0),},								//1: pam
		{PA(0),  PA(1),},						//2: papa
		{PA(0),  PA(1),  PA(2),},				//3: papapa
		{PAM(0), PA(2),  PA(3),  PA(4),},		//4: pam papapa
		{PAM(0), PAM(2), PA(4),  PA(5), PA(6),},	//5: pam pam papapa
	};
	#undef PA
	#undef PAM
	//jingle rhythm 28/11/2026 - END

	float chronometerElapsedTime_0_100_km_h=60; //stores time statistic in seconds
	float chronometerElapsedTime_100_200_km_h=60; //stores time statistic in seconds
	uint8_t statistics_0_100_started=0; //stores id the statistic timer has started
	uint8_t statistics_100_200_started=0; //stores id the statistic timer has started

	uint8_t printStopTheCar=0; //if =2 prints a message to screen for one second
	uint8_t printEnableDyno=0; //print the message "ENABLE DYNO" on the dashboard

	uint32_t shutdownDashboardMenuRequestTime=0; //used to shutdown display after one minute from motor off event

	uint8_t checkbox_symbols[2] = {0x4F, 0xD8}; // O (0x4F= not selected), Ø (0xD8= selected)

	//ACC_VIRTUAL_PAD
	uint8_t function_acc_virtual_pad_enabled=0; //default disabled. saved in flash
	//function Virtual ACC Pad
	CAN_TxHeaderTypeDef ACC_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x2FA, .DLC=3};
	uint8_t ACC_msg_data[3];
	uint8_t newWheelPressedButtonID=0x10; //button released
	uint8_t ACC_WAS_ENGAGED_WHEN_RES_WAS_PRESSED=0;

	//IMMOBILIZER_ENABLED
	uint8_t immobilizerEnabled=1; //parameter stored in ram, so that we can change it dinamically
	uint8_t panicAlarmActivated=0; //indicates if the panic alarm was activated during last... 10 minutes (ToBeVerified)
	//the following 2 arrays declares: RFHUB reset (first message) and panic alarm messages definition (the others)
	CAN_TxHeaderTypeDef panicAlarmStartMsgHeader[5]={
			{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DAC7F1, .DLC=3},
			{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x1E340041, .DLC=4},
			{.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x1EF, .DLC=8},
			{.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x1EF, .DLC=8},
	};

	uint8_t panicAlarmStartMsgData[5][8]={
			{0x02,0x11,0x01,0x00,},
			{0x88,0x20,0x15,0x00,},
			{0x42,0x02,0xE2,0x00,0x00,0x00,0x01,0x56},
			{0x00,0x00,0xE2,0x00,0x00,0x00,0x00,0x00},
	};

	CAN_TxHeaderTypeDef dashboardBlinkMsgHeader={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x545, .DLC=8};
	uint8_t dashboardBlinkMsgData[8]= {0x88, 0x20, 0xC3, 0x24, 0x00, 0x14, 0x30, 0x00};
	uint32_t last_sent_dashboard_blink_msg_time=0;
	uint8_t floodTheBus=0;
	uint32_t floodTheBusStartTime=0;
	uint32_t floodTheBusLastTimeSent=0;
	uint8_t executeDashboardBlinks=0; //executes the number of defined blinks, one each second.
	uint16_t engineOnSinceMoreThan5seconds=0; //if>=500 means engine is on since at least 5 seconds (for RFHUB too)


	//SMART_DISABLE_START_STOP
	//DISABLE_START_STOP
	uint8_t function_smart_disable_start_stop_enabled=1; //added to manage the function from the setup menu on the dashboard
	CAN_TxHeaderTypeDef disableStartAndStopMsgHeader={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x4B1, .DLC=8};
	uint8_t disableStartAndStopMsgData[8]= {0x04, 0x00, 0x00, 0x10, 0xA0, 0x08, 0x08, 0x00}; //byte 5 shall be set to 0x08
	uint8_t startAndStopEnabled=1; //this is the status of my internal logic. If=0 the function goes to sleep up to next reboot
	uint8_t startAndstopCarStatus=1; //this is the status of Start&stop received by the car. 1=enabled in car (this is the default status in giulias).
	uint32_t lastTimeStartAndstopDisablerButtonPressed=0;
	uint8_t requestToDisableStartAndStop=0; //if set to 1 sends message simulating s&s button press

	//

	uint8_t main_dashboardPageIndex=0;
	uint8_t dashboard_menu_indent_level=0;
	gw_state gw; //ECM watch
	uint8_t gwRunning=0; //1 while the engine runs and the watch state is valid
	uint8_t giuliaWatchMode=0; //flash slot 38: 0=off (default), 1=all, 2=temperatures, 3=faults
	uint8_t giuliaColdMode=0; //flash slot 39: 0=75 C (default), 1=70, 2=80, 3=off
	float fuelFlowLh=NAN; //last DID 1942 value, smoothed
	uint32_t fuelFlowTime=0;
	uint8_t settingsSaveRequested=0; //a page erase stalls the cpu: it waits for the engine to stop
	uint8_t maxHold_enabled=0; // 0=Hold OFF, 1=Max Hold, 2=Min Hold (RAM only, resets on power cycle)
	uint8_t warnMode=0; //0=warnings off, 1=text, 2=text and chime. saved on flash (slot 40)
	uint8_t screenRefreshMode=0; //0=250ms, 1=200ms, 2=350ms, 3=500ms (the period before the change). saved on flash (slot 41)
	uint8_t idleSpread=0xFF; //+- rpm at idle over 2 s, 0xFF = no value
	float overtakeTime=0; //last time from 80 to 120 km/h, s
	uint8_t fourWdNoteMode=0; //>>4WD DISABLED<< note: 0=1 s every 60 s, 1=every 5 s, 2=only when the drive is switched off. slot 42
	uint16_t dnaPagesND=0; //page bound to Natural (low byte) and Dynamic (high byte), page+1, 0=none. slot 35
	uint16_t dnaPagesAR=0; //same for All weather (low byte) and Race (high byte). slot 36
	uint8_t autoScrollMode=0; //0=off, 1=3 s, 2=5 s, 3=10 s. slot 37
	uint32_t oil4B2LastTime=0; //when 0x4B2 was last received
	uint8_t dashboard_main_menu_array_len=21; //jingle 28/11/2026 - PLAY JINGLE added
	uint8_t dashboard_main_menu_array[21][DASHBOARD_MESSAGE_MAX_LENGTH]={
			{},
			{'S','h','o','w',' ','P','a','r','a','m','e','t','e','r','s',' ',' ',' '},
			{'R','e','a','d',' ','F','a','u','l','t','s',' ',' ',' ',' ',' ',' ',' '},
			{'C','l','e','a','r',' ','F','a','u','l','t','s',' ',' ',' ',' ',' ',' '},
			{'I','m','m','o','b','i','l','i','z','e','r',' ',' ','O','N',' ',' ',' '},
			{'T','o','g','g','l','e',' ','D','Y','N','O',' ',' ',' ',' ',' ',' ',' '},
			{'T','o','g','g','l','e',' ','E','S','C','/','T','C',' ',' ',' ',' ',' '},
			{'F','r','o','n','t',' ','B','r','a','k','e',' ','N','o','r','m','a','l'},
			{'4','W','D',' ',' ','E','n','a','b','l','e','d',' ',' ',' ',' ',' ',' '},
			{'M','a','i','n',' ','S','e','t','u','p',' ','M','e','n','u',' ',' ',' '},
			{'P','a','r','a','m','s',' ','S','e','t','u','p',' ','M','e','n','u',' '},
			{'E','n','a','b','l','e',' ','H','A','S',' ',' ',' ',' ',' ',' ',' ',' '},
			{'T','o','g','g','l','e',' ','E','x','h','a','u','s','t',' ',' ',' ',' '}, //exhaust valves DR 11/10/2026 - was "Toggle QV Valve"
			{'S','a','v','e',' ','L','o','g',' ','t','o',' ','F','i','l','e',' ',' '},
			{'R','e','s','e','t',' ','S','t','a','t','i','s','t','i','c','s',' ',' '},
		{'H','o','l','d',' ','M','o','d','e',' ','O','F','F',' ',' ',' ',' ',' '}, //was "Max Hold OFF"
		{'P','l','a','y',' ','J','i','n','g','l','e',' ',' ',' ',' ',' ',' ',' '}, //jingle 28/11/2026 - shown only when Jingle is selected
		{'A','u','t','o',' ','S','c','r','o','l','l',' ','O','F','F',' ',' ',' '}, //row 17
			{'E','C','M',' ','D','T','C',' ','-','-','-',' ','N','E','W',' ','-','-'}, //row 18: press = acknowledge
			{'C','o','l','d',' ','A','l','a','r','m',' ','7','5',' ',' ',' ',' ',' '}, //row 19: press = next limit
		{'D','N','A',' ','N',':',' ','n','o','t',' ','b','o','u','n','d',' ',' '}, //row 20

	};
	uint8_t setup_dashboardPageIndex=0;
	uint8_t total_pages_in_setup_dashboard_menu=39; //elm327 function 26/08/2026 - was 30, ELM327 entry added //DNA memory 18/10/2026 - was 31 //jingle 28/11/2026 - was 32 //ECM Watch, Warnings - was 33
	uint8_t dashboard_setup_menu_array[39][DASHBOARD_MESSAGE_MAX_LENGTH]={ //elm327 function 26/08/2026 - was [30], the array was full //DNA memory 18/10/2026 - was [31] //jingle 28/11/2026 - was [32] //ECM Watch, Warnings - was [33]
			{'S','A','V','E','&','E','X','I','T',' ',' ',' ',' ',' ',' ',' ',' ',' '},
			{'O',' ',' ','S','t','a','r','t','&','S','t','o','p',' ',' ',' ',' ',' '},
			{'L','a','u','n','c','h','T','o','r','q','u','e',' ','1','0','0','N','m'},
			{'O',' ',' ','L','e','d',' ','C','o','n','t','r','o','l','l','e','r',' '},
			{'O',' ',' ','S','h','i','f','t',' ','I','n','d','i','c','a','t','o','r'},
			{'S','h','i','f','t',' ','R','P','M',' ','3','0','0','0',' ',' ',' ',' '},
			{'O',' ',' ','M','y','2','3',' ','I','P','C',' ',' ',' ',' ',' ',' ',' '},
			{'O',' ',' ','R','e','g','e','n','.',' ','A','l','e','r','t',' ',' ',' '},
			{0xD8,' ',' ','S','e','a','t','b','e','l','t',' ','A','l','a','r','m',' '},
			{'O',' ',' ','R','o','u','t','e',' ','M','e','s','s','a','g','e','s',' '},
			{'O',' ',' ','E','S','C','/','T','C',' ','C','u','s','t','o','m','.',' '},
			{'O',' ',' ','D','y','n','o',' ',' ',' ',' ',' ',' ',' ',' ',' ',' ',' '},
			{'O',' ',' ','A','C','C',' ','V','i','r','t','u','a','l',' ','P','a','d'},
			{'O',' ',' ','B','r','a','k','e','s',' ','O','v','e','r','r','i','d','e'},
			{'O',' ',' ','4','W','D',' ','D','i','s','a','b','l','e','r',' ',' ',' '},
			{'O',' ',' ','C','l','e','a','r',' ','F','a','u','l','t','s',' ',' ',' '},
			{'O',' ',' ','R','e','a','d',' ',' ','F','a','u','l','t','s',' ',' ',' '},
			{'O',' ',' ','R','e','m','o','t','e',' ','S','t','a','r','t',' ',' ',' '},
			{0xD8,' ',' ','D','i','e','s','e','l',' ',' ',' ','P','a','r','a','m','s'},
			{'O',' ',' ','O','d','o','m','e','t','e','r',' ','B','l','i','n','k',' '},
			{'O',' ',' ','P','e','d','a','l',' ','B','o','o','s','t','e','r',' ',' '},
			{'P','e','d','a','l',' ','P','o','w','e','r',':',' ','0',' ',' ',' ',' '},
			{'O',' ',' ','P','a','r','k',' ','M','i','r','r','o','r',' ',' ',' ',' '},
			{'O',' ',' ','A','C','C',' ','A','u','t','o','s','t','a','r','t',' ',' '},
			{'O',' ',' ','C','l','o','s','e',' ','W','i','n','d','o','w','s',' ',' ',},
			{'O',' ',' ','O','p','e','n',' ',' ','W','i','n','d','o','w','s',' ',' ',},
			{'O',' ',' ','H','A','S',' ','V','i','r','t','u','a','l',' ','P','a','d',},
			{'O',' ',' ','E','x','h','a','u','s','t',' ','F','l','a','p',' ',' ',' ',}, //exhaust valves DR 11/10/2026 - was "QV Exhaust Flap"; " DR" at the end with value 2
			{'O',' ',' ','F','r','o','n','t',' ','P','a','r','k',' ','M','u','t','e',},
			{'O',' ',' ','S','N','I','F','F','E','R',' ',' ',' ',' ',' ',' ',' ',' ',}, //sniffer function 24/08/2026
			{'O',' ',' ','E','L','M','3','2','7',' ',' ',' ',' ',' ',' ',' ',' ',' ',}, //elm327 function 26/08/2026 - last free slot of the array
			{'O',' ',' ','D','N','A',' ','M','e','m','o','r','y',' ',' ',' ',' ',' ',}, //DNA memory 18/10/2026
			{'O',' ',' ','J','i','n','g','l','e',' ',' ',' ',' ',' ',' ',' ',' ',' ',}, //jingle 28/11/2026 - "Jingle n Blip" when selected
			{'E','C','M',' ','W','a','t','c','h',':',' ','O','F','F',' ',' ',' ',' '}, //index 33
			{'O',' ',' ','W','a','r','n','i','n','g','s',' ',' ',' ',' ',' ',' ',' '}, //index 34
			{'S','c','r','e','e','n',' ','R','a','t','e',' ','2','5','0','m','s',' '}, //index 35
			{'4','W','D',' ','N','o','t','e',' ','6','0','s',' ',' ',' ',' ',' ',' '}, //index 36
			{'E','X','I','T',' ','N','O',' ','S','A','V','E',' ',' ',' ',' ',' ',' '}, //index 37
			{'C','o','l','d',' ','A','l','a','r','m',' ','7','5',' ',' ',' ',' ',' '}, //index 38

		};

	uint8_t function_is_diesel_enabled=1; //stored in flash. defines if we use gasoline (0) or diesel (1) params


	CAN_TxHeaderTypeDef uds_parameter_request_msg_header={.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA10F1, .DLC=3};
	uint8_t baccableDashboardMenuVisible=0;
	uint8_t baccabledashboardMenuWasVisible=0; //tells us if menu was previously disabled (and then when motor will turn we want to show it again
	uint8_t oilPressure; 		//oil pressure without scaling (this value shall be multiplied by xx to obtain value in bar).
	uint8_t oilLevel;			//oil level from 0 to 14.
	uint8_t oilTemperature; 	//oil temperature in celsious degrees (to correct by offset)
	uint8_t waterTemperature; 	//water temperature in celsius degrees (to correct by offset)
	int16_t torque; 			//torque
	uint8_t batteryStateOfCharge=0; //battery charge %
	uint16_t batteryCurrent; 		//battery current (to be converted in Amps)
	uint8_t transmissionTemperature;
	uint8_t uds_parameter_request_msg_data[8];
	uint8_t dashboardPageIndex=0; //to send message index - it changes when you press cruise control buttons
	uint32_t last_sent_uds_parameter_request_Time=0; //stores last time we send a uds parameter request

	uint8_t dieselEngineRegenerationMode=0; //0=None, 1=DPF_REGEN_LO, 2=DPF_REGEN_HI, 3=NSC_DE_NOX_REGEN, 4=NSC_DE_SOX_REGEN, 5=SCR_HEATUP_STRATEGY

	//
	uint8_t cruiseControlDisabled=1;
	//uint8_t ACC_Disabled=1;
	//uint8_t ACC_engaged=0;
	uint8_t ACC_status=0; 	//Legend: 0=Off, 1=Enabled, 2=Engaged, 3=EngagedBrakeOnly, 4=EngagedOverride, 5=Cancel, 6=SuggestionEngaged, 7=SuggestionOverride
							//note: 5 is fired when acc is engaged and you press brake, so acc becomes not engaged
							//note: 4 and 7 are fired when acc is engaged and you press accelerator

	uint8_t wheelPressedButtonID=0x10; //0x10= released, 0x20=strong speed decrease, 0x18=speed decrease, 0x00=strong speed increase, 0x08=speed increase, 0x90=RES, CC on/off=0x12
	uint8_t  lastPressedWheelButton=0xff; //default value, means no button pressed on the wheel
	uint32_t lastPressedWheelButtonTime=0;//stores the last time a wheel button was pressed, in msec from boot
	uint32_t lastPressedWheelButtonDuration=0x00; //default value
	uint32_t lastPressedSpeedUpWheelButtonDuration=0x00; //default value

	//ROUTE_MSG
	uint8_t function_route_msg_enabled=0; //default disabled . stored in flash
	uint8_t routeStdIdMsg=0xff;
	uint8_t routeOffset=0;
	uint32_t routeMsgId=0;
	CAN_TxHeaderTypeDef routeMsgHeader={.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DAF1BA, .DLC=8};
	uint8_t routeMsgData[8]= {0x07, 0x62, 0x01, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE};

	//REMOTE_START_ENABLED
	uint8_t function_remote_start_Enabled=0; //default disabled . stored in flash
	uint8_t engineRemoteStartRequest=0;
	CAN_TxHeaderTypeDef REMOTE_START_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x1EF, .DLC=8};
	uint8_t REMOTE_START_msg_data[8]={0x42,0x04,0x96,0,};
	uint8_t pressStartButton=0;
	CAN_TxHeaderTypeDef BODY4_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x384, .DLC=8};


	//READ_FAULTS_ENABLED
	uint8_t function_read_faults_enabled=1;

	//_4WD_DISABLER_ENABLED
	uint8_t function_4wd_disabler_enabled=1; //default enabled . stored in flash
	CAN_TxHeaderTypeDef driveTrainControlModuleResetMsgHeader[4]={{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA1AF1, .DLC=3},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA1AF1, .DLC=7},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA1AF1, .DLC=3},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA1AF1, .DLC=3}};
	uint8_t driveTrainControlModuleResetMsgData[4][8]= {{0x02, 0x11, 0x01,},{0x06, 0x2F, 0x2A, 0xAA, 0x03, 0x00, 0x00,},{0x02, 0x3E, 0x80,},{0x02, 0x10, 0x03,}}; //from last to first we have: diag session, tester present, IO Control - Short Term Adjustment(set front torque to 0), reset ECU. note: 0064 dovrebbe impostare il 4x4 attivo
	uint32_t last_sent_drive_train_msg_time=0;

	//IPC_MY23_IS_INSTALLED
	uint8_t function_ipc_my23_is_installed=1;

	//REGENERATION_ALERT_ENABLED
	uint8_t function_regeneration_alert_enabled=0;
	uint8_t regenerationInProgress=0;
	//uint8_t STATUS_ECM_msg_data[8];
	//CAN_TxHeaderTypeDef STATUS_ECM_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x5AE, .DLC=8};
	uint8_t loopsFromRegenerationEnded=0;

	//SHIFT_INDICATOR_ENABLED
	uint8_t function_shift_indicator_enabled=0; //saved in flash.
	CAN_TxHeaderTypeDef shift_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x2ED, .DLC=8};
	uint8_t shift_msg_data[8];

	#if defined(SHIFT_THRESHOLD)
		uint16_t shift_threshold=SHIFT_THRESHOLD;
	#else
		uint16_t shift_threshold=1500;
	#endif

	//LED_STRIP_CONTROLLER_ENABLED
	uint8_t function_led_strip_controller_enabled=0; //defines is not enough, by default leds are disabled.stored in ram
	float scaledVolume;
	uint8_t scaledColorSet;
	uint32_t timeSinceLastReceivedAcceleratorMessage=0;
	uint8_t ledsStripIsOn=0; //indicates if leds strip is on

	//DYNO_MODE_MASTER
	uint8_t function_dyno_mode_master_enabled=1; //stored in flash


	//FRONT_BRAKE_FORCER_MASTER
	uint8_t function_front_brake_forcer_master=1; //stored in flash

	#if defined(LAUNCH_ASSIST_THRESHOLD)
		uint16_t launch_torque_threshold=LAUNCH_ASSIST_THRESHOLD;
	#else
		uint16_t launch_torque_threshold=100;
	#endif


	//SEAT BELT DISABLE messages and function
	// diag session request 	0x02,0x10,0x03
	// diag session reply 		0x06,0x50,0x03,0x00,0x32,0x01,0xF4
	// disable seatbelt			0x05,0x2F,0x55,0xA0,0x03,0x00
	// en/dis seatbelt	reply	0x04,0x6F,0x55,0xA0,0x03
	// enable seatbelt			0x05,0x2F,0x55,0xA0,0x03,0x01
	uint8_t function_seatbelt_alarm_enabled=0;
	uint8_t seatbeltAlarmDisabled=0xff;  //FF unknown, 0x10 sent diag session....
	uint32_t seatbeltAlarmStatusRequestTime=0;
	// Values associated to the variable seatbeltAlarmDisabled:
	// ff=undefined,
	// fe=status in Aquisition,
	// 0=seatbeltAlarmEnabled,
	// 1=seatBeltAlarmDisabled,
	// 0x10=request to disable SeatBelt alarm in progress(open diag session was sent),
	// 0x11=request to disable SeatBelt alarm in progress(write param was sent),

	// 0x20=request to enable Seatbelt Alarm in progress(open diag session was sent)
	// 0x21=request to enable Seatbelt Alarm in progress(write param was sent)


	CAN_TxHeaderTypeDef seatBeltMsgHeader[2]={{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA60F1, .DLC=6},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA60F1, .DLC=3}};
	uint8_t seatbeltMsgData[2][8]= {{0x05,0x2F,0x55,0xA0,0x03,0x00,},{0x02, 0x10, 0x03,}}; //from last to first we have: diag session, short term adjustment

	//DISABLE_ODOMETER_BLINK
	uint8_t function_disable_odometer_blink=0;

	uint8_t instructSlaveBoardsTriggerEnabled=0; //variable to send messages to C2 and BH chips, after a wakeup event

	//ACC Autostart
	uint8_t function_acc_autostart=0;
	uint32_t lastSentAutostartMsg=0;
	uint8_t AutostartMsgCounter=0;
	uint8_t brakeIntervention_ACC_ESC_ASR=0; //tells if brake is pressed

	//CLOSE_WINDOWS
	uint8_t function_close_windows_with_door_lock=0; //0=disabled, 1=close windows1, 2=close windows2
	uint8_t closeWindowsRequest=0;  //0=disabled, 1=close windows, 2=windows ajar
	uint32_t doorCloseTime=0;
	uint8_t doorLocksRequestsCounter=0;

	uint8_t function_open_windows_with_door_lock=0; //0=disabled, 1=open windows1, 2=open windows2
	uint8_t openWindowsRequest=0;  //0=disabled, 1=open windows
	uint32_t doorOpenTime=0;
	uint8_t doorUnlocksRequestsCounter=0;

	uint8_t RF_requestor=0;
	uint8_t RF_fob_number=0;

	//QV_EXHAUST_FLAP_FUNCTION_ENABLED
	uint8_t QV_exhaust_flap_function_enabled=0; //0=disabled, 1=enabled (double click / menu), 2=enabled + automatic with the drive style (D/R open, N/A close) //exhaust valves DR 11/10/2026
	uint8_t ForceQVexhaustValveOpened=0; //state machine: 0=valve automatically selected by ECU, 1=connection request to send, 2=tester present to send, 3=temporary param overwrite, 4=return control to ECU to send
	uint32_t lastSentQVexhaustValveMsgTime=0;
	CAN_TxHeaderTypeDef forceQVexhaustValveMsgHeader[4] ={{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA17F1, .DLC=3},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA17F1, .DLC=3},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA17F1, .DLC=7},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA17F1, .DLC=5}};
	uint8_t forceQVexhaustValveMsgData[4][8]= {{0x02, 0x10, 0x03,},{0x02, 0x3E, 0x00,}, {0x06, 0x2F, 0x51, 0x90, 0x03, 0x00, 0x00,},{0x04, 0x2F, 0x51, 0x90, 0x00,}}; //from first to last we have: diag session, tester present, IO Control - Short Term Adjustment(open Valve) (periodic), return control to ECU
	uint8_t numberOfReleaseButtonClicks=0;
	uint32_t ReleasebuttonFirstClickTime=0;
	uint32_t ReleasebuttonPressBeginTime=0;

	//variables for chinese valves management (radiocontrol buttons pressed by baccable C1)
	uint32_t exhaustValveMosfetCommandTime=0; //time when mosfet was closed
	uint8_t ChineseExhaustValveRequest=0; //0=no request, 'O'=open request, 'C'=Close request
	uint8_t chineseValveIsOpened=0; //0=closed, 1=opened
	uint8_t exhaustValvesDNAmode=0xFF; //drive style the valves were last set for (function value 2), 0xFF=none yet //exhaust valves DR 11/10/2026
	uint8_t exhaustValvesReassert=0; //1=the engine started again: the next drive style received sets the valves again (function value 2) //exhaust valves DR 11/10/2026
	uint8_t exhaustValvesEngineRunning=0; //1=engine running (rpm went above EXHAUST_VALVES_ENGINE_RUNNING_RPM, back to 0 only at rpm 0), to detect the engine starting again //exhaust valves DR 11/10/2026
	uint8_t  dnaMemoryFunctionEnabled=0; //0=disabled, 1=enabled, saved on flash (slot 33) //DNA memory 18/10/2026
	uint8_t  dnaMemoryStyle=0xFF; //drive style to restore (0x384 codes), 0xFF=none yet //DNA memory 18/10/2026
	volatile uint8_t dnaMemoryWakeUp=0; //1=the car just woke up //DNA memory 18/10/2026
	uint8_t  dnaMemoryRestoreArmed=0; //1=restore at the next engine start //DNA memory 18/10/2026
	uint32_t dnaMemoryEngineOnTime=0; //when the engine was seen running, 0=not running //DNA memory 18/10/2026
	uint32_t dnaMemoryCommandTime=0; //when the restore command was sent to BH, 0=none //DNA memory 18/10/2026
	uint8_t exhaustValvesOpenRequested=0; //1=the user wants the valves open (double click / menu): kept in ram while the engine is off and applied again as soon as it rotates //exhaust valves memory 11/10/2026

	//pumpForce test25/07/2026 - BEGIN
	// Definizioni variabili per la sequenza UDS di forzatura pompa carburante (ECM 0x10)
	// pumpForceTxHeader ha ExtId fisso 0x18DA10F1; DLC viene aggiornato prima di ogni trasmissione.
	// pumpForceTxData è un buffer generico riusato per ciascun messaggio della sequenza.
	uint8_t  function_pump_force_enabled = 1;   // =1 abilitato per test //pumpForce test25/07/2026
	uint8_t  pumpForceStateMachine = 0xFF;       // 0xFF=inattivo, 0-2=handshake in corso, 3=invio periodico
	uint8_t  ecmSeed[4];                          // seed ECM (4 byte), valido tra ricezione 67 01 e invio 27 02
	uint32_t lastPumpForceMsgTime = 0;            // msec dall'ultimo msg inviato: timeout handshake e cadenza 200ms
	CAN_TxHeaderTypeDef pumpForceTxHeader = {.IDE=CAN_ID_EXT, .RTR=CAN_RTR_DATA, .ExtId=0x18DA10F1, .DLC=3};
	uint8_t  pumpForceTxData[8];                  // dati CAN; contenuto impostato subito prima di ogni can_tx
	//pumpForce test25/07/2026 - END

	//readFaults 12/08/2026 - BEGIN
	// Definizioni variabili per la sequenza UDS di lettura DTC dal Body ECU (ECU 0x40)
	// I record DTC vengono decodificati man mano che arrivano (faultsConsumePayloadByte): niente buffer del payload.
	// faultsTxHeader: ExtId 0x18DA40F1 (BODY) o 0x18DA10F1 (ECM), impostato da faultsStartEcuSession; DLC aggiornato prima di ogni can_tx. //readFaults ECM 10/10/2026
	uint8_t  faultsStateMachine = 0xFF;              // 0xFF=inattivo
	uint8_t  faultsDTCcount = 0;                     // numero DTC ricevuti e validi
	float    brakeTravelStatus = 0;                  // brake pedal press percentage from 0x107 (raw*0.4), shown in show params //brake in show params 10/10/2026
	uint8_t  parkMuteBrakeSent = 0xFF;               // ultimo stato freno inviato alla C2 per il park mute (0xFF = da inviare) //park mute brake from C1 10/10/2026
	uint16_t faultsDTCtotal = 0;                     // readFaults fix 05/10/2026 - DTC validi nella risposta, anche oltre FAULTS_DTC_MAX (mostrato come totale n/m)
	uint8_t  faultsDTCsubmenuIndex = 0;              // indice corrente scorrimento lista DTC
	uint8_t  faultsDTCbytes[FAULTS_DTC_MAX][3];      // record DTC: [high, mid, low] per record
	uint8_t  faultsRecord[4];                        // readFaults fix 05/10/2026 - record DTC in composizione [hi][mid][lo][status]
	uint8_t  faultsRecordFill = 0;                   // readFaults fix 05/10/2026 - byte gia' presenti in faultsRecord
	uint16_t faultsRxExpected = 0;                   // byte totali attesi (da first frame)
	uint16_t faultsRxReceived = 0;                   // byte payload ricevuti finora
	uint8_t  faultsRxNextSN = 0;                     // numero sequenza atteso prossimo CF
	uint32_t faultsTimer = 0;                        // timestamp per timeout e display TIMEOUT
	CAN_TxHeaderTypeDef faultsTxHeader = {.IDE=CAN_ID_EXT, .RTR=CAN_RTR_DATA, .ExtId=0x18DA40F1, .DLC=3};
	uint8_t  faultsTxData[8];                    // buffer dati CAN per tutte le tx verso la ECU in lettura (BODY o ECM)
	uint8_t  faultsEcu = FAULTS_ECU_BODY;            // ECU in lettura: prima BODY, poi ECM se la lista non e' piena //readFaults ECM 10/10/2026
	uint8_t  faultsDTCecmEnd = 0;                    // faultsDTCbytes[faultsDTCbodyCount..faultsDTCecmEnd-1] sono dell'ECM, i successivi dell'ABS //readFaults ABS 10/10/2026
	uint8_t  faultsAbsNextIndex = 0;                 // prossimo DTC ABS (indice nella lista di C2) chiesto con C2cmdAbsFaultsGet //readFaults ABS 10/10/2026
	volatile uint8_t faultsAbsInbox[FAULTS_ABS_INBOX_LEN][UART_BUFFER_SIZE]; // messaggi C1cmdAbsFaultsReply copiati dall'interrupt uart //readFaults ABS 10/10/2026
	volatile uint8_t faultsAbsInboxHead = 0, faultsAbsInboxTail = 0; //readFaults ABS 10/10/2026
	uint8_t  faultsDTCbodyCount = 0;                 // faultsDTCbytes[0..faultsDTCbodyCount-1] sono del BODY, i successivi dell'ECM //readFaults ECM 10/10/2026
	uint8_t  faultsResponsePending = 0;              // readFaults fix 05/10/2026 - 1 = ricevuto 7F xx 78 (responsePending): timeout esteso a P2*server
	uint8_t  snifferLastFaultsState = 0xFF;          // readFaults debug 05/10/2026 - ultimo faultsStateMachine tracciato da C1baccablePeriodicCheck
	//readFaults 12/08/2026 - END


#endif

#if defined (C1baccable) || defined (C2baccable)
	//function animation lights
	uint8_t function_lights_animation_enabled=0;
	uint8_t lights_animation_state_machine=22;
	uint8_t parkSensorsMuteFunctionEnabled=0;

	//
	uint8_t carSteadyCounter=0; //how long the car has been steady, capped at 200 (=2000msec). Fed on C1 only, from 0x101
#endif

#if defined(C2baccable)

	//DYNO_MODE

	uint8_t DynoModeEnabled=0;
	uint8_t DynoStateMachine=0xff; //State machine for dyno messages sequence. frm 00 to 03 = dyno message sequence is beeing transmitted. FF= inactive
	uint16_t testerMsgSent=0;
	uint8_t DYNO_msg_data[5][6]={{0x02,0x10,0x03,},{0x03,0x22,0x30,0x02,},{0x05,0x2E,0x30,0x02,0x00,0x01},{0x05,0x2E,0x30,0x02,0xFF,0x01}, {0x02, 0x3E, 0x80,}}; //index0=diagnostic session, index1=read status, index2=disable dyno, index3=enable dyno, index 4=tester presence
	CAN_TxHeaderTypeDef DYNO_msg_header={.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=6};
	uint32_t last_sent_tester_presence_msg_time=0; //stores time in millisec. from last sent presence. used when dyno is enabled
	uint32_t DynoStateMachineLastUpdateTime=0; //stores time (in milliseconds from power on) when Park Assist button press was read last time
	uint8_t ParkAssistButtonPressCount=0; //stores number of times this message field was received
	uint8_t snifferDynoLastModeEnabled=0;		//dyno debug 04/10/2026 - last DynoModeEnabled traced by C2PeriodicCheck, to emit a debug frame only on change
	uint8_t snifferDynoLastStateMachine=0xff;	//dyno debug 04/10/2026 - last DynoStateMachine traced by C2PeriodicCheck, to emit a debug frame only on change

	//FRONT_BRAKE_FORCER
	uint32_t last_sent_rear_brake_msg_time=0;

	CAN_TxHeaderTypeDef rearBrakeMsgHeader[4]={{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=5},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=8},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=3},{.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=3}};
	uint8_t rearBrakeMsgData[4][8]= {{0x04, 0x2F, 0x5A, 0xBD, 0x00,},{0x07, 0x2F, 0x5A, 0xBD, 0x03, 0x27, 0x10, 0x03},{0x02, 0x3E, 0x80,},{0x02, 0x10, 0x40,}}; //from last to first we have: diag session, tester present, IO Control - Short Term Adjustment(disable front brakes) (periodic)

	uint8_t reverseGearActive  =0; //0=reverse not engaged, 1=reverse engaged (normalised in processingMessage0x000000FC.c)
	uint8_t parkSensorsFunctionStatus=0; //0=off, 1=ON active, 2=ON inactive, 3=ON disabled
	uint8_t parkSensorsLedStatus; //0=off, 1=continuous, 2=blink

	// Park Mute - see functions_C2baccable.c
	volatile uint8_t  pdc_is_beeping     = 0; //1=front sensors in alarm (from 0x3E7)
	volatile uint8_t  pdc_auto_disabled  = 0; //1=the park sensors are off because WE switched them off
	volatile uint8_t  requestToTogglePDC = 0; //1=a button press has to be simulated
	volatile int      pdc_send_counter   = 0; //0=nothing in progress, 1=button pushed, waiting to release it
	volatile uint32_t last_pdc_shot_time = 0; //when the push was sent
	uint8_t pdcMsgData[8]={0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
	CAN_TxHeaderTypeDef pdcMsgHeader={.IDE = CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId = 0x5B0, .DLC = 8};
	uint32_t parkMuteReverseStartTime=0; //when the reverse gear was seen engaged, 0=not engaged //park mute reverse fix 13/10/2026
	uint32_t parkMuteLastEvaluationTime=0; //last time parkMuteEvaluate() ran (every 30 ms, only with the function enabled) //park mute brake from C1 10/10/2026
	volatile uint8_t parkMuteBrakePressed=0; //1=brake pressed, as sent by C1 over uart (0x107 is not on the C2 bus) //park mute brake from C1 10/10/2026

	//readFaults ABS 10/10/2026 - ABS faults read by C2 for C1 (see functions_C2baccable.c and uart.h, FAULTS ABS PROTOCOL)
	uint8_t  absFaultsState = 0xFF;
	volatile uint8_t absFaultsStartRequest = 0;
	volatile uint8_t absFaultsGetIndex = 0xFF;
	uint8_t  absFaultsDTCcount = 0;
	uint16_t absFaultsDTCtotal = 0;
	uint8_t  absFaultsDTCbytes[ABS_FAULTS_DTC_MAX][3];
	uint8_t  absFaultsRecord[4];
	uint8_t  absFaultsRecordFill = 0;
	uint16_t absFaultsRxExpected = 0;
	uint16_t absFaultsRxReceived = 0;
	uint8_t  absFaultsRxNextSN = 1;
	uint8_t  absFaultsResponsePending = 0;
	uint32_t absFaultsTimer = 0;
	CAN_TxHeaderTypeDef absFaultsTxHeader = {.IDE=CAN_ID_EXT, .RTR=CAN_RTR_DATA, .ExtId=0x18DA28F1, .DLC=3};
	uint8_t  absFaultsTxData[8];
	uint8_t  snifferAbsFaultsLastState = 0xFF;
#endif

#if defined(BHbaccable)
	//DNA memory 18/10/2026 - see functions_BHbaccable.c
	volatile uint8_t dnaRestoreRequest=0;
	uint8_t  dnaRestoreState=0;
	uint8_t  dnaRestoreTarget=0;
	uint8_t  dnaRestorePass=0;
	uint8_t  dnaRestoreShortLeft=0;
	uint8_t  dnaRestoreDir=0;
	uint8_t  dnaRestoreLong=0;
	uint8_t  dnaRestoreSkipNext=0;
	uint32_t dnaRestoreLongStart=0;
	uint32_t dnaRestoreEndTime=0;
	uint32_t dnaRestoreLast46CTime=0;
	uint32_t dnaRestoreLast256Time=0;
	uint32_t lastSentTelematic_display_info_msg_Time=0;
	uint8_t telematic_display_info_field_totalFrameNumber=(DASHBOARD_MESSAGE_MAX_LENGTH / 3) - 1; //it shall be a multiple of 3 reduced by 1 (example: 3x2-1=5)
	uint8_t telematic_display_info_field_frameNumber=0; //current frame
	uint8_t telematic_display_info_field_infoCode=DISPLAY_INFO_CODE;
	uint8_t paramsStringCharIndex=0; // next char to send index
	CAN_TxHeaderTypeDef telematic_display_info_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x090, .DLC=8};
	uint8_t telematic_display_info_msg_data[8];
	uint8_t requestToSendOneFrame=0; //set to 1 to send one frame on dashboard

	//Message to generate sound indication (chime)
	uint8_t CHIME_msg_data[8];
	CAN_TxHeaderTypeDef CHIME_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x5AC, .DLC=8};
	uint8_t requestToPlayChime=0;

	#if defined(DISABLE_ODOMETER_BLINK)
		uint8_t disable_odometer_blink=1;
	#else
		uint8_t disable_odometer_blink=0;
	#endif
#endif

#if defined(C2baccable) || defined(BHbaccable)
		FATFS fs; //filesystem
#endif

//ESC_TC_CUSTOMIZATOR_MASTER)
uint8_t function_esc_tc_customizator_enabled=0; //stored in flash

//ESC_TC_CUSTOMIZATOR_ENABLED
//uint32_t LANEbuttonPressLastTimeSeen=0; //stores time (in milliseconds from power on) when LANE button (left stalk button) press was read last time
//uint32_t LANEbutton2PressLastTimeSeen=0; //like previous one but for lane button on my20 cars. Stores time (in milliseconds from power on) when LANE button (left stalk button) press was read last time
uint32_t LANEbuttonPressBeginTime=0;
uint32_t LANEbuttonFirstClickTime=0;
//uint8_t LANEbuttonPressCount=0; //stores number of times this message field was received
//uint8_t LANEbutton2PressCount=0; //like previous one but for lane button on my20 cars. Stores number of times this message field was received
uint8_t numberOfLaneButtonClicks=0; //number of times button was pressed(click)

//PEDAL_BOOSTER_ENABLED
uint8_t function_pedal_booster_enabled=0; //0=disabled, 1=Automatic Map, 2=Bypass, 3=All Weather Map, 4=Natural Map, 5=Dynamic Map, 6=Race Map, 7=Hybrid Align, 8=Kids Limiter

//CLEAR_FAULTS_ENABLED
uint8_t function_clear_faults_enabled=1; //default enabled. saved on flash
uint8_t clearFaultsRequest=0; //if enabled, sends messages to clear faults
uint32_t last_sent_clear_faults_msg=0;
uint8_t clearFaults_msg_data[5]={0x04,0x14,0xff,0xff,0xff}; //message to clear DTC
CAN_TxHeaderTypeDef clearFaults_msg_header={.IDE=CAN_ID_EXT, .RTR = CAN_RTR_DATA, .ExtId=0x18DA00F1, .DLC=5};

//
uint8_t dashboardPageStringArray[DASHBOARD_MESSAGE_MAX_LENGTH]={' ',}; //it contains string to print on dashboard
uint8_t dashboardPageStringNext[DASHBOARD_MESSAGE_MAX_LENGTH];
volatile uint8_t dashboardPageStringPending=0;

float currentSpeed_km_h=0; //current vehicle speed
float previousSpeed_km_h=0; //store speed at previous loop
uint32_t statistics_0_100_StartTime=0;
uint32_t statistics_100_200_StartTime=0;

uint32_t weCanSendAMessageReply=0; //defines last time that C2 or BH baccable received a message (used by C2 and BH baccable)
uint8_t uartTxMsg[UART_BUFFER_SIZE]; // it contains string to send over uart
uint32_t currentTimeMainLoopDebug; //stores current time in milliseconds, each time we enter the main loop

UART_HandleTypeDef huart2; // this is the serial line between baccables

uint32_t currentRpmSpeed=0;	//used by C1baccable
uint8_t currentGear=0; 		//used by C1baccable and BHbaccable
							//currentGear on BH(0x3E8) and C1(0x5A8): 	0=N, 1-9=1-9, 0xD=P,   0xE=R, 0xF=Undefined
							//currentGear on C1(msg 0x2EF): 			0=N, 1-6 and 8-10=1-9, 0x7=R, 0xF=Undefined

// Storage for status and received message buffer
CAN_RxHeaderTypeDef rx_msg_header;  //msg header
uint8_t rx_msg_data[8] = {0,};  //msg data

uint8_t msg_buf[SLCAN_MTU]; //msg converted in ascii to send over usb

uint8_t _4wd_disabled=0; //if =4 disables 4wd
uint8_t front_brake_forced=0; //if=5 disables Front brakes
uint8_t DynoModeEnabledOnMaster=0; //status of dyno in master board. tells if dyno is active
uint32_t last_4wd_disabled_overlay_time = 0; // 4wd constraint relax change 24/08/2026
uint8_t  show_4wd_disabled_overlay = 0;       // 4wd constraint relax change 24/08/2026
#if defined(C1baccable)
	uint8_t snifferLast4wdDisabled=0;			//dyno debug 04/10/2026 - last _4wd_disabled traced by C1baccablePeriodicCheck, to emit a debug frame only on change
	uint8_t snifferLastDynoEnabledOnMaster=0;	//dyno debug 04/10/2026 - last DynoModeEnabledOnMaster traced by C1baccablePeriodicCheck (it is written by the uart rx interrupt, where tracing is not allowed)
#endif

//sniffer function 24/08/2026 - BEGIN
#if defined(C1baccable) || defined(C2baccable) || defined(BHbaccable)
	uint8_t  snifferInUse=0;	//always off at power on: only the preference below is stored on flash
	uint8_t  snifferFunctionEnabled=0;
	uint32_t snifferActivationTime=0;
	uint8_t  snifferActivationConfirmed=0;
	uint8_t  snifferUsbInited=0;
	uint8_t  snifferUsbStartRequested=0;
	uint8_t  snifferUsbShutdownRequested=0;
	uint8_t  snifferRingBuffer[SNIFFER_BUFFER_SIZE];
	uint16_t snifferRingHead=0;
	uint16_t snifferRingTail=0;
	uint16_t snifferRingCount=0;
	uint16_t snifferDroppedFrames=0;
	uint32_t snifferLastFlushTime=0;
	uint16_t snifferInflightBytes=0; //sniffer tx/debug 04/10/2026

	#ifdef DEBUG_CAN_RX_SIMULATION
		uint32_t debugSimulatedMsgLastInjectTime=0;
		uint8_t debugSimulatedMsgByteCounter=0;
	#endif

	#ifdef DEBUG_START_SNIFFER //sniffer function 24/08/2026 - bench test with no vehicle connected
		uint8_t  debugSnifferAutoStarted=0;
	#endif

	#ifdef DEBUG_START_ELM327 // bench test with no vehicle connected
		uint8_t  debugElm327AutoStarted=0;	//0 until the 10 second auto-start has fired once
	#endif
#endif
//sniffer function 24/08/2026 - END

//elm327 function 26/08/2026 - BEGIN
#if defined(C1baccable)
	uint8_t  elm327FunctionEnabled=0;	//always off at power on: only the preference is stored on flash
	uint8_t  elm327InUse=0;
	uint32_t elm327ActivationTime=0;
	uint8_t  elm327ActivationConfirmed=0;
	uint8_t  elm327UsbStartRequested=0;
#endif
//elm327 function 26/08/2026 - END

uint8_t launch_assist_enabled=0; //if=1 assist is enabled and uses torque as trigget to release front brakes
uint8_t commandsMenuEnabled=1; //if 0 disables the up-down buttons to change menu position

//LOW CONSUME
uint8_t lowConsumeIsActive=0; //0=false, 1=true
uint32_t lastReceivedCanMsgTime=0;
uint32_t lastTrigger=0;
uint8_t tmpCounter=1;

uint32_t allProcessorsWakeupTime=0;

//ESC/TC function (common to C1,C2,BH
uint8_t currentDNAmode; //on C1 and C2 bus 0x00=Natural, 0x08=dynamic 0x10=AllWeather, 0x30=race (but on BH bus 0x0=Natural, 0x2=dynamic, 0x4=AllWeather, 0xC=race)
uint8_t DNA_msg_data[8];
CAN_TxHeaderTypeDef DNA_msg_header={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x384, .DLC=8};
uint32_t lastSent384=0;
uint8_t ESCandTCinversion=0; //0=do't perform anything, 1=disable ESC and TSC in D,N,A modes and enable ESC and TSC in race mode//---// used when ESC_TC_CUSTOMIZATOR_ENABLED is defined (also last 2 declarations)

//SHOW RACE MASK
uint8_t function_show_race_mask=0;

//PARK_MIRROR
uint8_t function_park_mirror=0;
uint8_t leftMirrorHorizontalOperativePos=0;		//current Operative position
uint8_t leftMirrorVerticalOperativePos=0; 		//current Operative position
uint8_t rightMirrorHorizontalOperativePos=0;	//current Operative position
uint8_t rightMirrorVerticalOperativePos=0;		//current Operative position
uint8_t storeOperativeMirrorPosition=0;	//get current Operative position boolean
uint8_t leftParkMirrorVerticalPos=0; 	//Stored Park position
uint8_t leftParkMirrorHorizontalPos=0;	//Stored Park position
uint8_t rightParkMirrorVerticalPos=0;	//Stored Park position
uint8_t rightParkMirrorHorizontalPos=0; //Stored Park position
uint8_t storeCurrentParkMirrorPosition=0;//Store Park mirrors position Request
uint8_t parkMirrorsSteady=1; // park mirrors are not moving if this is =1
uint8_t turnIndicator=0; //0= center, 1=right, 2=left
uint8_t parkMirrorMsgData[8]={0x00,0x00,0x00,0x00,0x80,0x00,0x00,0x00};
CAN_TxHeaderTypeDef parkMirrorMsgHeader={.IDE=CAN_ID_STD, .RTR = CAN_RTR_DATA, .StdId=0x5A8, .DLC=8};
uint32_t lastParkMirrorMsgTime=0;
uint32_t restoreOperativeMirrorsPositionRequestTime=0;
uint8_t restoreOperativeMirrorsPosition=0;
uint32_t leftParkMirrorPositionRequiredRequestTime=0;
uint8_t leftParkMirrorPositionRequired=0;
uint32_t rightParkMirrorPositionRequiredRequestTime=0;
uint8_t rightParkMirrorPositionRequired=0;
uint8_t parkMirrorOperativePositionNotStored=1;
uint32_t exitReverseTime=0; //@netzmark parkingMirror returning delay
uint32_t neutralGearEntryTime=0; //park mirror - moment Neutral (currentGear==0x00) was entered, 0 when not in Neutral

//HAS_FUNCTION_ENABLED
uint8_t HAS_function_enabled=0;
uint8_t HAS_buttonPressRequested=0;

uint8_t neverSaved=1;
uint8_t usbInited;

uint32_t lastUartErrorCallback;

uint8_t usbConnectedToSlave=0; //tells if usb port is connected to BH or C2
uint8_t usbConnectedToC2=0; //sniffer function 24/08/2026 - on C1: tracked per slave, see globalVariables.h
uint8_t usbConnectedToBH=0; //sniffer function 24/08/2026



