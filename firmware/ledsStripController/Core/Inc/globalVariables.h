/*
 * globalVariables.h
 *
 *  Created on: Apr 27, 2025
 *      Author: GauchoHP
 */

#ifndef INC_GLOBALVARIABLES_H_
	#define INC_GLOBALVARIABLES_H_
	#include "compile_time_defines.h"
	#include "stm32f0xx_hal.h"





	#define currentTime HAL_GetTick()

	#define ENGINE_NORMAL				0
	#define ENGINE_DPF_REGEN_LO			1
	#define ENGINE_DPF_REGEN_HI			2
	#define ENGINE_NSC_DE_NOX_REGEN		3
	#define ENGINE_NSC_DE_SOX_REGEN		4
	#define ENGINE_SCR_HEATUP_STRATEGY	5

	#define UART_BUFFER_SIZE DASHBOARD_MESSAGE_MAX_LENGTH + 1

	#define UART1_BUFFER_SIZE 9  //legth for schizzaforte messages


	#define LAST_PAGE_ADDRESS (FLASH_BANK1_END - FLASH_PAGE_SIZE +1) // 0x0801F800 //valid only for stm32F072 i suppose
			//la flash inizia a 0x08000000  e finisce a 0x0801FFFF, -0x800 +1 di una pagina fa 0x0801F800
	#define LAST_PAGE_ADDRESS_STATISTICS LAST_PAGE_ADDRESS- FLASH_PAGE_SIZE //we will use previous page for statistics
	#define LAST_PAGE_ADDRESS_SHOWN_PARAMS LAST_PAGE_ADDRESS_STATISTICS- FLASH_PAGE_SIZE //we will use previous page for shown params

	#define TIMING__ALL___SERIAL_IGNORE_WINDOW_MS										2000	//msec
	#define TIMING__C2_BH_USB_CONNECT_TO_C1_NOTIFICATION_DELAY_MS						TIMING__ALL___SERIAL_IGNORE_WINDOW_MS+100	//msec
	#define TIMING__C1____DELAY_BEFORE_SERIAL_PROCESS_AFTER_OTHER_CHIP_WAKE_MS			TIMING__ALL___SERIAL_IGNORE_WINDOW_MS+100	//msec
	#define TIMING__C1____DELAY_BEFORE_OTHER_CHIP_STATUS_REQUEST_MS						TIMING__ALL___SERIAL_IGNORE_WINDOW_MS+1000	//msec

	#define TIMING__C1____CAN_INACTIVITY_TIMEOUT_BEFORE_SLEEP_MS						3500	//msec
	#define TIMING__C1____CAN_ACTIVITY_WINDOW_FOR_WAKEUP_MS								TIMING__C1____CAN_INACTIVITY_TIMEOUT_BEFORE_SLEEP_MS-100	//msec
	#define TIMING__C1____DELAY_BEFORE_SERIAL_INSTRUCT_OF_C2BH_AFTER_OTHER_CHIP_WAKE_MS	TIMING__C1____CAN_INACTIVITY_TIMEOUT_BEFORE_SLEEP_MS+2	//msec


	#define TIMING__C1____C2_STATUS_REQUEST_TIMEOUT_MS									1010	//msec
	#define TIMING__C1____BH_STATUS_REQUEST_TIMEOUT_MS									TIMING__C1____C2_STATUS_REQUEST_TIMEOUT_MS+250	//msec

	#define ABS_FAULTS_DTC_MAX	20	//ABS DTC kept by C2 (protocol in uart.h, FAULTS ABS PROTOCOL) //readFaults ABS 10/10/2026
	#define ABS_FAULTS_REPLY_MSGS	3	//messages sent by C2 for each C2cmdAbsFaultsGet, 2 DTC each //readFaults ABS 10/10/2026
	#define TIMING__C1____SERIAL_TIMEOUT_REPLY_MS										250		//msec
	#define TIMING__C2_BH_SERIAL_TIMEOUT_REPLY_MS										TIMING__C1____SERIAL_TIMEOUT_REPLY_MS-50		//msec


	#define TIMING__C1____SCHIZZAFORTE_SERIAL_TIMEOUT_REPLY_MS							100		//msec

	#define TIMING__BH____PAUSE_BETWEEN_PARK_MIRROR_COMMANDS							2500	//msec

	//park mirror - Neutral (currentGear==0x00) shorter than this is a mere gear-shift transient (R->D, D->N->D, ...)
	#define TIMING__BH____NEUTRAL_GEAR_TRANSIENT_MS									500		//msec

	//park sensors mute - hold time between the simulated push and release of the button (message 0x5B0)
	#define TIMING__C2____PDC_BUTTON_PRESS_MS											50		//msec

#if defined(ACT_AS_CANABLE) ||  defined(DEBUG_MODE) || defined(ENABLE_USB_MASS_STORAGE) || defined(ACT_AS_SCHIZZAFORTE_SERIAL_CONTROLLER) || defined(C1baccable) //sniffer function 24/08/2026 - C1 added: sniffer needs the usb cdc symbols
	//#include "usbd_def.h"
	#include "usb_device.h"
	#include "usbd_desc.h" //sniffer function 24/08/2026 - usbdDescSelectCdcMode() and usbdDescCdcModeSelected

	#ifdef ENABLE_USB_MASS_STORAGE
		#include "usbd_storage_if.h"
		#include "ff.h"
		#include "usbd_cdc_if.h" //sniffer function 24/08/2026 - sniffer transmits over cdc even on mass storage builds
	#else
		#include "string.h"
		#include "usbd_cdc_if.h"
	#endif

#endif


	#include "onboardLed.h"
	#include "can.h"
	#include "slcan.h"
	#include "math.h"


	#include "uart.h"

	#if defined(C1baccable)
		#include "vuMeter.h" //this is used to control led strip through usb pin
		#include "lowConsume.h"
		#include "uds_parameters.h"
		#include "elm327.h" //elm327 function 26/08/2026
		//extern uint32_t lastReceivedCanMsgTime;
	#endif





		//all variables of globalVariables.c shall be repeated here as extern
		extern const char *FW_VERSION;
		extern const uint8_t led_light_on_bit;



	#if defined(C1baccable) || defined (ACT_AS_SCHIZZAFORTE_SERIAL_CONTROLLER)
		extern UART_HandleTypeDef huart1; // this is the serial line toward schizzaforte
		extern uint8_t currentSchizzaforteMap;
		extern int8_t pedal_map_power; //pedal map amplification, between -10 and +10
		extern uint8_t pedal_map_power_adapted; //adaptation depending on current map
		extern uint32_t last_queued_serial_to_schizzaForte_msg_time;
		//jingle rhythm 28/11/2026 - BEGIN: each jingle is a list of beats. Every beat sends the accelerator level to
		//schizzaForte at its start and 0% at its end (schizzaForte would otherwise keep the level for 500msec).
		//Times are in msec. Two jingle messages are never closer than JINGLE_MIN_MSG_GAP_MS: a message due earlier is delayed.
		//So a beat lasts at least JINGLE_MIN_MSG_GAP_MS, and two separate beats start at least 2*JINGLE_MIN_MSG_GAP_MS apart
		//(level, then 0%, then the next level).
		//Tune the rhythm here and rebuild: tempo, beat lengths and accelerator level.
		#define JINGLE_MAX_BLIPS			5	//Jingle 1 Blip ... Jingle 5 Blip
		#define JINGLE_MAX_BEATS			5	//beats in the longest jingle
		#define JINGLE_MIN_MSG_GAP_MS		150	//minimum time between two messages sent to schizzaForte by the jingle
		#define JINGLE_EIGHTH_MS			300	//one eighth note (croma): 300msec = 100 BPM (pa to pa). A quarter note (semiminima, pam to pam) is 2 eighths = 600msec
		#define JINGLE_PA_MS				150	//short beat "pa": accelerator held for 150msec
		#define JINGLE_PAM_MS				150	//long beat "pam": accelerator held for 150msec (it can grow up to 2*JINGLE_EIGHTH_MS-JINGLE_MIN_MSG_GAP_MS = 450msec)
		#define JINGLE_ACCELERATOR_LEVEL	102	//accelerator level of the beats, 0-255 (102 = 40%)
		typedef struct{
			uint16_t startMs;		//beat start, msec from the jingle start
			uint16_t durationMs;	//time the accelerator is held at the level
			uint8_t  level;			//accelerator level 0-255
		} jingleBeat_t;
		extern uint8_t playMotorJingle; //1=jingle playing, 0=not playing
		extern uint8_t jingleBlipsPlaying; //jingle being played: 1 to 5
		extern uint8_t jingleBeatIndex; //beat being played
		extern uint8_t jingleBeatOn; //1=accelerator level sent for the current beat, waiting to send 0%
		extern uint32_t jingleStartTime; //moment the jingle started
		extern uint32_t jingleLastMsgTime; //moment the last jingle message was queued
		extern uint8_t function_jingle_enabled; //0=off, 1 to 5=selected jingle. saved on flash (slot 34)
		extern const uint8_t jingleBeatsCount[JINGLE_MAX_BLIPS]; //number of beats of each jingle
		extern const jingleBeat_t jingleBeats[JINGLE_MAX_BLIPS][JINGLE_MAX_BEATS];
		//jingle rhythm 28/11/2026 - END

		extern float chronometerElapsedTime_0_100_km_h; //stores time statistic in seconds
		extern float chronometerElapsedTime_100_200_km_h; //stores time statistic in seconds
		extern uint8_t statistics_0_100_started; //stores id the statistic timer has started
		extern uint8_t statistics_100_200_started; //stores id the statistic timer has started
		extern uint8_t printStopTheCar; //if =2 prints a message to screen for one second
		extern uint8_t printEnableDyno; //print the message "ENABLE DYNO" on the dashboard

		extern uint32_t shutdownDashboardMenuRequestTime; //used to shutdown display after one minute from motor off event
		extern uint8_t checkbox_symbols[2]; // O (0x4F= not selected), Ø (0xD8= selected)
		//ACC_VIRTUAL_PAD
		extern uint8_t function_acc_virtual_pad_enabled; //default disabled. saved in flash
		//function Virtual ACC Pad
		extern CAN_TxHeaderTypeDef ACC_msg_header;
		extern uint8_t ACC_msg_data[3];
		extern uint8_t newWheelPressedButtonID; //button released
		extern uint8_t ACC_WAS_ENGAGED_WHEN_RES_WAS_PRESSED;

		//IMMOBILIZER_ENABLED
		extern uint8_t immobilizerEnabled; //parameter stored in ram, so that we can change it dinamically
		extern uint8_t panicAlarmActivated; //indicates if the panic alarm was activated during last... 10 minutes (ToBeVerified)
		//the following 2 arrays declares: RFHUB reset (first message) and panic alarm messages definition (the others)
		extern CAN_TxHeaderTypeDef panicAlarmStartMsgHeader[5];
		extern uint8_t panicAlarmStartMsgData[5][8];

		extern CAN_TxHeaderTypeDef dashboardBlinkMsgHeader;
		extern uint8_t dashboardBlinkMsgData[8];
		extern uint32_t last_sent_dashboard_blink_msg_time;
		extern uint8_t floodTheBus;
		extern uint32_t floodTheBusStartTime;
		extern uint32_t floodTheBusLastTimeSent;
		extern uint8_t executeDashboardBlinks; //executes the number of defined blinks, one each second.
		extern uint16_t engineOnSinceMoreThan5seconds; //if>=500 means engine is on since at least 5 seconds


		//SMART_DISABLE_START_STOP
		//DISABLE_START_STOP
		extern uint8_t function_smart_disable_start_stop_enabled; //added to manage the function from the setup menu on the dashboard
		extern CAN_TxHeaderTypeDef disableStartAndStopMsgHeader;
		extern uint8_t disableStartAndStopMsgData[8]; //byte 5 shall be set to 0x08
		extern uint8_t startAndStopEnabled; //this is the status of my internal logic. If=0 the function goes to sleep up to next reboot
		extern uint8_t startAndstopCarStatus; //this is the status of Start&stop received by the car. 1=enabled in car (this is the default status in giulias).
		extern uint32_t lastTimeStartAndstopDisablerButtonPressed;
		extern uint8_t requestToDisableStartAndStop; //if set to 1 sends message simulating s&s button press

		//

		extern uint8_t main_dashboardPageIndex;
		extern uint8_t dashboard_menu_indent_level;
		extern uint8_t maxHold_enabled;
		extern uint8_t dashboard_main_menu_array_len;
		extern uint8_t dashboard_main_menu_array[20][DASHBOARD_MESSAGE_MAX_LENGTH];
		extern uint8_t setup_dashboardPageIndex;
		extern uint8_t total_pages_in_setup_dashboard_menu;
		extern uint8_t dashboard_setup_menu_array[34][DASHBOARD_MESSAGE_MAX_LENGTH]; //elm327 function 26/08/2026 - was [30] //DNA memory 18/10/2026 - was [31] //jingle 28/11/2026 - was [32] //oil press alert 30/12/2026 - was [33]

		//extern uint8_t params_setup_dashboardPageIndex;
		//extern uint8_t shownParamsArray[240];
		//extern uint8_t total_pages_in_params_setup_dashboard_menu;

		extern uint8_t function_is_diesel_enabled; //stored in flash. defines if we use gasoline (0) or diesel (1) params
		//extern uint8_t total_pages_in_dashboard_menu_diesel;
		//extern uint8_t total_pages_in_dashboard_menu_gasoline;
		// uds_params_array[0] contais gasoline params, , uds_params_array[1] contains diesel params
		//extern const	uds_param_element uds_params_array[2][60]; // initializes all the uds parameters request to send and reply to receive

		extern CAN_TxHeaderTypeDef uds_parameter_request_msg_header;
		extern uint8_t baccableDashboardMenuVisible;
		extern uint8_t baccabledashboardMenuWasVisible; //tells us if menu was previously disabled (and then when motor will turn we want to show it again
		extern uint8_t oilPressure; //oil pressure without scaling (this value shall be multiplied by xx to obtain value in bar).
		extern uint8_t oilLevel; //oil level from 0 to 14
		extern uint8_t oilTemperature; //oil temperature in celsious degrees (to correct by offset)
		extern uint8_t waterTemperature; //water temperature in celsius degrees (to correct by offset)
		extern int16_t torque; //torque
		extern uint8_t batteryStateOfCharge; //battery charge %
		extern uint16_t batteryCurrent; //battery current (to be converted in Amps)
		extern uint8_t transmissionTemperature;
		extern uint8_t uds_parameter_request_msg_data[8];
		extern uint8_t dashboardPageIndex; //to send message index - it changes when you press cruise control buttons
		extern uint32_t last_sent_uds_parameter_request_Time; //stores last time we send a uds parameter request

		extern uint8_t dieselEngineRegenerationMode; //0=None, 1=DPF_REGEN_LO, 2=DPF_REGEN_HI, 3=NSC_DE_NOX_REGEN, 4=NSC_DE_SOX_REGEN, 5=SCR_HEATUP_STRATEGY

		//
		extern uint8_t cruiseControlDisabled;
		//extern uint8_t ACC_Disabled;
		//extern uint8_t ACC_engaged;
		extern uint8_t ACC_status; 	//Legend: 0=Off, 1=Enabled, 2=Engaged, 3=EngagedBrakeOnly, 4=EngagedOverride, 5=Cancel, 6=SuggestionEngaged, 7=SuggestionOverride
									//note: 5 is fired when acc is engaged and you press brake, so acc becomes not engaged
									//note: 4 and 7 are fired when acc is engaged and you press accelerator

		extern uint8_t wheelPressedButtonID; //0x10= released, 0x20=strong speed decrease, 0x18=speed decrease, 0x00=strong speed increase, 0x08=speed increase, 0x90=RES, CC on/off=0x12
		extern uint8_t  lastPressedWheelButton; //default value, means no button pressed on the wheel
		extern uint32_t lastPressedWheelButtonTime;//stores the last time a wheel button was pressed, in msec from boot
		extern uint32_t lastPressedWheelButtonDuration; //default value
		extern uint32_t lastPressedSpeedUpWheelButtonDuration; //default value

		//ROUTE_MSG
		extern uint8_t function_route_msg_enabled; //default disabled . stored in flash
		extern uint8_t routeStdIdMsg;
		extern uint8_t routeOffset;
		extern uint32_t routeMsgId;
		extern CAN_TxHeaderTypeDef routeMsgHeader;
		extern uint8_t routeMsgData[8];

		//REMOTE_START_ENABLED
		extern uint8_t function_remote_start_Enabled; //default disabled . stored in flash
		extern uint8_t engineRemoteStartRequest;
		extern CAN_TxHeaderTypeDef REMOTE_START_msg_header;
		extern uint8_t REMOTE_START_msg_data[8];
		extern uint8_t pressStartButton;
		extern CAN_TxHeaderTypeDef BODY4_msg_header;


		//READ_FAULTS_ENABLED
		extern uint8_t function_read_faults_enabled;

		//_4WD_DISABLER_ENABLED
		extern uint8_t function_4wd_disabler_enabled; //0=disabled, 1=enabled (main menu only), 2="4WD Disabler R": enabled + automatic with the drive style (D->R disables the 4wd, R->D enables it again). stored in flash //4wd disabler R 30/12/2026
		extern CAN_TxHeaderTypeDef driveTrainControlModuleResetMsgHeader[4];
		extern uint8_t driveTrainControlModuleResetMsgData[4][8]; //from last to first we have: diag session, tester present, IO Control - Short Term Adjustment(set front torque to 0), reset ECU
		extern uint32_t last_sent_drive_train_msg_time;

		//IPC_MY23_IS_INSTALLED
		extern uint8_t function_ipc_my23_is_installed;

		//REGENERATION_ALERT_ENABLED
		extern uint8_t function_regeneration_alert_enabled;
		extern uint8_t regenerationInProgress;
		//extern uint8_t STATUS_ECM_msg_data[8];
		//extern CAN_TxHeaderTypeDef STATUS_ECM_msg_header;
		extern uint8_t loopsFromRegenerationEnded;

		//OIL PRESS.ALERT //oil press alert 30/12/2026
		#define OIL_PRESS_ALERT_LOW_COUNT		8		//consecutive 0x4B2 messages (one each 500msec) with low pressure needed to start the alert
		#define OIL_PRESS_ALERT_REPEAT_MS		60000	//once given, the alert is not repeated for this time
		#define OIL_PRESS_ALERT_ICON_MSGS		5		//number of 0x5AE messages (one per second) with OilPressureSts set to 1, to show the low oil pressure warning
		#define OIL_PRESS_ALERT_ENGINE_ON_RPM	400		//engine off below this rpm: no check
		extern uint8_t function_oil_press_alert_enabled; //0=disabled, 1=enabled. saved on flash (slot 35)
		extern uint8_t oilPressAlertThreshold; //threshold in tenths of bar, same unit of oilPressure
		extern uint8_t oilPressAlertLowCounter; //consecutive messages with low pressure
		extern uint8_t oilPressAlertIconMsgs; //0x5AE messages still to be changed, to show the low oil pressure warning
		extern uint8_t oilPressAlertGiven; //1=alert given, oilPressAlertLastTime is valid
		extern uint32_t oilPressAlertLastTime; //moment of the last alert

		//SHIFT_INDICATOR_ENABLED
		extern uint8_t function_shift_indicator_enabled; //saved in flash.
		extern CAN_TxHeaderTypeDef shift_msg_header;
		extern uint8_t shift_msg_data[8];

		#if defined(SHIFT_THRESHOLD)
			extern uint16_t shift_threshold;
		#else
			extern uint16_t shift_threshold;
		#endif

		//LED_STRIP_CONTROLLER_ENABLED
		extern uint8_t function_led_strip_controller_enabled; //defines is not enough, by default leds are disabled.stored in ram
		extern float scaledVolume;
		extern uint8_t scaledColorSet;
		extern uint32_t timeSinceLastReceivedAcceleratorMessage;
		extern uint8_t ledsStripIsOn; //indicates if leds strip is on

		//DYNO_MODE_MASTER
		extern uint8_t function_dyno_mode_master_enabled; //stored in flash


		//FRONT_BRAKE_FORCER_MASTER
		extern uint8_t function_front_brake_forcer_master; //stored in flash
		extern uint16_t launch_torque_threshold; //stored in flash

		//extern uint32_t lastReceivedCanMsgTime; //this is not in global C file, but comes from another C file

		//SEAT BELT DISABLE messages and function
		// diag session request 	0x02,0x10,0x03
		// diag session reply 		0x06,0x50,0x03,0x00,0x32,0x01,0xF4
		// disable seatbelt			0x05,0x2F,0x55,0xA0,0x03,0x00
		// en/dis seatbelt	reply	0x04,0x6F,0x55,0xA0,0x03
		// enable seatbelt			0x05,0x2F,0x55,0xA0,0x03,0x01
		extern uint8_t function_seatbelt_alarm_enabled;
		extern uint8_t seatbeltAlarmDisabled;
		// Values associated to the variable seatbeltAlarmDisabled:
		// ff=undefined,
		// fe=status in Aquisition,
		// 0=seatbeltAlarmEnabled,
		// 1=seatBeltAlarmDisabled,
		// 0x10=request to disable SeatBelt alarm in progress(write param shall be sent),
		// 0x20=request to enable Seatbelt Alarm in progress(write param shall be sent)

		extern uint32_t seatbeltAlarmStatusRequestTime;
		extern CAN_TxHeaderTypeDef seatBeltMsgHeader[2];
		extern uint8_t seatbeltMsgData[2][8];
		//extern uint32_t last_sent_seatbelt_msg_time;

		//DISABLE_ODOMETER_BLINK
		extern uint8_t function_disable_odometer_blink;

		extern uint8_t instructSlaveBoardsTriggerEnabled;

		//ACC Autostart
		extern uint8_t function_acc_autostart;
		extern uint32_t lastSentAutostartMsg;
		extern uint8_t AutostartMsgCounter;
		extern uint8_t brakeIntervention_ACC_ESC_ASR;

		//CLOSE_WINDOWS
		extern uint8_t function_close_windows_with_door_lock;
		extern uint8_t closeWindowsRequest;
		extern uint32_t doorCloseTime;
		extern uint8_t doorLocksRequestsCounter;

		extern uint8_t function_open_windows_with_door_lock;
		extern uint8_t openWindowsRequest;
		extern uint32_t doorOpenTime;
		extern uint8_t doorUnlocksRequestsCounter;

		extern uint8_t RF_requestor;
		extern uint8_t RF_fob_number;

		//QV_EXHAUST_FLAP_FUNCTION_ENABLED
		extern uint8_t QV_exhaust_flap_function_enabled; //0=disabled, 1=enabled, 2=enabled + automatic with the drive style (D/R open, N/A close) //exhaust valves DR 11/10/2026
		extern uint8_t ForceQVexhaustValveOpened;
		extern uint32_t lastSentQVexhaustValveMsgTime;
		extern CAN_TxHeaderTypeDef forceQVexhaustValveMsgHeader[4];
		extern uint8_t forceQVexhaustValveMsgData[4][8];
		extern uint8_t numberOfReleaseButtonClicks;
		extern uint32_t ReleasebuttonFirstClickTime;
		extern uint32_t ReleasebuttonPressBeginTime;

		//variables for chinese valves management (radiocontrol buttons pressed by baccable C1)
		extern uint32_t exhaustValveMosfetCommandTime; //time when mosfet was closed
		extern uint8_t ChineseExhaustValveRequest; //0=no request, 'O'=open request, 'C'=Close request
		extern uint8_t chineseValveIsOpened; //0=closed, 1=opened
		extern uint8_t exhaustValvesDNAmode;		//drive style the valves were last set for, 0xFF=none //exhaust valves DR 11/10/2026
		extern uint8_t exhaustValvesReassert;		//1=engine started again: the next drive style received sets the valves again //exhaust valves DR 11/10/2026
		#define EXHAUST_VALVES_ENGINE_RUNNING_RPM 400	//above it the engine runs by itself (idle 700-900): valves are opened/closed only then, never while cranking. The closing at engine off stays at rpm 0 //exhaust valves rpm 400 11/10/2026
		extern uint8_t exhaustValvesEngineRunning;	//1=rpm > 0 at the previous check //exhaust valves DR 11/10/2026
		//DNA memory 18/10/2026 - the drive style in use is restored at the first engine start after the car slept
		#define DNA_MEMORY_ENGINE_RUNNING_RPM 400	//above it the engine runs: the drive style is memorized, and restored after the car slept
		#define DNA_MEMORY_SETTLE_MS 2000			//engine running for this long before restoring: the BCM sets its own start drive style first
		#define DNA_MEMORY_RESTORE_HOLD_MS 10000	//no memorizing for this long after the command: BH is still moving the selector (7 s worst case)
		extern uint8_t  dnaMemoryFunctionEnabled;	//0=disabled, 1=enabled. saved on flash (slot 33)
		extern uint8_t  dnaMemoryStyle;			//drive style to restore (0x384 codes: 0x00 N, 0x08 D, 0x10 A, 0x30 R), 0xFF=none yet
		extern volatile uint8_t dnaMemoryWakeUp;	//1=the car just woke up (set by lowConsume.c): read the setting again and arm the restore
		extern uint8_t  dnaMemoryRestoreArmed;		//1=restore at the next engine start
		extern uint32_t dnaMemoryEngineOnTime;		//when the engine was seen running, 0=not running
		extern uint32_t dnaMemoryCommandTime;		//when the restore command was sent to BH, 0=none
		extern uint8_t exhaustValvesOpenRequested; //1=the user wants the valves open, re-applied when the engine rotates again //exhaust valves memory 11/10/2026

		//pumpForce test25/07/2026 - BEGIN
		// Variabili per la sequenza UDS di forzatura pompa carburante verso ECM (ECU 0x10, ExtId tx 0x18DA10F1)
		// Macchina a stati pumpForceStateMachine:
		//   0xFF = inattivo  |  0 = attende conf. sessione (50 03)  |  1 = attende seed (67 01)
		//   2 = attende acc. sicurezza (67 02)  |  3 = invio periodico IO Control ogni 200ms
		extern uint8_t  function_pump_force_enabled;   // flag abilitazione: impostare =1 per avviare dopo 10s dal boot
		extern uint8_t  pumpForceStateMachine;          // stato corrente della macchina a stati (init 0xFF = inattivo)
		extern uint8_t  ecmSeed[4];                    // seed 4 byte big-endian ricevuto dalla ECM (risposta 67 01)
		extern uint32_t lastPumpForceMsgTime;           // timestamp ultimo msg inviato: usato per timeout (stati 0/1/2) e timer 200ms (stato 3)
		extern CAN_TxHeaderTypeDef pumpForceTxHeader;  // header CAN dedicato (ExtId=0x18DA10F1, IDE=EXT, DLC aggiornato prima di ogni tx)
		extern uint8_t  pumpForceTxData[8];            // buffer dati CAN riusato per tutti i messaggi della sequenza
		//pumpForce test25/07/2026 - END

		//readFaults 12/08/2026 - BEGIN		// Variabili per la sequenza UDS di lettura DTC dal Body ECU (ECU 0x40, ExtId tx 0x18DA40F1)
		// faultsStateMachine:
		//   0xFF=inattivo | 0=attende conf.sessione (50 03) | 1=attende ReadDTC resp
		//   2=ricezione multiframe in corso | 3=lista DTC pronta | 4=TIMEOUT display
		#define FAULTS_DTC_MAX 20
		extern uint8_t  faultsStateMachine;
		extern uint8_t  faultsDTCcount;
		extern float    brakeTravelStatus;	//brake pedal press percentage from 0x107 (raw*0.4), shown in show params //brake in show params 10/10/2026
		extern uint8_t  parkMuteBrakeSent;	//last brake state sent to C2 for park mute: 0 released, 1 pressed, 0xFF to be sent again //park mute brake from C1 10/10/2026
		extern uint16_t faultsDTCtotal;		//readFaults fix 05/10/2026 - all valid DTC in the response (faultsDTCcount keeps at most FAULTS_DTC_MAX)
		extern uint8_t  faultsDTCsubmenuIndex;
		extern uint8_t  faultsDTCbytes[FAULTS_DTC_MAX][3];
		extern uint8_t  faultsRecord[4];		//readFaults fix 05/10/2026 - DTC record being assembled (was faultsRxBuffer[90])
		extern uint8_t  faultsRecordFill;
		#define FAULTS_STATUS_MASK 0x09		//readFaults fix 05/10/2026 - DTC status bits shown: 0x01 testFailed (present now) | 0x08 confirmedDTC (stored)
		extern uint16_t faultsRxExpected;
		extern uint16_t faultsRxReceived;
		extern uint8_t  faultsRxNextSN;
		extern uint32_t faultsTimer;
		extern CAN_TxHeaderTypeDef faultsTxHeader;	//ExtId 0x18DA40F1 (BODY) or 0x18DA10F1 (ECM), set by faultsStartEcuSession //readFaults ECM 10/10/2026
		extern uint8_t  faultsTxData[8];
		#define FAULTS_ECU_BODY 0	//readFaults ECM 10/10/2026
		#define FAULTS_ECU_ECM  1	//readFaults ECM 10/10/2026
		extern uint8_t  faultsEcu;			//ECU being read: FAULTS_ECU_BODY, then FAULTS_ECU_ECM if the list is not full //readFaults ECM 10/10/2026
		extern uint8_t  faultsDTCbodyCount;	//faultsDTCbytes[0..faultsDTCbodyCount-1] come from BODY, the following ones from ECM //readFaults ECM 10/10/2026
		#define FAULTS_ECU_ABS  2	//read by C2 on its bus, collected over uart //readFaults ABS 10/10/2026
		extern uint8_t  faultsDTCecmEnd;		//faultsDTCbytes[faultsDTCbodyCount..faultsDTCecmEnd-1] come from ECM, the following ones from ABS //readFaults ABS 10/10/2026
		extern uint8_t  faultsAbsNextIndex;	//next ABS DTC (index in the list of C2) asked with C2cmdAbsFaultsGet //readFaults ABS 10/10/2026
		#define FAULTS_ABS_INBOX_LEN 4	//readFaults ABS 10/10/2026
		extern volatile uint8_t faultsAbsInbox[FAULTS_ABS_INBOX_LEN][UART_BUFFER_SIZE];	//C1cmdAbsFaultsReply messages, filled by the uart interrupt //readFaults ABS 10/10/2026
		extern volatile uint8_t faultsAbsInboxHead, faultsAbsInboxTail; //readFaults ABS 10/10/2026
		extern uint8_t  faultsResponsePending;          // readFaults fix 05/10/2026
		extern uint8_t  snifferLastFaultsState;         // readFaults debug 05/10/2026
		//readFaults 12/08/2026 - END

	#endif

	#if defined (C1baccable) || defined (C2baccable)
		//function animation lights
		extern uint8_t function_lights_animation_enabled;
		extern uint8_t lights_animation_state_machine;
		extern uint8_t parkSensorsMuteFunctionEnabled;

		//
		extern uint8_t carSteadyCounter; //how long the car has been steady, capped at 200 (=2000msec). Fed on C1 only, from 0x101

	#endif

	#if defined(C2baccable)

		//DYNO_MODE
		extern uint8_t DynoModeEnabled;
		extern uint8_t DynoStateMachine; //State machine for dyno messages sequence. frm 00 to 03 = dyno message sequence is beeing transmitted. FF= inactive
		extern uint16_t testerMsgSent;
		extern uint8_t DYNO_msg_data[5][6]; //index0=diagnostic session, index1=read status, index2=disable dyno, index3=enable dyno, index 4=tester presence
		extern CAN_TxHeaderTypeDef DYNO_msg_header;
		extern uint32_t last_sent_tester_presence_msg_time; //stores time in millisec. from last sent presence. used when dyno is enabled
		extern uint32_t DynoStateMachineLastUpdateTime; //stores time (in milliseconds from power on) when Park Assist button press was read last time
		extern uint8_t ParkAssistButtonPressCount; //stores number of times this message field was received
		extern uint8_t snifferDynoLastModeEnabled;		//dyno debug 04/10/2026
		extern uint8_t snifferDynoLastStateMachine;	//dyno debug 04/10/2026

		//FRONT_BRAKE_FORCER
		extern uint32_t last_sent_rear_brake_msg_time;

		extern CAN_TxHeaderTypeDef rearBrakeMsgHeader[4];
		extern uint8_t rearBrakeMsgData[4][8]; //from last to first we have: diag session, tester present, IO Control - Short Term Adjustment(disable front brakes) (periodic)

		extern uint8_t reverseGearActive;
		extern uint8_t parkSensorsFunctionStatus; //0=off, 1=ON active, 2=ON inactive, 3=ON disabled
		extern uint8_t parkSensorsLedStatus; //0=off, 1=continuous, 2=blink

		// Park Mute - the front chime is silenced by simulating a press of the park sensors
		// button (0x5B0) when the brake is pressed firmly while the sensors are beeping. See functions_C2baccable.c
		extern volatile uint8_t  pdc_is_beeping;		//1=front sensors in alarm (from 0x3E7)
		extern volatile uint8_t  pdc_auto_disabled;		//1=the park sensors are off because WE switched them off
		extern volatile uint8_t  requestToTogglePDC;	//1=a button press has to be simulated
		extern volatile int      pdc_send_counter;		//0=nothing in progress, 1=button pushed, waiting to release it
		extern volatile uint32_t last_pdc_shot_time;	//when the push was sent
		extern uint8_t pdcMsgData[8];
		extern CAN_TxHeaderTypeDef pdcMsgHeader;
		extern uint32_t parkMuteReverseStartTime;		//when the reverse gear was seen engaged, 0=not engaged //park mute reverse fix 13/10/2026
		extern uint32_t parkMuteLastEvaluationTime;	//last time parkMuteEvaluate() ran //park mute brake from C1 10/10/2026
		extern volatile uint8_t parkMuteBrakePressed;	//1=brake pressed, as sent by C1 (0x107 is not on the C2 bus) //park mute brake from C1 10/10/2026

		//readFaults ABS 10/10/2026 - ABS faults read by C2 for C1 (protocol in uart.h, FAULTS ABS PROTOCOL)
		// absFaultsState: 0xFF never started | 0=waits 50 03 | 1=waits ReadDTC reply | 2=multiframe | 3=list ready | 4=failed
		extern uint8_t  absFaultsState;
		extern volatile uint8_t absFaultsStartRequest;	//1=C1 asked a new reading (set by the uart interrupt)
		extern volatile uint8_t absFaultsGetIndex;		//index asked by C1 with C2cmdAbsFaultsGet, 0xFF=none (set by the uart interrupt)
		extern uint8_t  absFaultsDTCcount;				//DTC kept, at most ABS_FAULTS_DTC_MAX
		extern uint16_t absFaultsDTCtotal;				//valid DTC in the ABS answer, also beyond ABS_FAULTS_DTC_MAX
		extern uint8_t  absFaultsDTCbytes[ABS_FAULTS_DTC_MAX][3];
		extern uint8_t  absFaultsRecord[4];
		extern uint8_t  absFaultsRecordFill;
		extern uint16_t absFaultsRxExpected;
		extern uint16_t absFaultsRxReceived;
		extern uint8_t  absFaultsRxNextSN;
		extern uint8_t  absFaultsResponsePending;
		extern uint32_t absFaultsTimer;
		extern CAN_TxHeaderTypeDef absFaultsTxHeader;	//ExtId 0x18DA28F1 (ABS)
		extern uint8_t  absFaultsTxData[8];
		#define ABS_FAULTS_STATUS_MASK 0x09	//same DTC status bits as FAULTS_STATUS_MASK on C1: 0x01 testFailed | 0x08 confirmedDTC
		extern uint8_t  snifferAbsFaultsLastState;	//last absFaultsState traced (0x2300)
	#endif

	#if defined(BHbaccable)
		//DNA memory 18/10/2026 - drive style set by BH moving the DNA selector (0x256), on request of C1
		#define DNA_RESTORE_ENGINE_RUNNING_RPM 400	//below it (engine stopped) the sequence is aborted
		#define DNA_RESTORE_INPUT_MAX_AGE_MS 1000	//0x46C (style) and 0x256 (selector) must be fresh to start
		#define DNA_RESTORE_LONG_PRESS_MS 2000		//D->R: the selector is kept up for this long
		#define DNA_RESTORE_CHECK_DELAY_MS 1000		//after a sequence, the style is checked after this delay (once)
		extern volatile uint8_t dnaRestoreRequest;	//letter of the style asked by C1 ('A','N','D','R'), 0=none (set by the uart interrupt)
		extern uint8_t  dnaRestoreState;			//0=idle, 1=sequence running, 2=waiting to check the result
		extern uint8_t  dnaRestoreTarget;			//position of the wanted style: 0=A, 1=N, 2=D, 3=R
		extern uint8_t  dnaRestorePass;				//1=first sequence, 2=the one repeated after the check
		extern uint8_t  dnaRestoreShortLeft;		//short presses still to send
		extern uint8_t  dnaRestoreDir;				//byte 0 of 0x256 for the presses: 0x40 up (A->R), 0x20 down (R->A)
		extern uint8_t  dnaRestoreLong;				//1=the sequence ends with the long press D->R
		extern uint8_t  dnaRestoreSkipNext;			//1=the next 0x256 is let through (selector "not pressed")
		extern uint32_t dnaRestoreLongStart;		//when the long press started, 0=not started
		extern uint32_t dnaRestoreEndTime;			//when the sequence ended
		extern uint32_t dnaRestoreLast46CTime;		//last 0x46C received
		extern uint32_t dnaRestoreLast256Time;		//last 0x256 received
		extern uint32_t lastSentTelematic_display_info_msg_Time;
		extern uint8_t telematic_display_info_field_totalFrameNumber; //it shall be a multiple of 3 reduced by 1 (example: 3x2-1=5)
		extern uint8_t telematic_display_info_field_frameNumber; //current frame
		extern uint8_t telematic_display_info_field_infoCode;
		extern uint8_t paramsStringCharIndex; // next char to send index.
		extern CAN_TxHeaderTypeDef telematic_display_info_msg_header;
		extern uint8_t telematic_display_info_msg_data[8];
		extern uint8_t requestToSendOneFrame; //set to 1 to send one frame on dashboard

		//Message to generate sound indication (chime)
		extern uint8_t CHIME_msg_data[8];
		extern CAN_TxHeaderTypeDef CHIME_msg_header;
		extern uint8_t requestToPlayChime;
		extern uint8_t disable_odometer_blink;

	#endif

	#if defined(C2baccable) || defined(BHbaccable)
		extern FATFS fs; //filesystem
	#endif

	//ESC_TC_CUSTOMIZATOR_MASTER)
	extern uint8_t function_esc_tc_customizator_enabled; //stored in flash

	//ESC_TC_CUSTOMIZATOR_ENABLED
	//extern uint32_t LANEbuttonPressLastTimeSeen; //stores time (in milliseconds from power on) when LANE button (left stalk button) press was read last time
	//extern uint32_t LANEbutton2PressLastTimeSeen; //like previous one but for lane button on my20 cars. Stores time (in milliseconds from power on) when LANE button (left stalk button) press was read last time
	extern uint32_t LANEbuttonPressBeginTime;
	extern uint32_t LANEbuttonFirstClickTime;
	//extern uint8_t LANEbuttonPressCount; //stores number of times this message field was received
	//extern uint8_t LANEbutton2PressCount; //like previous one but for lane button on my20 cars. Stores number of times this message field was received
	extern uint8_t numberOfLaneButtonClicks; //number of times button was pressed(click)

	//PEDAL_BOOSTER_ENABLED
	extern uint8_t function_pedal_booster_enabled;

	//CLEAR_FAULTS_ENABLED
	extern uint8_t function_clear_faults_enabled; //default enabled. saved on flash
	extern uint8_t clearFaultsRequest; //if enabled, sends messages to clear faults
	extern uint32_t last_sent_clear_faults_msg;
	extern uint8_t clearFaults_msg_data[5]; //message to clear DTC
	extern CAN_TxHeaderTypeDef clearFaults_msg_header;

	//
	extern uint8_t dashboardPageStringArray[DASHBOARD_MESSAGE_MAX_LENGTH]; //it contains string to print on dashboard

	extern float currentSpeed_km_h; //current vehicle speed
	extern float previousSpeed_km_h; //store speed at previous loop
	extern uint32_t statistics_0_100_StartTime;
	extern uint32_t statistics_100_200_StartTime;

	extern uint32_t weCanSendAMessageReply; //defines last time that C2 or BH baccable received a message (used by C2 and BH baccable)
	extern uint8_t uartTxMsg[UART_BUFFER_SIZE]; // it contains string to send over uart
	extern uint32_t currentTimeMainLoopDebug; //stores current time in milliseconds, each time we enter the main loop

	extern UART_HandleTypeDef huart2; // this is the serial line between baccables

	extern uint32_t currentRpmSpeed;	//used by C1baccable
	extern uint8_t currentGear; 		//used by C1baccable and BHbaccable
										//currentGear on BH(0x3E8) and C1(0x5A8): 	0=N, 1-9=1-9, 0xD=P, 0xE=R, 0xF=Undefined
										//currentGear on C1(msg 0x2EF): 			0=N, 1-6 e 8-10=1-9, 0x7=R, 0xF=Undefined

	// Storage for status and received message buffer
	extern CAN_RxHeaderTypeDef rx_msg_header;  //msg header
	extern uint8_t rx_msg_data[8];  //msg data

	extern uint8_t msg_buf[]; //msg converted in ascii to send over usb

	extern uint8_t _4wd_disabled; //if =4 disables 4wd
	extern uint8_t front_brake_forced; //if=5 disables Front brakes
	extern uint8_t DynoModeEnabledOnMaster; //status of dyno in master board. tells if dyno is active
	extern uint32_t last_4wd_disabled_overlay_time; // 4wd constraint relax change 24/08/2026
	extern uint8_t  show_4wd_disabled_overlay;       // 4wd constraint relax change 24/08/2026
	#if defined(C1baccable)
		extern uint8_t snifferLast4wdDisabled;			//dyno debug 04/10/2026
		extern uint8_t _4wdLastDNAmode;				//last known drive style seen by fourWdOnDNAmode(), 0xFF=none yet //4wd disabler R 30/12/2026
		extern uint8_t _4wdDisableRequested;			//1=D->R seen with the car moving: the 4wd is disabled as soon as the car is steady //4wd disabler R 30/12/2026
		extern uint8_t snifferLastDynoEnabledOnMaster;	//dyno debug 04/10/2026
	#endif

	//sniffer function 24/08/2026 - BEGIN
	//raw can frames are streamed to usb cdc with a fixed 16 byte layout:
	//  byte 0     : 0xA0 | DLC          (0xA = received frame, DLC 0..8; 0xAF = frames lost marker)
	//               0xB0 | DLC          (0xB = frame sent on the bus by baccable, DLC 0..8) //sniffer tx/debug 27/09/2026
	//               0xC0 | N            (0xC = debug frame, baccable internal elaboration, N = valid values 0..2) //sniffer tx/debug 27/09/2026
	//  byte 1..3  : timestamp, 24 bit little endian (currentTime, ms)
	//  byte 4..7  : can id, 32 bit little endian
	//               debug frame: byte 4..5 = code point id (uint16 little endian), byte 6..7 = 0
	//  byte 8..15 : payload, zero padded above DLC
	//               debug frame: byte 8..11 = value 1, byte 12..15 = value 2 (uint32 little endian, 0 if unused)
	//all three high nibbles 0xA, 0xB, 0xC are valid frame starts for the receiving app's synchronization.
	//gated to C1/C2/BH only: ACT_AS_CANABLE has no menu to trigger the function and does not need the ram
	#if defined(C1baccable) || defined(C2baccable) || defined(BHbaccable)
		#define SNIFFER_FRAME_SIZE					16		//bytes per frame
		#define SNIFFER_FRAME_COUNT					64		//frames kept in ram
		#define SNIFFER_BUFFER_SIZE					(SNIFFER_FRAME_SIZE*SNIFFER_FRAME_COUNT) //1024 bytes, power of two: index wrap done with a mask
		#define SNIFFER_BUFFER_MASK					(SNIFFER_BUFFER_SIZE-1)
		#if (SNIFFER_BUFFER_SIZE & SNIFFER_BUFFER_MASK) != 0
			#error "SNIFFER_BUFFER_SIZE must be a power of two"
		#endif
		#define SNIFFER_USB_PACKET					64		//usb full speed bulk packet size: a partial chunk below this waits SNIFFER_FLUSH_TIMEOUT_MS
		#define SNIFFER_USB_CHUNK					(SNIFFER_BUFFER_SIZE/2)	//max bytes handed to the usb endpoint in one transfer, straight from the ring (no copy): the device library splits it into packets //sniffer tx/debug 04/10/2026
		#define SNIFFER_FLUSH_TIMEOUT_MS			20		//flush a partial buffer after this idle time, to keep latency low on a quiet bus
		#define SNIFFER_START_NIBBLE				0xA0	//high nibble marking the first byte of a frame received from the bus
		#define SNIFFER_TX_NIBBLE					0xB0	//high nibble marking the first byte of a frame sent on the bus by baccable //sniffer tx/debug 27/09/2026
		#define SNIFFER_DEBUG_NIBBLE				0xC0	//high nibble marking the first byte of a debug frame (baccable internal elaboration) //sniffer tx/debug 27/09/2026
		#define SNIFFER_OVERFLOW_MARKER				0xAF	//invalid DLC 15: frame carrying the number of lost frames
		#define SNIFFER_CAN_FRAMES_PER_LOOP			3		//bxCAN RX FIFO0 depth on stm32F072: never more than this pending
		//Also doubles as the disconnect timeout once the host has been seen: snifferActivationTime is refreshed on
		//every loop while the host keeps us CONFIGURED, so this is really "give up after this long without a host".
		//Sized on the slowest link in the chain: a slave (C2/BH) is only told to start when C1 sends the enable
		//message, then its own confirmation back to C1 has to wait for C1's next status poll (up to ~1260ms, see
		//uart.c), and only then is C1's sleep guard latched. 10s leaves a comfortable margin for android usb
		//enumeration on top of that polling latency. //sniffer function 24/08/2026
		#define SNIFFER_ACTIVATION_TIMEOUT_MS		10000	//if the host has not configured us within this time from activation, usb is fully powered down and we go back to being a plain baccable

		//usb suspend guard 25/10/2026 - once a host has really enumerated the ELM327 (elm327ActivationConfirmed), a
		//host side usb suspend - or an unplug: with no vbus sensing the two are indistinguishable - is tolerated for
		//this long before giving up and letting the board sleep. ONLY this confirmed-then-gone case uses the long
		//window; the initial "host never showed up" give up keeps SNIFFER_ACTIVATION_TIMEOUT_MS. It is purely a
		//battery guard against a PC that suspends an idle port: nothing else in the ordinary baccable logic depends on it.
		#define ELM327_SUSPEND_HOLD_MS				180000	//3 minutes

		extern uint8_t  snifferInUse;				//0=off, 1=on while the function is starting up or actively running. never saved on flash by itself
		extern uint8_t  snifferFunctionEnabled;		//0=off, 1=on. saved on flash (slot 31), toggled from the setup menu, applied on SAVE&EXIT and at boot/wake
		extern uint32_t snifferActivationTime;		//rolling "last time a host was seen": set when the attempt starts, then refreshed on every loop while the host keeps us CONFIGURED. drives the SNIFFER_ACTIVATION_TIMEOUT_MS give up window
		extern uint8_t  snifferActivationConfirmed;	//1 once the host has configured us during the current activation attempt: the timeout is only checked before this latches
		extern uint8_t  snifferUsbInited;			//1 once the usb has been (re)started as cdc for the sniffer. one shot, no retry: stays 1 even if the host never configures us
		extern uint8_t  snifferUsbStartRequested;	//set when the function is turned on, served by the main loop (usb bring up blocks for some ms)
		extern uint8_t  snifferUsbShutdownRequested;	//set when the function is turned off, served by the main loop (usb shutdown blocks for some ms)
		extern uint8_t  snifferRingBuffer[SNIFFER_BUFFER_SIZE];
		extern uint16_t snifferRingHead;			//write index
		extern uint16_t snifferRingTail;			//read index
		extern uint16_t snifferRingCount;			//bytes currently stored
		extern uint16_t snifferDroppedFrames;		//frames lost since last overflow marker
		extern uint32_t snifferLastFlushTime;
		extern uint16_t snifferInflightBytes;		//bytes of the ring handed to the usb endpoint and not yet confirmed sent: released by snifferFlush() when TxState clears //sniffer tx/debug 04/10/2026
		extern USBD_HandleTypeDef hUsbDeviceFS;	//declared in usb_device.c, needed to check TxState before a non blocking send

		//sniffer tx/debug 27/09/2026 - BEGIN
		//Declared here rather than in functions_Common.h because they are used from every module (can.c included),
		//and globalVariables.h is the header all of them already see.
		void snifferPushTxFrame(CAN_TxHeaderTypeDef *snifferTxHeader, uint8_t *snifferTxData);
		void snifferPushDebug(uint16_t snifferPointId, uint8_t snifferValuesCount, uint32_t snifferValue1, uint32_t snifferValue2);
		//Debug trace points: every call site passes its own hardcoded uint16_t id, to be searched in the sources while
		//reading a sniff. While the sniffer is off each one costs a single test of snifferInUse. Main loop only:
		//never use them inside an interrupt handler (uart callbacks included), the ring buffer is not interrupt safe.
		#define SNIFFER_DEBUG(id)					do{ if(snifferInUse) snifferPushDebug((id),0,0,0); }while(0)
		#define SNIFFER_DEBUG1(id,v1)				do{ if(snifferInUse) snifferPushDebug((id),1,(uint32_t)(v1),0); }while(0)
		#define SNIFFER_DEBUG2(id,v1,v2)			do{ if(snifferInUse) snifferPushDebug((id),2,(uint32_t)(v1),(uint32_t)(v2)); }while(0)
		//sniffer tx/debug 27/09/2026 - END

		#ifdef DEBUG_CAN_RX_SIMULATION
			extern uint32_t debugSimulatedMsgLastInjectTime;
			extern uint8_t debugSimulatedMsgByteCounter;
		#endif
		#ifdef DEBUG_START_SNIFFER //sniffer function 24/08/2026 - bench test with no vehicle connected
			extern uint8_t  debugSnifferAutoStarted;	//0 until the 10 second auto-start has fired once
		#endif

		#ifdef DEBUG_START_ELM327 // bench test with no vehicle connected
			extern uint8_t  debugElm327AutoStarted;	//0 until the 10 second auto-start has fired once
		#endif
	#else
		//sniffer tx/debug 27/09/2026 - no sniffer on this build: trace points compile to nothing
		#define SNIFFER_DEBUG(id)					do{ }while(0)
		#define SNIFFER_DEBUG1(id,v1)				do{ }while(0)
		#define SNIFFER_DEBUG2(id,v1,v2)			do{ }while(0)
	#endif

	//elm327 function 26/08/2026 - BEGIN
	//Same three state lifecycle as the sniffer above, with one crucial difference: the sniffer works alongside
	//the baccable, ELM327 replaces it (C1 stops decoding can and hands the inter chip serial line over to the
	//diagnostic bridge, so the dashboard stops responding). So the suspension is tied to ActivationConfirmed,
	//NOT to InUse: while we are only waiting for a host the baccable keeps working exactly as always, and if
	//no host ever shows up we simply switch the usb back off and nobody notices.
	//   elm327FunctionEnabled : preference, saved on flash (slot 32), toggled from the setup menu
	//   elm327InUse           : usb is up and we are waiting for (or talking to) a host
	//   elm327ActivationConfirmed : a host really enumerated us -> the interpreter is actually running
	#if defined(C1baccable)
		extern uint8_t  elm327FunctionEnabled;
		extern uint8_t  elm327InUse;
		extern uint32_t elm327ActivationTime;		//rolling "last time a host was seen", same meaning as snifferActivationTime
		extern uint8_t  elm327ActivationConfirmed;
		extern uint8_t  elm327UsbStartRequested;	//served by the main loop: bringing usb up blocks for some ms
	#endif
	//elm327 function 26/08/2026 - END
	//sniffer function 24/08/2026 - END

	extern uint8_t launch_assist_enabled; //if=1 assist is enabled and uses torque as trigget to release front brakes

	extern uint8_t commandsMenuEnabled; //if 0 disables the up-down buttons to change menu position

	//LOW CONSUME
	extern uint8_t lowConsumeIsActive; //0=false, 1=true
	extern uint32_t lastReceivedCanMsgTime;
	extern uint32_t lastTrigger; //temporary debug variable
	extern uint8_t tmpCounter;

	extern uint32_t allProcessorsWakeupTime;

	//ESC/TC function (common to C1,C2,BH
	extern uint8_t currentDNAmode; //0x00=Natural, 0x08=dynamic 0x10=AllWeather, 0x30=race
	extern uint8_t DNA_msg_data[8];
	extern CAN_TxHeaderTypeDef DNA_msg_header;
	extern uint32_t lastSent384;

	extern uint8_t ESCandTCinversion; //0=do't perform anything, 1=disable ESC and TSC in D,N,A modes and enable ESC and TSC in race mode//---// used when ESC_TC_CUSTOMIZATOR_ENABLED is defined (also last 2 declarations)

	//SHOW RACE MASK
	extern uint8_t function_show_race_mask;

	//PARK_MIRROR
	extern uint8_t function_park_mirror;
	extern uint8_t leftMirrorHorizontalOperativePos;	//current Operative position
	extern uint8_t leftMirrorVerticalOperativePos; 	//current Operative position
	extern uint8_t rightMirrorHorizontalOperativePos;//current Operative position
	extern uint8_t rightMirrorVerticalOperativePos;	//current Operative position
	extern uint8_t storeOperativeMirrorPosition;//get Operative Operative position boolean
	extern uint8_t leftParkMirrorVerticalPos; //Stored Park position
	extern uint8_t leftParkMirrorHorizontalPos; //Stored Park position
	extern uint8_t rightParkMirrorVerticalPos;	//Stored Park position
	extern uint8_t rightParkMirrorHorizontalPos; //Stored Park position
	extern uint8_t storeCurrentParkMirrorPosition; //Store Park mirrors position Request
	extern uint8_t parkMirrorsSteady; // park mirrors are not moving if this is =1
	extern uint8_t turnIndicator; //0= center, 1=right, 2=left
	extern uint8_t parkMirrorMsgData[8];
	extern CAN_TxHeaderTypeDef parkMirrorMsgHeader;
	extern uint32_t lastParkMirrorMsgTime;
	extern uint32_t restoreOperativeMirrorsPositionRequestTime;
	extern uint8_t restoreOperativeMirrorsPosition;
	extern uint32_t leftParkMirrorPositionRequiredRequestTime;
	extern uint8_t leftParkMirrorPositionRequired;
	extern uint32_t rightParkMirrorPositionRequiredRequestTime;
	extern uint8_t rightParkMirrorPositionRequired;
	extern uint8_t parkMirrorOperativePositionNotStored;
	extern uint32_t exitReverseTime; //@netzmark parkingMirror returning delay
	extern uint32_t neutralGearEntryTime; //park mirror - moment Neutral (currentGear==0x00) was entered, 0 when not in Neutral

	//HAS_FUNCTION_ENABLED
	extern uint8_t HAS_function_enabled;
	extern uint8_t HAS_buttonPressRequested;

	extern uint8_t neverSaved;
	extern uint8_t usbInited;

	extern uint32_t lastUartErrorCallback;

	extern uint8_t usbConnectedToSlave;
	//sniffer function 24/08/2026 - on C1 only: tracked per slave, because usbConnectedToSlave above cannot tell
	//WHICH slave reported. usbConnectedToSlave is kept as the OR of these two, so lowConsume.c needs no change.
	extern uint8_t usbConnectedToC2;
	extern uint8_t usbConnectedToBH;




#endif /* INC_GLOBALVARIABLES_H_ */
