/*
 * C1baccableFunctions.c
 *
 *  Created on: May 2, 2025
 *      Author: GauchoHP
 *      Common functions for C1baccable
 */
#include <functions_C1baccable.h>

	extern uint32_t _end;      // Fine della sezione .bss (fornito dal linker)
	extern uint32_t _estack;   // Top dello stack (fornito dal linker)
	//uint8_t tmpArr3[2]={C2BusID,C2cmdRaceMaskDefault};

#if defined(C1baccable)
	static uint8_t saveMainMenuChoices(void);

	static uint8_t pageOrder[UDS_PAGES_MAX];	//combined pages first, see page_order.h
	static uint8_t pageOrderCombined=0;
	static uint8_t udsAwaitingReply=0;

	void rebuildPageOrder(void){
		pageOrderCombined=pageOrderBuild(uds_params_array[function_is_diesel_enabled], total_pages_in_params_setup_dashboard_menu, pageOrder);
	}
	uint8_t stepShownPage(uint8_t cur, int8_t delta){
		return pageOrderStep(pageOrder, total_pages_in_params_setup_dashboard_menu, shownParamsArray, cur, delta);
	}
	uint8_t paramsSetupPage(uint8_t pos){
		return pageMenuEntry(pageOrder, total_pages_in_params_setup_dashboard_menu, pageOrderCombined, pos);
	}
	//menu order, groups and jumps: see menu_nav.h
	static uint8_t navVis[UDS_PAGES_MAX+2], navGrp[UDS_PAGES_MAX+2];
	static uint8_t mainRowShown(uint8_t row){
		switch(row){
			case 2: return function_read_faults_enabled!=0;
			case 3: return function_clear_faults_enabled!=0;
			case 5: return function_dyno_mode_master_enabled!=0;
			case 6: return function_esc_tc_customizator_enabled!=0;
			case 7: return function_front_brake_forcer_master!=0;
			case 8: return function_4wd_disabler_enabled!=0;
			case 11: return HAS_function_enabled!=0;
			case 12: return QV_exhaust_flap_function_enabled!=0;
			case 16: return function_jingle_enabled!=0;
			case 18: return function_is_diesel_enabled==0; //ECM DTC: gasoline only
			case 19: return 0; //Cold Alarm is in the setup menu now
			default: return 1;
		}
	}
	static uint8_t mainMenuVis(uint8_t row){
		for(uint8_t i=0;i<MAIN_MENU_ROWS;i++) navVis[i]=mainRowShown(mainMenuOrder[i]);
		return navFind(mainMenuOrder,MAIN_MENU_ROWS,row);
	}
	//group name shown for a moment after a strong press down
	static uint32_t navTitleUntil=0; static const char *navTitleName="";
	void menuTitleClear(void){ navTitleUntil=0; }
	static void menuTitleSet(const char *name){ navTitleName=name; navTitleUntil=currentTime+1000; if(navTitleUntil==0) navTitleUntil=1; }
	static uint8_t menuTitleSend(void){
		if(navTitleUntil==0) return 0;
		if((int32_t)(navTitleUntil-currentTime)<=0){ navTitleUntil=0; return 0; }
		navTitle(&uartTxMsg[1],DASHBOARD_MESSAGE_MAX_LENGTH,navTitleName);
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
		return 1;
	}
	//delta 1, -1: next and previous row. NAV_NEXT_GROUP: first row of the next group. NAV_HOME: Show Parameters
	uint8_t mainMenuMove(uint8_t row, int8_t delta){
		uint8_t pos=mainMenuVis(row);
		navTitleUntil=0;
		if(delta==NAV_HOME) return 1;
		if(delta==NAV_NEXT_GROUP){
			pos=navJump(mainMenuGroup,navVis,MAIN_MENU_ROWS,pos,1,1,MAIN_MENU_ROWS);
			if(mainMenuGroup[pos]) menuTitleSet(mainGroupName[mainMenuGroup[pos]]);
		}else pos=navStep(navVis,MAIN_MENU_ROWS,pos,delta);
		return mainMenuOrder[pos];
	}
	//same for the setup menu, NAV_HOME is SAVE&EXIT
	uint8_t setupMenuMove(uint8_t row, int8_t delta){
		uint8_t pos=navFind(setupMenuOrder,SETUP_MENU_ROWS,row);
		navTitleUntil=0;
		if(delta==NAV_HOME) return 0;
		if(delta==NAV_NEXT_GROUP){
			pos=navJump(setupMenuGroup,NULL,SETUP_MENU_ROWS,pos,1,1,SETUP_MENU_ROWS);
			if(setupMenuGroup[pos]) menuTitleSet(setupGroupName[setupMenuGroup[pos]]);
		}else pos=navStep(NULL,SETUP_MENU_ROWS,pos,delta);
		return setupMenuOrder[pos];
	}
	//block of a parameter page: its number of values, or for a page of one value the family of its name (first three
	//characters: OIL, BAT, Spa...), so a jump stops where a family starts
	static uint8_t pageBlock(uint8_t page){
		const uds_params_couple_element *p=&uds_params_array[function_is_diesel_enabled][page];
		uint8_t c=pageValueCount(p);
		if(c>1) return c;
		return (uint8_t)(16+(((uint8_t)p->name[0]*7u+(uint8_t)p->name[1]*3u+(uint8_t)p->name[2])%200u));
	}
	//parameter pages: first shown page of the next block (5, 4, 3, 2 values). Pages of one value: 5 to 10 pages, up to the
	//start of a family
	uint8_t jumpShownPage(uint8_t cur, int8_t dir){
		uint8_t n=total_pages_in_params_setup_dashboard_menu, pos=0;
		for(uint8_t i=0;i<n;i++){
			navVis[i]=shownParamsArray[pageOrder[i]]!=0;
			navGrp[i]=pageBlock(pageOrder[i]);
			if(pageOrder[i]==cur) pos=i;
		}
		return pageOrder[navJump(navGrp,navVis,n,pos,dir,(navGrp[pos]>=16) ? 5 : 1,10)];
	}
	//Params Setup list: same blocks, each SAVE & EXIT row is a block of its own
	uint8_t paramsMenuJump(uint8_t pos, int8_t dir){
		uint8_t n=(uint8_t)(total_pages_in_params_setup_dashboard_menu+2);
		for(uint8_t i=0;i<n;i++){
			uint8_t e=paramsSetupPage(i);
			navGrp[i]=(e==PAGE_MENU_SAVE) ? (uint8_t)(254+(i&1)) : pageBlock(e);
		}
		if(pos>=n) pos=0;
		return navJump(navGrp,NULL,n,pos,dir,(navGrp[pos]>=16 && navGrp[pos]<254) ? 5 : 1,10);
	}
	//Reset Statistics and Clear Faults ask for a second press within 3 s
	static uint8_t confirmRow=0; static uint32_t confirmTime=0;
	uint8_t menuConfirm(uint8_t row){
		if(confirmRow==row && currentTime-confirmTime<3000){ confirmRow=0; return 1; }
		confirmRow=row; confirmTime=currentTime;
		return 0;
	}
	static uint8_t udsRoundLeft=0;	//requests still to send in this period, after the one in flight
	//values the board already has cost no request. Returns the mask of the values that need one
	static uint8_t refreshNativeValues(const uds_params_couple_element *page, uint8_t count){
		uint8_t udsMask=0;
		for(uint8_t k=0;k<count;k++){
			if(single_uds_params_array[page->udsParamId[k]].reqId>0xFF) udsMask|=(uint8_t)(1u<<k);
			else dashboardParamCouple[k]=applyHold(k,getNativeParam(page->udsParamId[k]));
		}
		return udsMask;
	}
	#define UDS_REPLY_WAIT_MS 150 //a reply later than this is counted as missing
	static uint32_t udsRequestTime=0;
	static void udsRequestElement(const uds_params_couple_element *page, uint8_t el){
		currentParamElementSelection=el;
		const uds_param_single_element *rec=&single_uds_params_array[page->udsParamId[el]];
		uds_parameter_request_msg_header.ExtId=rec->reqId;
		memcpy(&uds_parameter_request_msg_data[0],&rec->reqData,rec->reqLen);
		uds_parameter_request_msg_header.DLC=rec->reqLen;
		if(rec->replyFlags & UDS_REPLY_OBD){ //OBD request: 8 bytes, padded with zeros
			memset(&uds_parameter_request_msg_data[3],0,5);
			uds_parameter_request_msg_header.DLC=8;
		}
		can_tx(&uds_parameter_request_msg_header, uds_parameter_request_msg_data); //transmit the request
		udsAwaitingReply=1;
		udsRequestTime=currentTime;
	}
	uint8_t udsPageBusy(void){ return udsAwaitingReply || udsRoundLeft; }
	static uint8_t udsReplyPending(void){ return udsAwaitingReply && currentTime-udsRequestTime<UDS_REPLY_WAIT_MS; }
	//called when the value of the element in flight has been stored: asks the next requested value of the page at once,
	//so all of them are refreshed in one period. The line is sent once, when the last one has arrived.
	void udsReplyReceived(void){
		udsAwaitingReply=0;
		const uds_params_couple_element *page=&uds_params_array[function_is_diesel_enabled][dashboardPageIndex];
		uint8_t count=pageValueCount(page);
		uint8_t udsMask=refreshNativeValues(page,count); //values from the bus: as fresh as the line
		if(udsRoundLeft){
			udsRoundLeft--;
			uint8_t next=pageNextElement(udsMask, count, currentParamElementSelection);
			if(next!=0xFF){ udsRequestElement(page,next); return; }
		}
		udsRoundLeft=0;
		sendDashboardPageToSlaveBaccable();
	}
	void resetPageValues(void){
		for(uint8_t i=0;i<PAGE_VALUES_MAX;i++) dashboardParamCouple[i]=NAN;
		udsAwaitingReply=0;
		udsRoundLeft=0;
	}
	//every choice of the setup menu, as stored. Used at start and by EXIT NO SAVE
	static void loadSetupChoices(void){
		function_smart_disable_start_stop_enabled=(uint8_t)readFromFlash(2);  //parameter2 stored in ram, so that we can get it. By default S&S is enabled
		function_led_strip_controller_enabled=(uint8_t)readFromFlash(3); //By default led is disabled
		function_shift_indicator_enabled=(uint8_t)readFromFlash(4); //By default it is disabled
		shift_threshold= (uint16_t)readFromFlash(5);
		function_ipc_my23_is_installed=	(uint8_t)readFromFlash(6);
		function_route_msg_enabled=(uint8_t)readFromFlash(7);
		function_dyno_mode_master_enabled=(uint8_t)readFromFlash(8);
		function_acc_virtual_pad_enabled=(uint8_t)readFromFlash(9);
		function_front_brake_forcer_master=(uint8_t)readFromFlash(10);
		function_4wd_disabler_enabled=(uint8_t)readFromFlash(11);
		function_remote_start_Enabled=(uint8_t)readFromFlash(12);
		function_clear_faults_enabled=(uint8_t)readFromFlash(13);
		function_esc_tc_customizator_enabled=(uint8_t)readFromFlash(14);
		function_read_faults_enabled=(uint8_t)readFromFlash(15);
		function_is_diesel_enabled=(uint8_t)readFromFlash(16);
		total_pages_in_params_setup_dashboard_menu = function_is_diesel_enabled ? total_pages_in_dashboard_menu_diesel : total_pages_in_dashboard_menu_gasoline;

		function_regeneration_alert_enabled=(uint8_t)readFromFlash(17);
		launch_torque_threshold= (uint16_t)readFromFlash(18);
		function_seatbelt_alarm_enabled= (uint16_t)readFromFlash(19);
		function_pedal_booster_enabled= (uint16_t)readFromFlash(20);
		function_disable_odometer_blink= (uint16_t)readFromFlash(21);
		function_show_race_mask= (uint16_t)readFromFlash(22);
		function_park_mirror= (uint16_t)readFromFlash(23);
		function_acc_autostart= (uint16_t)readFromFlash(24);
		function_close_windows_with_door_lock=(uint16_t)readFromFlash(25);
		function_open_windows_with_door_lock=(uint16_t)readFromFlash(26);
		HAS_function_enabled=(uint16_t)readFromFlash(27);
		QV_exhaust_flap_function_enabled=(uint16_t)readFromFlash(28);
		pedal_map_power=(int8_t)(uint8_t)readFromFlash(29);
		parkSensorsMuteFunctionEnabled=(uint8_t)readFromFlash(30);
		snifferFunctionEnabled=(uint8_t)readFromFlash(31); //sniffer function 24/08/2026
		elm327FunctionEnabled=(uint8_t)readFromFlash(32);
		dnaMemoryFunctionEnabled=(uint8_t)readFromFlash(33); //read again at every wake up, see dnaMemoryProcess() //DNA memory 18/10/2026
		warnMode=(uint8_t)readFromFlash(40); //warnings, slot 34 belongs to the jingle
		screenRefreshMode=(uint8_t)readFromFlash(41); //screen rate
		fourWdNoteMode=(uint8_t)readFromFlash(42); //4WD note
		giuliaWatchMode=(uint8_t)readFromFlash(38); giuliaColdMode=(uint8_t)readFromFlash(39); //ECM watch
		function_jingle_enabled=(uint8_t)readFromFlash(34); //jingle 28/11/2026
	}
	//EXIT NO SAVE: the stored choices come back, the other two boards are told again which functions are on
	void setupMenuReload(void){
		uint8_t wasDiesel=function_is_diesel_enabled;
		loadSetupChoices();
		if(function_is_diesel_enabled!=wasDiesel){ rebuildPageOrder(); dashboardPageIndex=stepShownPage(255,0); }
		allProcessorsWakeupTime=currentTime;
		instructSlaveBoardsTriggerEnabled=1;
	}
	void C1baccableInitCheck(){
		#ifndef DISABLE_LOW_CONSUME
			lowConsume_init();
		#endif
		immobilizerEnabled = (uint8_t)readFromFlash(1);  //parameter1 stored in ram, so that we can get it. By default Immo is enabled
		if(immobilizerEnabled) executeDashboardBlinks=2; //shows the user that the immobilizer is active (or not)
		loadSetupChoices(); //slots 2..34 and 38..42
		//started here, at boot, so that snifferInUse blocks low consume straight away: lowConsume_process() runs
		//at the top of C1baccablePeriodicCheck() and its inactivity timeout (3500ms) expires 2ms BEFORE the
		//instructSlaveBoardsTriggerEnabled block below (3502ms), so anything that only sets snifferInUse down
		//there would lose that race and C1 would sleep (and pause the inter chip uart) first.
		//The detection window itself is realigned to the slaves later, see that same block. //sniffer function 24/08/2026
		if(snifferFunctionEnabled) snifferStart();
		//elm327 function 26/08/2026 - same lifecycle, but starting it only brings the usb port up and starts the
		//detection window: the baccable keeps working normally until a host actually enumerates us (see
		//elm327CheckActivationTimeout()). The two modes share the single usb cdc port, so they are mutually
		//exclusive: the setup menu already clears one when the other is enabled, this is just the safety net.
		dnaPagesND=readFromFlash(35); //page by drive style
		dnaPagesAR=readFromFlash(36); //page by drive style
		autoScrollMode=(uint8_t)readFromFlash(37); //auto scroll
		if(elm327FunctionEnabled && snifferFunctionEnabled==0) elm327Start();
		//arise trigger to notify enabled functions to slave boards with dedicated messages,after some seconds
		allProcessorsWakeupTime=currentTime;
		instructSlaveBoardsTriggerEnabled=1;

		readShownParamsFromFlash();
		rebuildPageOrder();
		dashboardPageIndex=pageOrderStep(pageOrder, total_pages_in_params_setup_dashboard_menu, shownParamsArray, pageOrder[total_pages_in_params_setup_dashboard_menu-1], 1); //first shown page of the order
	}

	//jingle 28/11/2026 - starts the jingle with the requested number of blips (1 to 5), only with gear in Neutral or P
	//(0x2EF actual gear = 0: no gear engaged). A jingle already playing is completed, the request is ignored.
	//The first beat starts at once, then the beats follow the jingleBeats table (see jinglePlay()). //jingle rhythm 28/11/2026
	void jingleStart(uint8_t blips){
		if(blips<1 || blips>JINGLE_MAX_BLIPS) return;
		if(playMotorJingle) return; //already playing: let it finish
		if(currentGear!=0) return; //only in Neutral or P
		jingleBlipsPlaying=blips;
		jingleBeatIndex=0; //jingle rhythm 28/11/2026
		jingleBeatOn=0; //jingle rhythm 28/11/2026
		jingleStartTime=currentTime; //jingle rhythm 28/11/2026
		jingleLastMsgTime=currentTime-JINGLE_MIN_MSG_GAP_MS; //the first message can leave at once //jingle rhythm 28/11/2026
		playMotorJingle=1;
	}

	//jingle rhythm 28/11/2026 - sends the accelerator value of the jingle to schizzaForte: command '#',0xff,value,0,0,0,0,0,CRC
	//(schizzaForte forces that value, 0-255, for 500msec from the reception, then gives back the real pedal)
	static void jingleSendAccelerator(uint8_t value){
		uint8_t tmpArr0[UART1_BUFFER_SIZE]={'#',0xff,};
		tmpArr0[2]=value;
		tmpArr0[8]=calculateCRC(tmpArr0,UART1_BUFFER_SIZE); //calculate checksum
		addToUART1SendQueue(tmpArr0, 9);
		jingleLastMsgTime=currentTime;
		last_queued_serial_to_schizzaForte_msg_time=currentTime; //pedal booster restarts 400msec after the jingle end
	}

	//jingle rhythm 28/11/2026 - plays the beats: level at startMs, 0% after durationMs. Two messages are never closer than
	//JINGLE_MIN_MSG_GAP_MS: a message due earlier is delayed (the beats of the table should already respect it).
	static void jinglePlay(void){
		if(!playMotorJingle) return;
		if(jingleBlipsPlaying<1 || jingleBlipsPlaying>JINGLE_MAX_BLIPS || jingleBeatIndex>=jingleBeatsCount[jingleBlipsPlaying-1]){
			playMotorJingle=0; //never with an invalid jingle
			return;
		}
		if(currentTime-jingleLastMsgTime<JINGLE_MIN_MSG_GAP_MS) return; //too early for the next message
		const jingleBeat_t *beat=&jingleBeats[jingleBlipsPlaying-1][jingleBeatIndex];
		uint32_t elapsed=currentTime-jingleStartTime;
		if(!jingleBeatOn){
			if(elapsed>=beat->startMs){ //beat start: accelerator at the level
				jingleSendAccelerator(beat->level);
				jingleBeatOn=1;
			}
		}else{
			if(elapsed>=(uint32_t)beat->startMs+beat->durationMs){ //beat end: accelerator at 0%
				jingleSendAccelerator(0);
				jingleBeatOn=0;
				jingleBeatIndex++;
				if(jingleBeatIndex>=jingleBeatsCount[jingleBlipsPlaying-1]) playMotorJingle=0; //last beat played
			}
		}
	}

	void setSchizzaforteMap(uint8_t map){
		uint8_t tmpArr0[UART1_BUFFER_SIZE]={'#',0xb6,};

		// Schizzaforte Operative commands:
		//				First Character: #
		//				Second Character:	0x00=set Bypass map, 0x49=set All weather map, 0x92=set Natural map, 0xdb=set Dynamic map,
		//													0x24=set Race map, 0x6d=get current Map, 0xb6=define a Map
		//				Next Characters:	In case of command 0xb6(Define a Map), more 7 chars are sent:
		//													3)map to write (0x00=set Bypass map, 0x49=set All weather map, 0x92=set Natural map,
		//														0xdb=set Dynamic map, 0x24=set Race map),
		//													4)polynomialcurve[][0]
		//													5)polynomialcurve[][1]
		//													6)polynomialcurve[][2]
		//													7)polynomialcurve[][3]
		//													8)polynomialcurve[][4]
		//													9)checksum (calculated)
		// Current selected Map is sent as Reply: 0x10=Bypass, 0x59=All weather, 0xa2=Natural, 0xeb=Dynamic, 0x34=Race

		//map: 2=Bypass, 3=All Weather Map, 4=Natural Map, 5=Dynamic Map, 6=Race Map



		switch(map){
			case 3: //A map
				//prepare power amplification factor
				//input range -10+10, output range -16+16
				if (pedal_map_power >= 0){
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 1.6f+0.5f);
				}else{
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 0.6f-0.5f);
				}

				tmpArr0[2]=0x49;	//A map
				tmpArr0[3]=96+pedal_map_power_adapted;	//amplitude
				tmpArr0[4]=128;		//width
				tmpArr0[5]=154;		//position
				break;
			case 4: //N map
				//prepare power amplification factor
				//input range -10+10, output range -16+32
				if (pedal_map_power >= 0) {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 3.2f + 0.5f);
				} else {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 1.6f - 0.5f);
				}

				tmpArr0[2]=0x92;
				tmpArr0[3]=128+pedal_map_power_adapted;		//amplitude
				tmpArr0[4]=128;		//width
				tmpArr0[5]=154;		//position (corresponds on excel to around 0,2)
				break;
			case 5: //D Map
				//prepare power amplification factor
				//input range -10+10, output range -32+20
				if (pedal_map_power >= 0) {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 2.0f + 0.5f);
				} else {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 3.2f - 0.5f);
				}
				tmpArr0[2]=0xdb;
				tmpArr0[3]=192+pedal_map_power_adapted;		//amplitude
				tmpArr0[4]=128;		//width
				tmpArr0[5]=154;		//position corresponds on excel to around 0,2)
				break;
			case 6: //R map
				//prepare power amplification factor
				//input range -10+10, output range -18+24
				if (pedal_map_power >= 0) {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 2.4f + 0.5f);
				} else {
					pedal_map_power_adapted = (int8_t)(pedal_map_power * 1.8f - 0.5f);
				}
				tmpArr0[2]=0x24;
				tmpArr0[3]=230+pedal_map_power_adapted;		//amplitude
				tmpArr0[4]=128;		//width
				tmpArr0[5]=154;		//position
				break;
			case 2: //bypass
			default: //bypass
				tmpArr0[2]=0x00;
				break;
		}

		tmpArr0[8]=calculateCRC(tmpArr0,UART1_BUFFER_SIZE); //calculate checksum

		//send message
		addToUART1SendQueue(tmpArr0, 9);

	}


	//elm327 function 26/08/2026 - BEGIN
	//Only ram is touched here, so this is safe from anywhere: bringing usb up blocks for a few milliseconds and
	//is deferred to elm327UsbStartIfRequested(), exactly like snifferStart() does.
	void elm327Start(void){
		elm327InUse=1;
		elm327ActivationConfirmed=0;
		elm327ActivationTime=currentTime;	//starts the host detection window (SNIFFER_ACTIVATION_TIMEOUT_MS)
		elm327UsbStartRequested=1;
	}

	//Leaves the mode for good: interpreter off, bridge disarmed on all three chips, usb port down.
	//elm327_set_enabled(0) does all of that (see elm327.c), including usb_device_detach().
	void elm327Stop(void){
		uint8_t wasConfirmed=elm327ActivationConfirmed;
		elm327InUse=0;
		elm327ActivationConfirmed=0;
		elm327UsbStartRequested=0;
		if(wasConfirmed){
			elm327_set_enabled(0);
		}else{
			usb_device_detach(); //never confirmed: the port was only up waiting for a host, nothing else to undo
		}
		//while the mode was running we were not watching the can bus at all, so the last received message would
		//look minutes old and low consume would reset the other two chips the moment we resume. Start the
		//inactivity count from now instead.
		lastReceivedCanMsgTime=currentTime;
		//the slaves spent that time serving the bridge: resend them every function status, as after a wake up
		allProcessorsWakeupTime=currentTime;
		instructSlaveBoardsTriggerEnabled=1;
	}

	//Brings the usb port up. Called from the main loop only: usb_device_attach() waits on HAL_Delay().
	void elm327UsbStartIfRequested(void){
		if(elm327UsbStartRequested==0) return;
		elm327UsbStartRequested=0;
		usb_device_attach(); //idempotent, and it selects the elm327 descriptors on its own
	}

	//Called every main loop iteration while the function is on. Mirrors snifferCheckActivationTimeout(), but
	//the interpreter is switched on only once a host has really enumerated us: until then the baccable must
	//keep working normally, because turning ELM327 on freezes the dashboard and takes over the serial line.
	void elm327CheckActivationTimeout(void){
		if(elm327InUse==0) return;
		if(hUsbDeviceFS.dev_state==USBD_STATE_CONFIGURED){
			if(elm327ActivationConfirmed==0){
				elm327ActivationConfirmed=1;
				elm327_set_enabled(1); //only NOW the baccable steps aside and the bridge is armed
			}
			elm327ActivationTime=currentTime;
			return;
		}
		//usb suspend guard 25/10/2026 - dev_state has left CONFIGURED. If the host had already enumerated us and
		//then went quiet (a routine PC side usb suspend, or an unplug: indistinguishable here, no vbus sensing),
		//hold the mode for ELM327_SUSPEND_HOLD_MS before giving up. During the hold elm327InUse stays 1, so
		//lowConsume keeps blocking sleep on its own - no other change is needed. If instead the host never
		//configured us at all, keep the short SNIFFER_ACTIVATION_TIMEOUT_MS give up window as before.
		uint32_t graceWindow = elm327ActivationConfirmed ? ELM327_SUSPEND_HOLD_MS : SNIFFER_ACTIVATION_TIMEOUT_MS;
		if(currentTime-elm327ActivationTime<graceWindow) return; //still within the grace window
		elm327Stop(); //host never showed up, or stayed away past the guard: back to being a plain baccable
	}
	//elm327 function 26/08/2026 - END

	//exhaust valves memory 11/10/2026 - double click on the release button / menu item: toggles what the user wants.
	//With the engine running it is applied at once (QV: UDS override sequence, chinese valves: radiocontrol button);
	//with the engine off it is only remembered: C1baccablePeriodicCheck applies it as soon as the engine rotates.
	//applies exhaustValvesOpenRequested, only with the engine running (with the engine off it is applied when it rotates).
	//reassert=1: the chinese valves button is pressed even if they are believed to be already in that position (the
	//drive style may have changed while baccable could not see it) //exhaust valves DR 11/10/2026
	static void exhaustValvesApply(uint8_t reassert){
		if(currentRpmSpeed<=EXHAUST_VALVES_ENGINE_RUNNING_RPM) return; //engine off or cranking: applied when it runs //exhaust valves rpm 400 11/10/2026
		if(exhaustValvesOpenRequested){
			if(ForceQVexhaustValveOpened==0) ForceQVexhaustValveOpened=1; //start override sequence
			if(chineseValveIsOpened==0 || reassert) ChineseExhaustValveRequest='O'; //open request
		}else{
			if(ForceQVexhaustValveOpened!=0) ForceQVexhaustValveOpened=4; //return control to ecu
			if(chineseValveIsOpened || reassert) ChineseExhaustValveRequest='C'; //close request
		}
	}

	void exhaustValvesToggle(void){
		exhaustValvesOpenRequested=!exhaustValvesOpenRequested;
		SNIFFER_DEBUG2(0x2600, exhaustValvesOpenRequested, currentRpmSpeed); //exhaust valves: user toggle. v1=1 open requested, 0 close requested, v2=rpm (up to 400: only remembered, applied when the engine runs) //exhaust valves memory 11/10/2026
		exhaustValvesApply(0);
	}

	//exhaust valves DR 11/10/2026 - function value 2 ("Exhaust Flap DR"): called for every drive style message (0x384).
	//When the drive style changes the valves follow it: Dynamic or Race open, Natural or All Weather close. With the engine
	//off it is only remembered (applied when the engine rotates, see C1baccablePeriodicCheck). After the engine started
	//again (exhaustValvesReassert) the first drive style received sets the valves again even if it did not change: it may
	//have changed while baccable could not see it. The double click / menu toggle still works, until the next change.
	void exhaustValvesOnDNAmode(uint8_t mode){
		if(QV_exhaust_flap_function_enabled!=2){
			exhaustValvesDNAmode=0xFF; //when value 2 is selected, the current drive style is applied at once
			exhaustValvesReassert=0;
			return;
		}
		uint8_t wantOpen;
		if(mode==0x08 || mode==0x30) wantOpen=1;		//Dynamic, Race
		else if(mode==0x00 || mode==0x10) wantOpen=0;	//Natural, All Weather
		else return;									//unknown value: nothing changes
		if(mode==exhaustValvesDNAmode && !exhaustValvesReassert) return;
		uint8_t reassert=exhaustValvesReassert;
		exhaustValvesReassert=0;
		exhaustValvesDNAmode=mode;
		exhaustValvesOpenRequested=wantOpen;
		SNIFFER_DEBUG2(0x2603, ((uint32_t)reassert<<8)|mode, ((uint32_t)wantOpen<<16)|(currentRpmSpeed>0xFFFF ? 0xFFFF : currentRpmSpeed)); //exhaust valves: drive style applied (Exhaust Flap DR). v1=byte1 1 if re-asserted after the engine started, byte0 drive style (0x00 N, 0x08 D, 0x10 A, 0x30 R), v2=high 16 bit 1 open / 0 close, low 16 bit rpm (up to 400: only remembered)
		exhaustValvesApply(reassert);
	}

	//DNA memory 18/10/2026 - BEGIN
	//The drive style in use with the engine running is memorized (frozen below DNA_MEMORY_ENGINE_RUNNING_RPM, so the
	//style the BCM may set while the engine stops is not taken). After the car slept (wake up from low consume), at the
	//first engine start, after DNA_MEMORY_SETTLE_MS, if the drive style is not the memorized one BH is asked once to
	//set it: the DNA selector (DSCM, 0x256) is on the BH bus. Then nothing more until the car sleeps again: the user is
	//free to change the drive style, and the new choice is memorized. A stop of the Start&Stop does not arm the restore.
	static char dnaMemoryLetter(uint8_t mode){ //0x384 code -> letter sent to BH, 0 if unknown
		switch(mode){
			case 0x10: return 'A';
			case 0x00: return 'N';
			case 0x08: return 'D';
			case 0x30: return 'R';
			default:   return 0;
		}
	}

	static void dnaMemoryProcess(void){
		if(dnaMemoryWakeUp){ //the car just woke up: setting read from flash again, restore armed
			dnaMemoryWakeUp=0;
			dnaMemoryFunctionEnabled=(uint8_t)readFromFlash(33);
			dnaMemoryRestoreArmed=1;
		}
		if(!dnaMemoryFunctionEnabled){
			dnaMemoryRestoreArmed=0;
			return;
		}
		if(currentRpmSpeed<=DNA_MEMORY_ENGINE_RUNNING_RPM){ //engine off: memory frozen
			dnaMemoryEngineOnTime=0;
			return;
		}
		if(dnaMemoryEngineOnTime==0) dnaMemoryEngineOnTime=currentTime;
		uint8_t letter=dnaMemoryLetter(currentDNAmode);
		if(dnaMemoryRestoreArmed){
			if(currentTime-dnaMemoryEngineOnTime<DNA_MEMORY_SETTLE_MS) return; //the BCM is still setting its start drive style
			dnaMemoryRestoreArmed=0; //one attempt only for each wake up
			char wanted=dnaMemoryLetter(dnaMemoryStyle);
			if(wanted && letter && dnaMemoryStyle!=currentDNAmode){
				uint8_t tmpArr[3]={BhBusID,BHcmdDnaMemoryRestore,(uint8_t)wanted};
				addToUARTSendQueue(tmpArr, 3);
				dnaMemoryCommandTime=currentTime;
				SNIFFER_DEBUG2(0x2800, dnaMemoryStyle, currentDNAmode); //DNA memory: restore requested to BH. v1=memorized style, v2=current style (0x00 N, 0x08 D, 0x10 A, 0x30 R)
			}else{
				SNIFFER_DEBUG2(0x2801, dnaMemoryStyle, currentDNAmode); //DNA memory: nothing to restore (same style, or none memorized). v1=memorized style (0xFF none), v2=current style
			}
			return;
		}
		if(dnaMemoryCommandTime){
			if(currentTime-dnaMemoryCommandTime<DNA_MEMORY_RESTORE_HOLD_MS) return; //BH is moving the selector: intermediate styles are not memorized
			dnaMemoryCommandTime=0;
		}
		if(letter) dnaMemoryStyle=currentDNAmode;
	}
	//DNA memory 18/10/2026 - END

	//background requests of the watchdogs. Runs with the engine on, also with the menu hidden.
	//One request per GW_SLOT_MS, placed between two requests of the page on screen.
	static uint8_t gwStarved=0;
	void giuliaWatchPeriodic(void){
		static uint32_t stopMs=0; static uint8_t hadRun=0;
		if(engineOnSinceMoreThan5seconds<500 || function_is_diesel_enabled){ if(gwRunning) stopMs=currentTime; gwRunning=0; return; }
		if(!gwRunning){ gwEngineStart(&gw,currentTime,stopMs,hadRun); hadRun=1; gwRunning=1; } //a Start&Stop pause keeps the state
		gwStarved=0;
		if(giuliaWatchMode==GW_MODE_OFF) return;
		if(faultsStateMachine!=0xFF || clearFaultsRequest || elm327ActivationConfirmed) return; //another UDS user owns the engine ECU
		gwStarved=gwOverdue(&gw,currentTime,giuliaWatchMode); //a slow ECU keeps the page asking all the time: the page skips one round
		uint32_t since=currentTime-last_sent_uds_parameter_request_Time;
		const uint32_t period=screenRefreshPeriodMs(screenRefreshMode); //the screen period below
		if(since<GW_GUARD_MS || (since+GW_GUARD_MS>period && since<period+50)) return; //too close to the page request
		if(udsReplyPending()) return; //a reply for the page is on its way: no second request to the ECU on top of it
		uint8_t item=gwNextItem(&gw,currentTime,giuliaWatchMode);
		if(item==GW_ITEM_NONE) return;
		static CAN_TxHeaderTypeDef h={.IDE=CAN_ID_EXT, .RTR=CAN_RTR_DATA, .ExtId=0x18DA10F1, .DLC=4};
		uint8_t d[8];
		h.DLC=gwBuildRequest(&gw,item,d);
		can_tx(&h,d);
	}

	//a frame from the engine ECU: feed the watchdogs. giuliaWarnUpdate() shows what is active
	void giuliaWatchOnEcmFrame(void){
		if(!gwRunning || faultsStateMachine!=0xFF) return; //while Read Faults runs the replies are its own
		gwOnReply(&gw,rx_msg_data,rx_msg_header.DLC,currentTime,currentSpeed_km_h,gwColdLimit(giuliaColdMode));
	}

	void C1baccablePeriodicCheck(){
		#ifndef DISABLE_LOW_CONSUME
			lowConsume_process();
		#endif
		dnaMemoryProcess(); //DNA memory 18/10/2026

		if(QV_exhaust_flap_function_enabled){

			// Timeout management for chinese valves radiocontrol
			if (exhaustValveMosfetCommandTime) {
				if(currentTime - exhaustValveMosfetCommandTime > 1000){ //if timeout has passed
					HAL_GPIO_WritePin(Q10mosfet, GPIO_PIN_RESET); //open the transistor (release the button)
					HAL_GPIO_WritePin(Q11mosfet, GPIO_PIN_RESET); //open the transistor (release the button)
					exhaustValveMosfetCommandTime = 0;
				}
			}

			// if a request to press the button on the radiocontrol was made
			if (ChineseExhaustValveRequest){ //O=open, C=close, 0x00=none
			    HAL_GPIO_WritePin(Q10mosfet_Port,(ChineseExhaustValveRequest == 'O') ? Q10mosfet_Pin : Q11mosfet_Pin,GPIO_PIN_SET); //close transistor (press button)
			    chineseValveIsOpened = (ChineseExhaustValveRequest == 'O'); //store valves status
			    exhaustValveMosfetCommandTime = currentTime; //store time when button was pressed
			    ChineseExhaustValveRequest = 0; //mark the request as executed
			}

			// if valve was open and engine had been shutted off
			if (chineseValveIsOpened && currentRpmSpeed == 0){
			    HAL_GPIO_WritePin(Q11mosfet, GPIO_PIN_SET); //close transistor
			    exhaustValveMosfetCommandTime = currentTime; //store time when button was pressed
			    chineseValveIsOpened = 0; //update valves status
			}

			//exhaust valves memory 11/10/2026 - with the engine off the valves are closed (above for the chinese valves, in
			//the QV sequence below), so that no message is sent on the bus with the car off, but exhaustValvesOpenRequested
			//is kept: as soon as the engine rotates again the valves are opened again. The chinese valves wait for the
			//radiocontrol button of the closing to be released (exhaustValveMosfetCommandTime==0).
			//exhaust valves DR 11/10/2026 - engine started again: with value 2 the next drive style received sets the valves
			//(open or close) again, and the restore below waits for it (no opening on an old drive style)
			//exhaust valves rpm 400 11/10/2026 - "running" above EXHAUST_VALVES_ENGINE_RUNNING_RPM (not while cranking), "stopped"
			//only at rpm 0, as the closing above: between 1 and 400 rpm nothing changes (no toggling around the threshold)
			if (currentRpmSpeed > EXHAUST_VALVES_ENGINE_RUNNING_RPM && !exhaustValvesEngineRunning){
				exhaustValvesEngineRunning = 1;
				if (QV_exhaust_flap_function_enabled == 2) exhaustValvesReassert = 1;
			}
			if (currentRpmSpeed == 0) exhaustValvesEngineRunning = 0;

			if (exhaustValvesOpenRequested && currentRpmSpeed > EXHAUST_VALVES_ENGINE_RUNNING_RPM && !exhaustValvesReassert){ //exhaust valves DR 11/10/2026
				if (ForceQVexhaustValveOpened == 0){
					ForceQVexhaustValveOpened = 1; //start override sequence
					SNIFFER_DEBUG1(0x2601, currentRpmSpeed); //exhaust valves: QV override (re)started, the user wants them open. v1=rpm //exhaust valves memory 11/10/2026
				}
				if (chineseValveIsOpened == 0 && ChineseExhaustValveRequest == 0 && exhaustValveMosfetCommandTime == 0){
					ChineseExhaustValveRequest = 'O'; //open request
					SNIFFER_DEBUG1(0x2602, currentRpmSpeed); //exhaust valves: chinese valves open button pressed, the user wants them open. v1=rpm //exhaust valves memory 11/10/2026
				}
			}


			switch(ForceQVexhaustValveOpened){
				case 1: //send connection request
				case 2: //send presence
				case 3: //overwrite param
				case 4: //return control to ECU
					if(currentTime-lastSentQVexhaustValveMsgTime>500){ //each 500msec send a message
						if(currentRpmSpeed==0) ForceQVexhaustValveOpened=4; //return control to ecu
						onboardLed_blue_on();
						//onboardLed_red_on();
						can_tx(&forceQVexhaustValveMsgHeader[ForceQVexhaustValveOpened-1], forceQVexhaustValveMsgData[ForceQVexhaustValveOpened-1]); //send connect message
						lastSentQVexhaustValveMsgTime=currentTime;
						switch(ForceQVexhaustValveOpened){
							case 1: //connection request was sent
							case 2: //presence was sent
								ForceQVexhaustValveOpened++; //prepare to send next
								break;
							case 3: //param overwrite was sent
								ForceQVexhaustValveOpened--; //prepare to send tester presence
								break;
							case 4: //return control to ECU was sent
								ForceQVexhaustValveOpened=0; //sequence end
								break;
							default:  //we will never come here
								break;
						}

					}
					break;
				default: //do nothing
					break;
			}

		}

		if(ESCandTCinversion){
			if(currentRpmSpeed==0) ESCandTCinversion=0;
			if((currentTime-lastSent384)>50){
				lastSent384=currentTime;
				DNA_msg_data[1] = (DNA_msg_data[1] & ~0x7C) | 0x30;  //set Race mode (0x30) to show on IPC the race screen
				//uint8_t tmpCounter=(DNA_msg_data[6] & 0x0F)+1;
				//if(tmpCounter>0x0F) tmpCounter=0;
				//DNA_msg_data[6]= (DNA_msg_data[6] & 0xF0) | tmpCounter;   //increment counter
				DNA_msg_data[7]=calculateCRC(DNA_msg_data,DNA_msg_header.DLC); //update CRC
				can_tx((CAN_TxHeaderTypeDef *)&DNA_msg_header, DNA_msg_data); //transmit the modified packet
			}
		}


		if(instructSlaveBoardsTriggerEnabled){
			if((currentTime-allProcessorsWakeupTime)>TIMING__C1____DELAY_BEFORE_SERIAL_INSTRUCT_OF_C2BH_AFTER_OTHER_CHIP_WAKE_MS){
				//onboardLed_red_blink(5);
				instructSlaveBoardsTriggerEnabled=0; //avoid to return here


				//send messages to slave boards
				uint8_t tmpArr0[2]={C2_Bh_BusID,C2_Bh_cmdFunction_ESC_TC_Enabled};
				if(!function_esc_tc_customizator_enabled) tmpArr0[1]=C2_Bh_cmdFunction_ESC_TC_Disabled;
				addToUARTSendQueue(tmpArr0, 2);

				//send messages to slave boards
				uint8_t tmpArr1[3]={C2_Bh_BusID,C2_Bh_cmdSetPedalBoostStatus,function_pedal_booster_enabled};
				addToUARTSendQueue(tmpArr1, 3);

				//send the message to BH to inform about the status of the function disable_odometer_blink
				uint8_t tmpArr2[2]={BhBusID,BHcmdOdometerBlinkDefault};
				if(function_disable_odometer_blink) tmpArr2[1]=BHcmdOdometerBlinkDisable;
				addToUARTSendQueue(tmpArr2, 2);

				//Now let's inform the C2 Baccable
				uint8_t tmpArr3[2]={C2BusID,C2cmdRaceMaskDefault};
				if(function_show_race_mask) tmpArr3[1]=C2cmdShowRaceMask;
				addToUARTSendQueue(tmpArr3, 2);

				//Now let's inform the BH Baccable
				uint8_t tmpArr4[2]={BhBusID,BHcmdFunctParkMirrorDisabled};
				if(function_park_mirror) tmpArr4[1]=BHcmdFunctParkMirrorEnabled;
				addToUARTSendQueue(tmpArr4, 2);

				//notify to C2 and BH HAS function status
				uint8_t tmpArr5[2]={C2_Bh_BusID,C2_Bh_cmdFunctHAS_Disabled};
				if(HAS_function_enabled) tmpArr5[1]=C2_Bh_cmdFunctHAS_Enabled;
				addToUARTSendQueue(tmpArr5, 2);

				//notify to C2 the park sensors mute function status
				uint8_t tmpArr6[2]={C2BusID,C2cmdFunctParkSensorsMuteDisabled};
				if(parkSensorsMuteFunctionEnabled) tmpArr6[1]=C2cmdFunctParkSensorsMuteEnabled;
				addToUARTSendQueue(tmpArr6, 2);
				parkMuteBrakeSent=0xFF; //C2 may have just woken up: the next 0x107 sends it the brake state again //park mute brake from C1 10/10/2026

				//notify to C2 and BH the sniffer function status //sniffer function 24/08/2026
				uint8_t tmpArr7[2]={C2_Bh_BusID,C2_Bh_cmdSnifferDisabled};
				if(snifferFunctionEnabled){
					tmpArr7[1]=C2_Bh_cmdSnifferEnabled;
					//restart our own host detection window from this instant, so it runs alongside the one the
					//slaves are starting right now on receiving this very message, instead of being measured from
					//our own earlier boot: otherwise C1 would give up (and allow sleep, pausing the inter chip
					//uart) while a slave is still legitimately waiting for its host. snifferInUse is already 1
					//since boot - see C1baccableInitCheck() - so this does not affect the sleep guard at all.
					snifferActivationTime=currentTime; //sniffer function 24/08/2026
				}
				addToUARTSendQueue(tmpArr7, 2);
			}
		}

		if(function_led_strip_controller_enabled==1){
			//don't act as canable. One USB port pin is used to control leds.
			vuMeterInit(); //initialize leds strip controller - this is called many times to divide the operations on more loops
			if(ledsStripIsOn){ //if the strip is on,
				if(currentTime-timeSinceLastReceivedAcceleratorMessage>10000 ){ //if no can interesting message for 10 seconds,  shutdown the leds to save energy
					shutdownLedsStrip();
					ledsStripIsOn=0; //entriamo solo una volta
				}
			}
		}

		//dyno debug 04/10/2026 - 4wd and dyno status changes, detected here in the main loop: _4wd_disabled is written by the
		//menu, the engine off logic and the sequence below, DynoModeEnabledOnMaster by the uart rx interrupt (no tracing allowed there)
		if(_4wd_disabled!=snifferLast4wdDisabled){
			SNIFFER_DEBUG2(0x2300, snifferLast4wdDisabled, ((uint32_t)function_4wd_disabler_enabled<<8)|_4wd_disabled); //4wd: status changed. v1=old, v2=new (byte1=function enabled, byte0=_4wd_disabled; 1 = ECU reset loop running) //dyno debug 04/10/2026
			snifferLast4wdDisabled=_4wd_disabled;
		}
		if(DynoModeEnabledOnMaster!=snifferLastDynoEnabledOnMaster){
			SNIFFER_DEBUG2(0x2301, DynoModeEnabledOnMaster, _4wd_disabled); //4wd: dyno status reported by C2 changed. v1=new dyno status, v2=current _4wd_disabled //dyno debug 04/10/2026
			snifferLastDynoEnabledOnMaster=DynoModeEnabledOnMaster;
		}

		faultsAbsProcess(); //ABS faults sent by C2 for Read Faults //readFaults ABS 10/10/2026
		//readFaults debug 05/10/2026 - read faults state changes, detected here in the main loop (start from menu, timeout, end, exit)
		if(faultsStateMachine!=snifferLastFaultsState){
			SNIFFER_DEBUG2(0x2500, snifferLastFaultsState, faultsStateMachine); //read faults: state changed. v1=old, v2=new (0xFF idle, 0 session, 1 ReadDTC, 2 multiframe, 3 list ready, 4 TIMEOUT) //readFaults debug 05/10/2026
			snifferLastFaultsState=faultsStateMachine;
		}

		if(function_4wd_disabler_enabled==1){
			if(_4wd_disabled>0){
				uint8_t tempDeltaTime=0;
				if(_4wd_disabled>1) tempDeltaTime=70;
				if(currentTime-last_sent_drive_train_msg_time>30+tempDeltaTime){ //enter here once each 100msec, then each 30msec
					last_sent_drive_train_msg_time=currentTime;
					onboardLed_blue_on();
					can_tx(&driveTrainControlModuleResetMsgHeader[_4wd_disabled-1], driveTrainControlModuleResetMsgData[_4wd_disabled-1]); //send drive train control module message
					if(_4wd_disabled>1) _4wd_disabled--;
				}
			}
		}

		if(executeDashboardBlinks>0){ //if we shall execute a blink to give a feedback to the user
			if(currentTime-last_sent_dashboard_blink_msg_time>500){ //enter here once each halfsecond
				last_sent_dashboard_blink_msg_time=currentTime;//return here after half second
				//change the message
				if(executeDashboardBlinks % 2==0){ //select one time reduced brightness and one time high brightness, so that in any condition the change is visible on the dashboard
					dashboardBlinkMsgData[4]=0x00; //max bright
				}else{
					dashboardBlinkMsgData[4]=0xF0; //reduced bright
				}
				executeDashboardBlinks = executeDashboardBlinks -1 ;//decrease blinks counter
				onboardLed_blue_on();
				//send the message
				can_tx(&dashboardBlinkMsgHeader, dashboardBlinkMsgData);
			}
		}


		if(immobilizerEnabled){
			//the following it is used only by IMMOBILIZER functionality
			if(floodTheBus){ //WHEN THIS IS ACTIVATED, THE THIEF WILL NOT BE ABLE TO CONNECT TO RFHUB, AND CAR WILL NOT SWITCH ON.
				if(currentTime-floodTheBusLastTimeSent>10){
					can_tx(&panicAlarmStartMsgHeader[0], panicAlarmStartMsgData[0]); //sends the message on can bus that resets the connection to RFHUB
					floodTheBusLastTimeSent=currentTime;
				}

				if(!panicAlarmActivated){ //if panic alarm is not activated, we shall activate it after 1 second (1 second to avoid stop and start simultaneous)
					if(currentTime-floodTheBusStartTime>1000){
						for (uint8_t i=0;i<15;i++){
							can_tx(&panicAlarmStartMsgHeader[1], panicAlarmStartMsgData[1]);
						}
						can_tx(&panicAlarmStartMsgHeader[2], panicAlarmStartMsgData[2]);
						panicAlarmActivated=1;
					}
				}
				if(currentTime-floodTheBusStartTime>10000){ //if the bus is flooded since 10 seconds, stop flooding it
					floodTheBus=0; //stop flooding
					//stop the panic alarm
					for (uint8_t i=0;i<15;i++){
						can_tx(&panicAlarmStartMsgHeader[1], panicAlarmStartMsgData[1]);
					}
					can_tx(&panicAlarmStartMsgHeader[2], panicAlarmStartMsgData[2]);
					panicAlarmActivated=0;
				}


			}
		}

		if(function_smart_disable_start_stop_enabled){
			if(startAndStopEnabled){
				if(currentTime>10000){ //first 10 seconds don't do anything to avoid to disturb other startup functions or immobilizer
					if(engineOnSinceMoreThan5seconds>=500){ //if motor is on since at least 5 seconds

						if(startAndstopCarStatus==0){//if start & stop was found disabled in car, we don't need to do anything. Avoid to enter here; We enter here in example if board is switched when the car is running and S&S was still manually disabled by the pilot
							startAndStopEnabled=0;
							requestToDisableStartAndStop=0;
						}else{
							if(lastTimeStartAndstopDisablerButtonPressed==0){ //first time we arrive here, go inside
								requestToDisableStartAndStop=1;
							}
						}
					}
				}
			}
		}

		/*
		if(seatbeltAlarmDisabled==0xff ){ //if the status is unknown
			if(engineOnSinceMoreThan5seconds>=200){ //if motor is on since at least 2 seconds
				//get the status of the seatbelt alarm

				uds_parameter_request_msg_header.ExtId=0x18DA60F1;
				uds_parameter_request_msg_data[0]=0x03;
				uds_parameter_request_msg_data[1]=0x22;
				uds_parameter_request_msg_data[2]=0x55;
				uds_parameter_request_msg_data[3]=0xA0;
				uds_parameter_request_msg_header.DLC=4;
				can_tx(&uds_parameter_request_msg_header, uds_parameter_request_msg_data); //transmit the request
				seatbeltAlarmDisabled=0xfe; //status is in aquisition
				seatbeltAlarmStatusRequestTime=currentTime;
				last_sent_uds_parameter_request_Time=currentTime;
			}
		}
		*/

		if(((seatbeltAlarmDisabled==0xfe) || (seatbeltAlarmDisabled==0x10) || (seatbeltAlarmDisabled==0x20) || (seatbeltAlarmDisabled==0x11) || (seatbeltAlarmDisabled==0x21)) && (currentTime-seatbeltAlarmStatusRequestTime>10000)){ //if operations in progress but timeout was reached
			seatbeltAlarmDisabled=0xff;//return to unknown status
		}


		if(((seatbeltAlarmDisabled==1) || (seatbeltAlarmDisabled==0xff) ) && (function_seatbelt_alarm_enabled==1)){ //the alarm is disabled (or unknown) and the use wants to enable it
			if(engineOnSinceMoreThan5seconds>=200){
				//request to enable Seatbelt Alarm
				//send diag session request
				uds_parameter_request_msg_header.ExtId=0x18DA60F1;
				uds_parameter_request_msg_data[0]=0x02;
				uds_parameter_request_msg_data[1]=0x10;
				uds_parameter_request_msg_data[2]=0x03;
				uds_parameter_request_msg_header.DLC=3;
				can_tx(&uds_parameter_request_msg_header, uds_parameter_request_msg_data); //transmit the diag session request

				seatbeltAlarmDisabled=0x20; //request to enable SeatBelt alarm in progress(send write param)
				seatbeltAlarmStatusRequestTime=currentTime;
				last_sent_uds_parameter_request_Time=currentTime;
			}
		}

		if((seatbeltAlarmDisabled==0 || seatbeltAlarmDisabled==0xff)  && function_seatbelt_alarm_enabled==0){ //alarm is enabled (or unknown) and user wants to disable it
			if(engineOnSinceMoreThan5seconds>=200){
				//request to disable Seatbelt Alarm
				//send diag session request
				uds_parameter_request_msg_header.ExtId=0x18DA60F1;
				uds_parameter_request_msg_data[0]=0x02;
				uds_parameter_request_msg_data[1]=0x10;
				uds_parameter_request_msg_data[2]=0x03;
				uds_parameter_request_msg_header.DLC=3;
				can_tx(&uds_parameter_request_msg_header, uds_parameter_request_msg_data); //transmit the diag session request

				seatbeltAlarmDisabled=0x10; //request to disable SeatBelt alarm in progress(send write param)
				seatbeltAlarmStatusRequestTime=currentTime;
				last_sent_uds_parameter_request_Time=currentTime;
			}
		}

		//jingle 28/11/2026 - while the jingle is playing it owns the serial line toward schizzaForte (one message each 400msec,
		//constant period): pedal booster messages are suspended and restart by themselves when the jingle ends
		if(function_pedal_booster_enabled && !playMotorJingle){ //if enabled, communicate with schizzaForte each 250msec
			if(currentRpmSpeed<400) currentSchizzaforteMap='-'; //if engine is stopped. Forget the pedal map setting, so that baccable will be forced to set it again on schizzaforte

			if(function_pedal_booster_enabled==8){ // Kids Limiter
				// Independent check 1: ensure map A with minimum power is active (handles boot and any drift)
				if(currentRpmSpeed>400 && currentSchizzaforteMap!='A'){
					if((currentTime-last_queued_serial_to_schizzaForte_msg_time)>(4*TIMING__C1____SCHIZZAFORTE_SERIAL_TIMEOUT_REPLY_MS)){
						last_queued_serial_to_schizzaForte_msg_time=currentTime;
						int8_t saved_pedal_map_power=pedal_map_power;
						pedal_map_power=-10;
						setSchizzaforteMap(3); //A map with minimum power
						pedal_map_power=saved_pedal_map_power;
					}
				}
				// Independent check 2: override throttle to 0 when RPM or speed exceed thresholds
				uint32_t kidsRpmLimit = function_is_diesel_enabled ? 3000 : 4000;
				if((currentRpmSpeed>kidsRpmLimit || currentSpeed_km_h>100.0f) && currentRpmSpeed>400){
					if((currentTime-last_queued_serial_to_schizzaForte_msg_time)>400){
						last_queued_serial_to_schizzaForte_msg_time=currentTime;
						uint8_t kidsLimMsg[UART1_BUFFER_SIZE]={'#',0xff,0x00,0,0,0,0,0,0};
						kidsLimMsg[8]=calculateCRC(kidsLimMsg,UART1_BUFFER_SIZE);
						addToUART1SendQueue(kidsLimMsg, 9);
					}
				}
			}else{
				if(mapCommandNotApplied() && (currentRpmSpeed>400)){ //only if the map command was not correctly received and engine is on
					if((currentTime - last_queued_serial_to_schizzaForte_msg_time)>(4 * TIMING__C1____SCHIZZAFORTE_SERIAL_TIMEOUT_REPLY_MS) ){
						last_queued_serial_to_schizzaForte_msg_time=currentTime; //avoid to Return Here

						if(function_pedal_booster_enabled==1){ // 1=Auto: set map according to DNA selector
							//function_pedal_booster_enabled: 0=disabled, 1=Automatic Map, 2=Bypass, 3=All Weather Map, 4=Natural Map, 5=Dynamic Map, 6=Race Map, 7=Hybrid Align, 8=Kids Limiter
							switch(currentDNAmode){
								case 0x00: //Natural
									setSchizzaforteMap(4);
									break;
								case 0x08: //Dynamic
									setSchizzaforteMap(5);
									break;
								case 0x10: //All Weather
									setSchizzaforteMap(3);
									break;
								case 0x30: //Race
									setSchizzaforteMap(6);
									break;
								default:
									setSchizzaforteMap(2); //bypass
							}
						}else if(function_pedal_booster_enabled==7){ // 7=Hybrid Align: N map in A/N/D, Race map in Race
							if(currentDNAmode==0x30){
								setSchizzaforteMap(6); //Race map when DNA is in Race
							}else{
								setSchizzaforteMap(4); //Natural map when DNA is in A, N or D
							}
						}else{
							setSchizzaforteMap(function_pedal_booster_enabled); //direct map for values 2-6
						}
					}
				}
			}
		}

		//jingle 28/11/2026 - the old stop conditions (drive style not Natural, engine off) are removed: the only safety rule is
		//Neutral or P to start the jingle (see jingleStart()); once started the jingle is always completed (it lasts few seconds)
		jinglePlay(); //jingle rhythm 28/11/2026 - beats of the jingleBeats table


		{ //main menu choices: one write, 5 s after the last change, engine stopped (a page erase stalls the cpu)
			static uint32_t saveAskedAt;
			if(settingsSaveRequested==1){ settingsSaveRequested=2; saveAskedAt=currentTime; }
			if(settingsSaveRequested==2 && currentRpmSpeed<400 && currentTime-saveAskedAt>=5000){ settingsSaveRequested=0; saveMainMenuChoices(); }
		}
		warningsAndPagesPeriodic(); //warnings, chime, page by drive style, auto scroll

		if(shutdownDashboardMenuRequestTime>0){
			if(currentTime-shutdownDashboardMenuRequestTime>39000){
				baccableDashboardMenuVisible=0; //stop sending params request when motor is off
				clearDashboardBaccableMenu(); //ripulisci la stringa
				baccabledashboardMenuWasVisible=1; //allows the menu to automatically turn on when motor rotates
				shutdownDashboardMenuRequestTime=0; //avoid to return here
			}
		}
		giuliaWatchPeriodic(); //ECM watch
		//send a parameter request each xx msec if dashboard menu shall be visible
		//baccableDashboardMenuVisible=1; //force menu always on, just for debug
		if((currentTime-last_sent_uds_parameter_request_Time>screenRefreshPeriodMs(screenRefreshMode)) && baccableDashboardMenuVisible ){
			last_sent_uds_parameter_request_Time=currentTime;


			switch(dashboard_menu_indent_level){
				case 0: //main menu
					sendMainDashboardPageToSlaveBaccable();
					break;
				case 1:
					if(main_dashboardPageIndex==1){ //we are in show params submenu
						clearFaultsRequest=0; //ensure we don't perform more tasks simoultaneously
						const uds_params_couple_element *page=&uds_params_array[function_is_diesel_enabled][dashboardPageIndex];
						uint8_t count=pageValueCount(page);
						uint8_t udsMask=refreshNativeValues(page,count);
						//the requested values are asked one after the other inside the period: the first here, each next one when
						//the reply arrives (udsReplyReceived). After a missing reply the period starts from the next value.
						uint8_t next=pageNextElement(udsMask, count, currentParamElementSelection);
						if(next==0xFF){
							sendDashboardPageToSlaveBaccable();  //Send params to BH board
						}else if(gwStarved && !(udsAwaitingReply && currentTime-udsRequestTime<UDS_REPLY_WAIT_MS)){
							//the ECM watch has waited too long behind this page: no request in this period, the watch sends its own
							sendDashboardPageToSlaveBaccable();
						}else if(udsAwaitingReply && currentTime-udsRequestTime<UDS_REPLY_WAIT_MS){
							//a slow ECU: its reply is still on the way. The line shows what arrived, the round goes on
							//when the reply comes, no second request is sent on top of the first.
							sendDashboardPageToSlaveBaccable();
						}else{
							if(udsAwaitingReply) sendDashboardPageToSlaveBaccable(); //no reply: show what arrived
							udsRoundLeft=0;
							for(uint8_t k=0;k<count;k++) if(udsMask & (1u<<k)) udsRoundLeft++;
							udsRoundLeft--; //the one asked now
							udsRequestElement(page,next);
						}
					}

					if(main_dashboardPageIndex==9){
						sendSetupDashboardPageToSlaveBaccable();
					}
					if(main_dashboardPageIndex==10){
						sendParamsSetupDashboardPageToSlaveBaccable();
					}
					if(main_dashboardPageIndex==2){ //readFaults 12/08/2026
						// Timeout stati attesa 0/1/2: 2 secondi senza risposta dalla ECU in lettura (BODY o ECM) //readFaults ECM 10/10/2026
						if(faultsStateMachine < 3){
							// readFaults fix 05/10/2026 - dopo un 7F xx 78 (responsePending) la ECU ha fino a P2*server (5 s) per rispondere
							//readFaults ABS 10/10/2026 - ABS: C2 is asked about once a second (processUART), and answers 'B' while reading
							uint32_t faultsTimeout = (faultsEcu==FAULTS_ECU_ABS) ? 5000 : (faultsResponsePending ? 5000 : 2000);
							if(currentTime - faultsTimer > faultsTimeout){
								SNIFFER_DEBUG2(0x2507, faultsStateMachine, faultsResponsePending); //read faults: timeout, no reply from the ECU being read (BODY or ECM, see 0x2509). v1=state, v2=1 if waiting after responsePending //readFaults debug 05/10/2026
								faultsEcuEnded(1); // BODY: TIMEOUT display. ECM: list with the BODY faults //readFaults ECM 10/10/2026
							}
						}
						// Stato 4 TIMEOUT: dopo 1 secondo ritorna al menu principale
						if(faultsStateMachine == 4){
							if(currentTime - faultsTimer > 1000){
								faultsStateMachine = 0xFF;
								dashboard_menu_indent_level = 0;
							}
						}
						sendMainDashboardPageToSlaveBaccable(); // aggiorna display (WAIT / DTC / TIMEOUT)
					}
					break;
				default:
					break; //unexpected
			}
		}

		//pumpForce test25/07/2026 - BEGIN
		// -----------------------------------------------------------------------
		// PUMP FORCE — Innesco sequenza UDS e invio periodico IO Control
		//
		// Abilitato da function_pump_force_enabled = 1.
		// Dopo 10 secondi dal boot (currentTime > 10000) la macchina a stati viene
		// avviata inviando una richiesta di sessione diagnostica estesa (10 03) all'ECM.
		// Le risposte ECM (50 03, 67 01, 67 02, 7F) sono gestite in processingExtendedMessage.c
		// che aggiorna pumpForceStateMachine e preimposta pumpForceTxHeader/pumpForceTxData.
		//
		// In stato 3 (accesso sicurezza concesso): invia 2F 50 11 03 FF ogni 200ms.
		// Timeout negli stati 0/1/2: se non arriva risposta entro 500ms → abort senza retry.
		// In caso di errore o timeout: function_pump_force_enabled rimane =1 ma
		// pumpForceStateMachine va a 0xFF (inattivo) → nessun re-invio automatico.
		// -----------------------------------------------------------------------
		if (function_pump_force_enabled) {

			// Innesco iniziale: prima esecuzione dopo 10s, macchina ferma (stato 0xFF) per test
			/*
			if (pumpForceStateMachine == 0xFF && currentTime > 10000) {
				// Apri sessione diagnostica estesa con l'ECM: invia DiagnosticSessionControl 10 03
				pumpForceTxHeader.DLC = 3;
				pumpForceTxData[0] = 0x02; // PCI: single frame, 2 byte dati
				pumpForceTxData[1] = 0x10; // SID: DiagnosticSessionControl
				pumpForceTxData[2] = 0x03; // sessionType: extendedDiagnosticSession
				can_tx(&pumpForceTxHeader, pumpForceTxData);
				pumpForceStateMachine = 0;           // attendi risposta 50 03 dalla ECM
				lastPumpForceMsgTime = currentTime;  // timestamp di inizio per calcolo timeout
			}
			*/

			// Timeout handshake (stati 0, 1, 2): se non arriva risposta entro 500ms → abbandona
			// Il booleano function_pump_force_enabled NON viene reimpostato (nessun retry)
			if (pumpForceStateMachine < 3 && pumpForceStateMachine != 0xFF) {
				if (currentTime - lastPumpForceMsgTime > 500) {
					pumpForceStateMachine = 0xFF; // timeout: sequenza abortita definitivamente
				}
			}

			// Stato 3: accesso sicurezza concesso → invia IO Control ogni 200ms
			// pumpForceTxHeader (DLC=6) e pumpForceTxData ([05,2F,50,11,03,FF,...])
			// sono stati impostati in processingExtendedMessage.c alla transizione 2→3
			if (pumpForceStateMachine == 3) {
				if (currentTime - lastPumpForceMsgTime >= 200) {
					can_tx(&pumpForceTxHeader, pumpForceTxData); // 2F 50 11 03 FF
					lastPumpForceMsgTime = currentTime;
				}
			}
		}
		//pumpForce test25/07/2026 - END
	}

	//verifies if message sent to schizzaforte was correctly applied
	uint8_t mapCommandNotApplied(void){

		switch(function_pedal_booster_enabled){
			case 0: //0=disabled
				//return 0; //not required to set map
				break;
			case 1: //1=Automatic Map
				switch(currentDNAmode){
					case 0x00: //Natural
						if(currentSchizzaforteMap=='N') return 0; //map applied
						break;
					case 0x08: //Dynamic
						if(currentSchizzaforteMap=='D') return 0; //map applied
						break;
					case 0x10: //All Weather
						if(currentSchizzaforteMap=='A') return 0; //map applied
						break;
					case 0x30: //Race
						if(currentSchizzaforteMap=='R') return 0; //map applied
						break;
					default:
						//
				}

				break;
			case 2: //2=Bypass
				if(currentSchizzaforteMap=='B') return 0; //map applied
				break;
			case 3: //3=All Weather Map
				if(currentSchizzaforteMap=='A') return 0; //map applied
				break;
			case 4: //4=Natural Map
				if(currentSchizzaforteMap=='N') return 0; //map applied
				break;
			case 5: //5=Dynamic Map
				if(currentSchizzaforteMap=='D') return 0; //map applied
				break;
			case 6: //6=Race Map
				if(currentSchizzaforteMap=='R') return 0; //map applied
				break;
			case 7: //7=Hybrid Align: N map for A/N/D, Race map for Race
				if(currentDNAmode==0x30){ //Race
					if(currentSchizzaforteMap=='R') return 0; //map applied
				}else{ //A, N, D → Natural map
					if(currentSchizzaforteMap=='N') return 0; //map applied
				}
				break;
			case 8: //8=Kids Limiter: throttle override, map shall be bypass
				if(currentSchizzaforteMap=='B') return 0; //map applied
			default:
				//return 1; //not correctly applied
		}

		return 1; //not correctly applied
	}

	void sendMainDashboardPageToSlaveBaccable(){
		uint8_t tmpStrLen=0;
		uartTxMsg[0]= BhBusIDparamString; UART_TX_CLEAR_TAIL();//first char shall be a # to talk with slave canable connected to BH can bus
		char tmpfloatString[5]; //temp array

		// 4WD disabled overlay management // 4wd constraint relax change 24/08/2026
		// writes go straight into uartTxMsg (the transient send buffer), never into
		// dashboard_main_menu_array: that array is persistent menu label storage, and many
		// switch cases below only patch a few characters or none at all, so overwriting a
		// whole row there would permanently corrupt that page's label after the overlay clears
		if(fourWdOverlay(currentTime, function_4wd_disabler_enabled && _4wd_disabled>0, fourWdNoteMode)){ //3 s, then 1 s every minute
			memset(&uartTxMsg[1], ' ', DASHBOARD_MESSAGE_MAX_LENGTH);
			memcpy(&uartTxMsg[1], ">>4WD DISABLED<<", 16);
			addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
			return;
		}

		if(dashboard_menu_indent_level==0 && menuTitleSend()) return; //group name after a jump
		if(dashboard_menu_indent_level==0 && warnOverlay(currentTime,&uartTxMsg[1])){ //warning over the main menu
			addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
			return;
		}
		if(dashboard_menu_indent_level==0 && confirmRow && confirmRow==main_dashboardPageIndex && currentTime-confirmTime<3000){
			memset(&uartTxMsg[1], ' ', DASHBOARD_MESSAGE_MAX_LENGTH);
			memcpy(&uartTxMsg[1], "RES again=confirm", 17);
			addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
			return;
		}

		//update records if required
		switch(main_dashboardPageIndex){
			case 2: //READ_FAULTS_ENABLED //readFaults 12/08/2026
				if(function_read_faults_enabled==1 && dashboard_menu_indent_level==1){
					static const char hx[16]={'0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F'};
					memset(dashboard_main_menu_array[2], ' ', DASHBOARD_MESSAGE_MAX_LENGTH);
					switch(faultsStateMachine){
						case 0: case 1: case 2: // in attesa risposta BODY o ECM //readFaults ECM 10/10/2026
							dashboard_main_menu_array[2][0]='W';
							dashboard_main_menu_array[2][1]='A';
							dashboard_main_menu_array[2][2]='I';
							dashboard_main_menu_array[2][3]='T';
							break;
						case 3: // lista DTC disponibile
							if(faultsDTCcount==0){
								dashboard_main_menu_array[2][0]='N';
								dashboard_main_menu_array[2][1]='O';
								dashboard_main_menu_array[2][2]=' ';
								dashboard_main_menu_array[2][3]='F';
								dashboard_main_menu_array[2][4]='A';
								dashboard_main_menu_array[2][5]='U';
								dashboard_main_menu_array[2][6]='L';
								dashboard_main_menu_array[2][7]='T';
								dashboard_main_menu_array[2][8]='S';
							}else{
								uint8_t b0=faultsDTCbytes[faultsDTCsubmenuIndex][0];
								uint8_t b1=faultsDTCbytes[faultsDTCsubmenuIndex][1];
								uint8_t b2=faultsDTCbytes[faultsDTCsubmenuIndex][2];
								// readFaults fix 05/10/2026 - DTC in formato SAE J2012, come negli strumenti di diagnosi:
								// "BODY B10AA-4A 1/2". I 2 bit alti del primo byte danno la lettera (P/C/B/U), i 2 successivi
								// la prima cifra, poi 3 cifre esadecimali; il terzo byte e' il tipo di guasto (FTB) dopo il
								// trattino. Prima si mostravano i 3 byte grezzi ("BODY 90AA4A").
								static const char dtcLetter[4]={'P','C','B','U'};
								// readFaults ECM 10/10/2026 - prefisso della ECU: i primi faultsDTCbodyCount guasti sono del BODY, i
								// successivi dell'ECM. "ENGINE " non ci sta nei 18 caratteri insieme al contatore: sul display
								// standard si usa "ECM" (allineato a "BODY", codice dalla colonna 5), sul display grande "ENGINE".
								#if DASHBOARD_MESSAGE_MAX_LENGTH >= 24
									static const char ecmPrefix[]="ENGINE ";
								#else
									static const char ecmPrefix[]="ECM  ";
								#endif
								static const char bodyPrefix[]="BODY ";
								static const char absPrefix[]="ABS  "; //readFaults ABS 10/10/2026
								const char* prefix=(faultsDTCsubmenuIndex<faultsDTCbodyCount) ? bodyPrefix : ((faultsDTCsubmenuIndex<faultsDTCecmEnd) ? ecmPrefix : absPrefix);
								uint8_t c=0; // colonna corrente
								while(prefix[c]){ dashboard_main_menu_array[2][c]=prefix[c]; c++; }
								dashboard_main_menu_array[2][c++]=dtcLetter[b0>>6];
								dashboard_main_menu_array[2][c++]=(char)('0'+((b0>>4)&0x3));
								dashboard_main_menu_array[2][c++]=hx[b0&0xF];
								dashboard_main_menu_array[2][c++]=hx[b1>>4];
								dashboard_main_menu_array[2][c++]=hx[b1&0xF];
								dashboard_main_menu_array[2][c++]='-';
								dashboard_main_menu_array[2][c++]=hx[b2>>4];
								dashboard_main_menu_array[2][c++]=hx[b2&0xF];
								// Contatore dopo uno spazio (colonna 14 con BODY/ECM; la riga ha 18 caratteri): "n/m" per n da 1 a 9 ("9/40" = 4
								// caratteri), solo "n" da 10 in poi ("10/40" non ci starebbe). m e' il totale dei guasti validi
								// nella risposta, anche oltre i FAULTS_DTC_MAX della lista: con 40 guasti si scorre da 1/40 a 20
								// e si sa che ce ne sono altri. Oltre 99 si mostra 99 (non ci sono altri caratteri).
								uint8_t n=(uint8_t)(faultsDTCsubmenuIndex+1);
								uint8_t m=(faultsDTCtotal>99)?99:(uint8_t)faultsDTCtotal;
								uint8_t pos=(uint8_t)(c+1); //readFaults ECM 10/10/2026
								if(n<10){
									dashboard_main_menu_array[2][pos++]=(char)('0'+n);
									dashboard_main_menu_array[2][pos++]='/';
									if(m>=10) dashboard_main_menu_array[2][pos++]=(char)('0'+m/10);
									dashboard_main_menu_array[2][pos]=(char)('0'+m%10);
								}else{
									dashboard_main_menu_array[2][pos++]=(char)('0'+n/10);
									dashboard_main_menu_array[2][pos]=(char)('0'+n%10);
								}
							}
							break;
						case 4: // TIMEOUT
							dashboard_main_menu_array[2][0]='T';
							dashboard_main_menu_array[2][1]='I';
							dashboard_main_menu_array[2][2]='M';
							dashboard_main_menu_array[2][3]='E';
							dashboard_main_menu_array[2][4]='O';
							dashboard_main_menu_array[2][5]='U';
							dashboard_main_menu_array[2][6]='T';
							break;
						default:
							break;
					}
				}else if(dashboard_menu_indent_level==0){
					//readFaults fix 05/10/2026 - while reading, WAIT / DTC / TIMEOUT are written into this very row of the main
					//menu: back on the main menu (RES, timeout, end of list) the row kept the last DTC shown instead of the
					//menu entry. Put the label back whenever the main menu is shown.
					static const uint8_t readFaultsLabel[]={'R','e','a','d',' ','F','a','u','l','t','s'};
					memset(dashboard_main_menu_array[2], ' ', DASHBOARD_MESSAGE_MAX_LENGTH);
					memcpy(dashboard_main_menu_array[2], readFaultsLabel, sizeof(readFaultsLabel));
				}
				break;
			case 3:
				if(function_clear_faults_enabled==1){
					if(clearFaultsRequest>0){
						memcpy(dashboard_main_menu_array[main_dashboardPageIndex], "WAIT...     ", 12);
						commandsMenuEnabled=0; //disable menu movement
					}else{
						memcpy(dashboard_main_menu_array[main_dashboardPageIndex], "Clear Faults", 12); //same look as the other entries (was "CLEAR FAULTS") 25/10/2026
						commandsMenuEnabled=1; //enable menu movement
					}
				}
				break;
			case 4: //immo
				if(immobilizerEnabled){
					dashboard_main_menu_array[main_dashboardPageIndex][14]='N'; //on
					dashboard_main_menu_array[main_dashboardPageIndex][15]=' ';
				}else{
					dashboard_main_menu_array[main_dashboardPageIndex][14]='F'; //off
					dashboard_main_menu_array[main_dashboardPageIndex][15]='F';
				}
				break;
			case 5: //dyno
				if(printStopTheCar>0){
					printStopTheCar--;
					uint8_t stopTheCarMsg[13]={BhBusIDparamString,'S','T','O','P',' ','T','H','E',' ','C','A','R'};
					addToUARTSendQueue(stopTheCarMsg, 13);//print message "stop the car"
					return;
				}
				break;
			case 6: //ESC/TC
				break;
			case 7: //front brake
				if(printStopTheCar>0){
					printStopTheCar--;
					uint8_t stopTheCarMsg[13]={BhBusIDparamString,'S','T','O','P',' ','T','H','E',' ','C','A','R'};
					addToUARTSendQueue(stopTheCarMsg, 13);//print message "stop the car"
					return;
				}

				if(printEnableDyno>0){
				printEnableDyno--;
					uint8_t enableDynoMsg[12]={BhBusIDparamString,'E','N','A','B','L','E',' ','D','Y','N','O'};
					addToUARTSendQueue(enableDynoMsg, 12);//print message "Enable Dyno"
					return;
				}
				//update the string
				if(front_brake_forced==0){
					//update text {'F','r','o','n','t',' ','B','r','a','k','e',' ','N','o','r','m','a','l' },
					dashboard_main_menu_array[main_dashboardPageIndex][0]='F';
					dashboard_main_menu_array[main_dashboardPageIndex][1]='r';
					dashboard_main_menu_array[main_dashboardPageIndex][2]='o';
					dashboard_main_menu_array[main_dashboardPageIndex][3]='n';
					dashboard_main_menu_array[main_dashboardPageIndex][4]='t';
					dashboard_main_menu_array[main_dashboardPageIndex][5]=' ';
					dashboard_main_menu_array[main_dashboardPageIndex][6]='B';
					dashboard_main_menu_array[main_dashboardPageIndex][7]='r';
					dashboard_main_menu_array[main_dashboardPageIndex][8]='a';
					dashboard_main_menu_array[main_dashboardPageIndex][9]='k';
					dashboard_main_menu_array[main_dashboardPageIndex][10]='e';
					dashboard_main_menu_array[main_dashboardPageIndex][11]=' ';
					dashboard_main_menu_array[main_dashboardPageIndex][12]='N'; //normal
					dashboard_main_menu_array[main_dashboardPageIndex][13]='o'; //
					dashboard_main_menu_array[main_dashboardPageIndex][14]='r'; //
					dashboard_main_menu_array[main_dashboardPageIndex][15]='m';
					dashboard_main_menu_array[main_dashboardPageIndex][16]='a';
					dashboard_main_menu_array[main_dashboardPageIndex][17]='l';
				}else{
					if(launch_assist_enabled==1){
						if(torque>50){ //assist active and torque greather than minimum threshold. the minimum thr allows to view the menu "...assist" before the following string is printed
							//prepare variables

							//show torque
							dashboard_main_menu_array[main_dashboardPageIndex][0]='L';
							dashboard_main_menu_array[main_dashboardPageIndex][1]='a';
							dashboard_main_menu_array[main_dashboardPageIndex][2]='u';
							dashboard_main_menu_array[main_dashboardPageIndex][3]='n';
							dashboard_main_menu_array[main_dashboardPageIndex][4]='c';
							dashboard_main_menu_array[main_dashboardPageIndex][5]='h';
							dashboard_main_menu_array[main_dashboardPageIndex][6]=' ';

							floatToStr(tmpfloatString,(float)torque,0,4);
							switch(strlen(tmpfloatString)){
								case 1:
									dashboard_main_menu_array[main_dashboardPageIndex][7]=' ';
									dashboard_main_menu_array[main_dashboardPageIndex][8]=' ';
									dashboard_main_menu_array[main_dashboardPageIndex][9]=tmpfloatString[0];
									break;
								case 2:
									dashboard_main_menu_array[main_dashboardPageIndex][7]=' ';
									dashboard_main_menu_array[main_dashboardPageIndex][8]=tmpfloatString[0];
									dashboard_main_menu_array[main_dashboardPageIndex][9]=tmpfloatString[1];
									break;
								default:
									dashboard_main_menu_array[main_dashboardPageIndex][7]=tmpfloatString[0];
									dashboard_main_menu_array[main_dashboardPageIndex][8]=tmpfloatString[1];
									dashboard_main_menu_array[main_dashboardPageIndex][9]=tmpfloatString[2];
									break;
							}

							dashboard_main_menu_array[main_dashboardPageIndex][10]='N';
							dashboard_main_menu_array[main_dashboardPageIndex][11]='m';
							dashboard_main_menu_array[main_dashboardPageIndex][12]='/';

							floatToStr(tmpfloatString,(float)launch_torque_threshold,0,4);
							if(strlen(tmpfloatString)==2){
								dashboard_main_menu_array[main_dashboardPageIndex][13]=' ';
								dashboard_main_menu_array[main_dashboardPageIndex][14]=tmpfloatString[0];
								dashboard_main_menu_array[main_dashboardPageIndex][15]=tmpfloatString[1];
							}else{
								dashboard_main_menu_array[main_dashboardPageIndex][13]=tmpfloatString[0];
								dashboard_main_menu_array[main_dashboardPageIndex][14]=tmpfloatString[1];
								dashboard_main_menu_array[main_dashboardPageIndex][15]=tmpfloatString[2];
							}

							dashboard_main_menu_array[main_dashboardPageIndex][16]='N';
							dashboard_main_menu_array[main_dashboardPageIndex][17]='m';
						}else{
							//update text
							dashboard_main_menu_array[main_dashboardPageIndex][0]='F';
							dashboard_main_menu_array[main_dashboardPageIndex][1]='r';
							dashboard_main_menu_array[main_dashboardPageIndex][2]='o';
							dashboard_main_menu_array[main_dashboardPageIndex][3]='n';
							dashboard_main_menu_array[main_dashboardPageIndex][4]='t';
							dashboard_main_menu_array[main_dashboardPageIndex][5]=' ';
							dashboard_main_menu_array[main_dashboardPageIndex][6]='B';
							dashboard_main_menu_array[main_dashboardPageIndex][7]='r';
							dashboard_main_menu_array[main_dashboardPageIndex][8]='a';
							dashboard_main_menu_array[main_dashboardPageIndex][9]='k';
							dashboard_main_menu_array[main_dashboardPageIndex][10]='e';
							dashboard_main_menu_array[main_dashboardPageIndex][11]=' ';
							dashboard_main_menu_array[main_dashboardPageIndex][12]='A'; //assist (launch control)
							dashboard_main_menu_array[main_dashboardPageIndex][13]='s'; //
							dashboard_main_menu_array[main_dashboardPageIndex][14]='s'; //
							dashboard_main_menu_array[main_dashboardPageIndex][15]='i';
							dashboard_main_menu_array[main_dashboardPageIndex][16]='s';
							dashboard_main_menu_array[main_dashboardPageIndex][17]='t';
						}
					}else{ //launch assist not enabled
						//update text
						dashboard_main_menu_array[main_dashboardPageIndex][0]='F';
						dashboard_main_menu_array[main_dashboardPageIndex][1]='r';
						dashboard_main_menu_array[main_dashboardPageIndex][2]='o';
						dashboard_main_menu_array[main_dashboardPageIndex][3]='n';
						dashboard_main_menu_array[main_dashboardPageIndex][4]='t';
						dashboard_main_menu_array[main_dashboardPageIndex][5]=' ';
						dashboard_main_menu_array[main_dashboardPageIndex][6]='B';
						dashboard_main_menu_array[main_dashboardPageIndex][7]='r';
						dashboard_main_menu_array[main_dashboardPageIndex][8]='a';
						dashboard_main_menu_array[main_dashboardPageIndex][9]='k';
						dashboard_main_menu_array[main_dashboardPageIndex][10]='e';
						dashboard_main_menu_array[main_dashboardPageIndex][11]=' ';
						dashboard_main_menu_array[main_dashboardPageIndex][12]='F'; //forced
						dashboard_main_menu_array[main_dashboardPageIndex][13]='o'; //
						dashboard_main_menu_array[main_dashboardPageIndex][14]='r'; //
						dashboard_main_menu_array[main_dashboardPageIndex][15]='c';
						dashboard_main_menu_array[main_dashboardPageIndex][16]='e';
						dashboard_main_menu_array[main_dashboardPageIndex][17]='d';
					}
				}
				break;
			case 8: //4wd
				if(printStopTheCar>0){
					printStopTheCar--;
					uint8_t stopTheCarMsg[13]={BhBusIDparamString,'S','T','O','P',' ','T','H','E',' ','C','A','R'};
					addToUARTSendQueue(stopTheCarMsg, 13);//print message "stop the car"
					return;
				}
				//nothing to do
				break;
			case 18:{ //"ECM DTC --- NEW --"
				uint8_t *r=dashboard_main_menu_array[18];
				if(!gwRunning || !(gw.have&(1<<GW_ITEM_DTC))){ memcpy(&r[8], gw.dtcOff && gwRunning ? "n/a" : "---", 3); r[16]='-'; r[17]='-'; }
				else{
					uint16_t n=gw.dtcCount>999 ? 999 : gw.dtcCount, m=(uint16_t)(gw.dtcCount-gw.dtcBase); if(m>99) m=99;
					r[8]=n>99 ? (uint8_t)('0'+n/100) : ' '; r[9]=n>9 ? (uint8_t)('0'+(n/10)%10) : ' '; r[10]=(uint8_t)('0'+n%10);
					r[16]=m>9 ? (uint8_t)('0'+m/10) : ' '; r[17]=(uint8_t)('0'+m%10);
				}
				break;}
			case 19: //"Cold Alarm 75"
				if(gwColdLimit(giuliaColdMode)){ dashboard_main_menu_array[19][11]=(uint8_t)('0'+gwColdLimit(giuliaColdMode)/10); dashboard_main_menu_array[19][12]=(uint8_t)('0'+gwColdLimit(giuliaColdMode)%10); dashboard_main_menu_array[19][13]=0xB0; dashboard_main_menu_array[19][14]='C'; }
				else memcpy(&dashboard_main_menu_array[19][11],"OFF ",4);
				break;
			case 15: //Max Hold: update ON/OFF text
				memcpy(&dashboard_main_menu_array[15][10], maxHold_enabled==0 ? "OFF" : (maxHold_enabled==1 ? "MAX" : "MIN"), 3);
				break;
			case 20: //page bound to the drive style in use
				dnaPageMenuText(dashboard_main_menu_array[20]);
				break;
			case 17: //auto scroll
				memcpy(&dashboard_main_menu_array[17][12], autoScrollMode==1 ? "3s " : (autoScrollMode==2 ? "5s " : (autoScrollMode==3 ? "10s" : "OFF")), 3);
				break;
			default:
				//nothing to do
				break;
		}

		//add string to record
		switch(main_dashboardPageIndex){
			case 0:
				tmpStrLen=strlen(FW_VERSION);
				if(tmpStrLen>DASHBOARD_MESSAGE_MAX_LENGTH) tmpStrLen=DASHBOARD_MESSAGE_MAX_LENGTH;
				memcpy(&uartTxMsg[1],FW_VERSION,tmpStrLen);
				if (tmpStrLen < DASHBOARD_MESSAGE_MAX_LENGTH) { //if required pad with spaces
					memset(&uartTxMsg[1+tmpStrLen], ' ', UART_BUFFER_SIZE-(1+tmpStrLen)); //set to zero remaining chars
				}
				break;
			default:
				memcpy(&uartTxMsg[1], dashboard_main_menu_array[main_dashboardPageIndex],UART_BUFFER_SIZE-1);
				break;
		}
		#if DASHBOARD_MESSAGE_MAX_LENGTH>=24
			if(dashboard_menu_indent_level==0 && main_dashboardPageIndex!=0){ //position in the list, the title row is not counted
				uint8_t idx, cnt, pos=mainMenuVis(main_dashboardPageIndex);
				navPosition(NULL,navVis,MAIN_MENU_ROWS,pos,&idx,&cnt);
				if(idx>1) navTail(&uartTxMsg[19],' ',(uint8_t)(idx-1),(uint8_t)(cnt-1));
			}
		#endif



		//send to slave baccable
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);

	}

	void sendSetupDashboardPageToSlaveBaccable(){
		//uint8_t tmpStrLen=0;
		uartTxMsg[0]= BhBusIDparamString; UART_TX_CLEAR_TAIL();//first char shall be a # to talk with slave canable connected to BH can bus

		char tmpfloatString[5]; //temp array for shift and launch threshods
		if(warnCriticalActive() && warnOverlay(currentTime,&uartTxMsg[1])){ addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE); return; } //a critical warning is shown in every menu
		if(menuTitleSend()) return; //group name after a jump
		//update records if required
		switch(setup_dashboardPageIndex){
			case 0: //{'S','A','V','E','&','E','X','I','T',},
				break;
			case 1: //{'[',' ',']','S','t','a','r','t','&','S','t','o','p'},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_smart_disable_start_stop_enabled];
				break;
			case 2: //{'[',' ',']','-','-','-','-','-','-','-','-','-','-','-',},
				floatToStr(tmpfloatString,(float)launch_torque_threshold,0,4);
				if(strlen(tmpfloatString)==2){
					dashboard_setup_menu_array[setup_dashboardPageIndex][13]=' ';
					dashboard_setup_menu_array[setup_dashboardPageIndex][14]=tmpfloatString[0];
					dashboard_setup_menu_array[setup_dashboardPageIndex][15]=tmpfloatString[1];
				}else{
					dashboard_setup_menu_array[setup_dashboardPageIndex][13]=tmpfloatString[0];
					dashboard_setup_menu_array[setup_dashboardPageIndex][14]=tmpfloatString[1];
					dashboard_setup_menu_array[setup_dashboardPageIndex][15]=tmpfloatString[2];
				}


				break;
			case 3: //{'[',' ',']','L','e','d',' ','C','o','n','t','r','o','l','l','e','r',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_led_strip_controller_enabled];
				break;
			case 4: //{'[',' ',']','S','h','i','f','t',' ','I','n','d','i','c','a','t','o','r'},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_shift_indicator_enabled];
				break;
			case 5: //{'S','h','i','f','t',' ','R','P','M',' ','3','0','0','0',},
				floatToStr(tmpfloatString,(float)shift_threshold,0,5);
				dashboard_setup_menu_array[setup_dashboardPageIndex][10]=tmpfloatString[0];
				dashboard_setup_menu_array[setup_dashboardPageIndex][11]=tmpfloatString[1];
				dashboard_setup_menu_array[setup_dashboardPageIndex][12]=tmpfloatString[2];
				dashboard_setup_menu_array[setup_dashboardPageIndex][13]=tmpfloatString[3];
				break;
			case 6: //{'[',' ',']','M','y','2','3',' ','I','P','C', },
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_ipc_my23_is_installed];
				break;
			case 7: //{'O',' ',' ','R','e','g','e','n','.',' ','A','l','e','r','t',' ',' ',' '},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_regeneration_alert_enabled];
				break;
			case 8: //{'O',' ',' ','S','e','a','t','b','e','l','t',' ','A','l','a','r','m',' '},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_seatbelt_alarm_enabled];
				break;
			case 9: //{'[',' ',']','R','o','u','t','e',' ','M','e','s','s','a','g','e','s', },
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_route_msg_enabled];
				break;
			case 10: //{'[',' ',']','E','S','C','/','T','C',' ','C','u','s','t','o','m','.',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_esc_tc_customizator_enabled];
				break;
			case 11: //{'[',' ',']','D','y','n','o',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_dyno_mode_master_enabled];
				break;
			case 12: //{'[',' ',']','A','C','C',' ','V','i','r','t','u','a','l',' ','P','a','d'},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_acc_virtual_pad_enabled];
				break;
			case 13: //{'[',' ',']','B','r','a','k','e','s',' ','O','v','e','r','r','i','d','e'},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_front_brake_forcer_master];
				break;
			case 14: //{'[',' ',']','4','W','D',' ','D','i','s','a','b','l','e','r',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_4wd_disabler_enabled];
				break;
			case 15: //{'[',' ',']','C','l','e','a','r',' ','F','a','u','l','t','s',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_clear_faults_enabled];
				break;
			case 16: //{'[',' ',']','R','e','a','d',' ',' ','F','a','u','l','t','s',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_read_faults_enabled];
				break;
			case 17: //{'[',' ',']','R','e','m','o','t','e',' ','S','t','a','r','t',},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_remote_start_Enabled];
				break;
			case 18: //{'Ø',' ',' ','D','i','e','s','e','l',' ',' ',' ','P','a','r','a','m','s'},
				if(function_is_diesel_enabled){
					dashboard_setup_menu_array[setup_dashboardPageIndex][3] ='D';
					dashboard_setup_menu_array[setup_dashboardPageIndex][4] ='i';
					dashboard_setup_menu_array[setup_dashboardPageIndex][5] ='e';
					dashboard_setup_menu_array[setup_dashboardPageIndex][6] ='s';
					dashboard_setup_menu_array[setup_dashboardPageIndex][7] ='e';
					dashboard_setup_menu_array[setup_dashboardPageIndex][8] ='l';
					dashboard_setup_menu_array[setup_dashboardPageIndex][9] =' ';
					dashboard_setup_menu_array[setup_dashboardPageIndex][10]=' ';
				}else{
					dashboard_setup_menu_array[setup_dashboardPageIndex][3] ='G';
					dashboard_setup_menu_array[setup_dashboardPageIndex][4] ='a';
					dashboard_setup_menu_array[setup_dashboardPageIndex][5] ='s';
					dashboard_setup_menu_array[setup_dashboardPageIndex][6] ='o';
					dashboard_setup_menu_array[setup_dashboardPageIndex][7] ='l';
					dashboard_setup_menu_array[setup_dashboardPageIndex][8] ='i';
					dashboard_setup_menu_array[setup_dashboardPageIndex][9] ='n';
					dashboard_setup_menu_array[setup_dashboardPageIndex][10]='e';
				}
				break;
			case 19: //odometer blink
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_disable_odometer_blink];
				break;
			case 20: //{'[',' ',']','P','e','d','a','l',' ','B','o','o','s','t','e','r'},
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!function_pedal_booster_enabled]; // double ! coerces to bool
				switch(function_pedal_booster_enabled){
					case 0: //off
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='o';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]='o';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='s';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]='t';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='e';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='r';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';


						break;
					case 1: //Auto
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='A';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]='u';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='t';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='o';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 2: //Bypass
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='B';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]='y';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='p';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='a';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='s';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='s';
						break;
					case 3: //All Weather Map
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='A';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='M';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='a';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='p';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 4: //Natural Map
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='N';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='M';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='a';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='p';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 5: //Dynamic Map
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='D';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='M';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='a';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='p';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 6: //Race Map
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='R';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='M';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='a';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='p';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 7: //Hybrid Align
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='H';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]='y';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='b';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='r';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]='i';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='d';
						break;
					case 8: //Kids Limiter
						dashboard_setup_menu_array[setup_dashboardPageIndex][10]='.';
						dashboard_setup_menu_array[setup_dashboardPageIndex][11]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][12]='K';
						dashboard_setup_menu_array[setup_dashboardPageIndex][13]='i';
						dashboard_setup_menu_array[setup_dashboardPageIndex][14]='d';
						dashboard_setup_menu_array[setup_dashboardPageIndex][15]='s';
						dashboard_setup_menu_array[setup_dashboardPageIndex][16]=' ';
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					default: //we will never end here
						break;
				}
				break;
			case 21: // 'P','e','d','a','l',' ','P','o','w','e','r',':',' ','0',' ',' ',' ',' '
				floatToStr(tmpfloatString,(float)pedal_map_power,0,4);
				dashboard_setup_menu_array[setup_dashboardPageIndex][12]=tmpfloatString[0];
				dashboard_setup_menu_array[setup_dashboardPageIndex][13]=tmpfloatString[1];
				dashboard_setup_menu_array[setup_dashboardPageIndex][14]=tmpfloatString[2];
				dashboard_setup_menu_array[setup_dashboardPageIndex][15]=tmpfloatString[3];
				break;
			case 22:
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[function_park_mirror];
				break;
			case 23:
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!function_acc_autostart];
				switch(function_acc_autostart){
					case 0: //off
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 1: //simulates RES button press
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='R';
						break;
					case 2: //simulates + button press
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='+';
						break;
					default: //we will never end here
						break;
				}
				break;
			case 24:
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!function_close_windows_with_door_lock];
				switch(function_close_windows_with_door_lock){
					case 0: //off
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 1: //Close Windows 1
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='1';
						break;
					case 2: //Close Windows 2
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='2';
						break;
					default: //we will never end here
						break;
				}
				break;
			case 25:
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!function_open_windows_with_door_lock];
				switch(function_open_windows_with_door_lock){
					case 0: //off
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]=' ';
						break;
					case 1: //Close Windows 1
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='1';
						break;
					case 2: //Close Windows 2
						dashboard_setup_menu_array[setup_dashboardPageIndex][17]='2';
						break;
					default: //we will never end here
						break;
				}
				break;
			case 26:
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[HAS_function_enabled];
				break;
			case 27: //{'O',' ',' ','E','x','h','a','u','s','t',' ','F','l','a','p',' ',' ',' '} //exhaust valves DR 11/10/2026
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!QV_exhaust_flap_function_enabled]; // double ! coerces to bool
				dashboard_setup_menu_array[setup_dashboardPageIndex][16]=(QV_exhaust_flap_function_enabled==2) ? 'D' : ' '; //"DR": opened in Dynamic and Race
				dashboard_setup_menu_array[setup_dashboardPageIndex][17]=(QV_exhaust_flap_function_enabled==2) ? 'R' : ' ';
				break;
			case 28: //{'O',' ',' ','F','r','o','n','t',' ','P','a','r','k',' ','M','u','t','e'}
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[parkSensorsMuteFunctionEnabled];
				break;
			case 29: //{'O',' ',' ','S','N','I','F','F','E','R'} //sniffer function 24/08/2026
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[snifferFunctionEnabled];
				break;
			case 30: //{'O',' ',' ','E','L','M','3','2','7'} //elm327 function 26/08/2026
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[elm327FunctionEnabled];
				break;
			case 31: //{'O',' ',' ','D','N','A',' ','M','e','m','o','r','y'} //DNA memory 18/10/2026
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[dnaMemoryFunctionEnabled];
				break;
			case 33: //"ECM Watch: ALL"
				memcpy(&dashboard_setup_menu_array[33][11], giuliaWatchMode==1 ? "ALL " : (giuliaWatchMode==2 ? "TEMP" : (giuliaWatchMode==3 ? "DTC " : "OFF ")), 4);
				break;
			case 38: //"Cold Alarm 75°C"
				if(gwColdLimit(giuliaColdMode)){
					dashboard_setup_menu_array[38][11]=(uint8_t)('0'+gwColdLimit(giuliaColdMode)/10);
					dashboard_setup_menu_array[38][12]=(uint8_t)('0'+gwColdLimit(giuliaColdMode)%10);
					dashboard_setup_menu_array[38][13]=0xB0; dashboard_setup_menu_array[38][14]='C';
				}else memcpy(&dashboard_setup_menu_array[38][11],"OFF ",4);
				break;
			case 36: //"4WD Note 60s"
				memcpy(&dashboard_setup_menu_array[36][9], fourWdNoteMode==1 ? "5s  " : (fourWdNoteMode==2 ? "once" : "60s "), 4);
				break;
			case 35: //"Screen Rate 250ms"
				dashboard_setup_menu_array[35][12]=(uint8_t)('0'+screenRefreshPeriodMs(screenRefreshMode)/100);
				dashboard_setup_menu_array[35][13]=(uint8_t)('0'+(screenRefreshPeriodMs(screenRefreshMode)/10)%10);
				break;
			case 34: //{'O',' ',' ','W','a','r','n','i','n','g','s'}, " +Chime" with value 2
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!warnMode];
				memcpy(&dashboard_setup_menu_array[setup_dashboardPageIndex][11], warnMode==2 ? " +Chime" : "       ", 7);
				break;
			case 32: //{'O',' ',' ','J','i','n','g','l','e'} -> "Jingle n Blip" //jingle 28/11/2026
				dashboard_setup_menu_array[setup_dashboardPageIndex][0]=checkbox_symbols[!!function_jingle_enabled]; // double ! coerces to bool
				if(function_jingle_enabled){
					dashboard_setup_menu_array[setup_dashboardPageIndex][10]=(uint8_t)('0'+function_jingle_enabled);
					dashboard_setup_menu_array[setup_dashboardPageIndex][12]='B';
					dashboard_setup_menu_array[setup_dashboardPageIndex][13]='l';
					dashboard_setup_menu_array[setup_dashboardPageIndex][14]='i';
					dashboard_setup_menu_array[setup_dashboardPageIndex][15]='p';
				}else{
					memset(&dashboard_setup_menu_array[setup_dashboardPageIndex][10], ' ', 6);
				}
				break;
			default:
				break;
		}

		if(setup_dashboardPageIndex==0) dashboard_setup_menu_array[0][9]=setupMenuDirty() ? '*' : ' '; //changes not saved yet
		memcpy(&uartTxMsg[1], &dashboard_setup_menu_array[setup_dashboardPageIndex],UART_BUFFER_SIZE-1);
		#if DASHBOARD_MESSAGE_MAX_LENGTH>=24
			if(setup_dashboardPageIndex!=0){ //group letter and position inside the group
				uint8_t idx, cnt, pos=navFind(setupMenuOrder,SETUP_MENU_ROWS,setup_dashboardPageIndex);
				navPosition(setupMenuGroup,NULL,SETUP_MENU_ROWS,pos,&idx,&cnt);
				navTail(&uartTxMsg[19],setupGroupLetter[setupMenuGroup[pos]],idx,cnt);
			}
		#endif
		//send to slave baccable
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);


	}

	void sendParamsSetupDashboardPageToSlaveBaccable(){
		uartTxMsg[0]= BhBusIDparamString; UART_TX_CLEAR_TAIL();//first char shall be a # to talk with slave canable connected to BH can bus
		if(warnCriticalActive() && warnOverlay(currentTime,&uartTxMsg[1])){ addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE); return; } //a critical warning is shown in every menu
		uint8_t menuPage=paramsSetupPage(params_setup_dashboardPageIndex);
		switch(menuPage){
			case PAGE_MENU_SAVE: //{'S','A','V','E','&','E','X','I','T',},
				uartTxMsg[1]='S';
				uartTxMsg[2]='A';
				uartTxMsg[3]='V';
				uartTxMsg[4]='E';
				uartTxMsg[5]=' ';
				uartTxMsg[6]='&';
				uartTxMsg[7]=' ';
				uartTxMsg[8]='E';
				uartTxMsg[9]='X';
				uartTxMsg[10]='I';
				uartTxMsg[11]='T';
				uartTxMsg[12]=0;
				uartTxMsg[13]=0;
				uartTxMsg[14]=0;
				uartTxMsg[15]=0;
				uartTxMsg[16]=0;
				uartTxMsg[17]=0;
				uartTxMsg[18]=0;

				break;
			default: //hidden or shown params
				uartTxMsg[1]=checkbox_symbols[shownParamsArray[menuPage]];
				uartTxMsg[2]=' ';
				uartTxMsg[3]=' ';

				char tmpName[UDS_PAGE_NAME_LEN];

				const char *menuName=uds_params_array[function_is_diesel_enabled][menuPage].name;
				if(uds_params_array[function_is_diesel_enabled][menuPage].values>=3 && menuPage>=THREE_VALUE_PAGES_FIRST && menuPage<THREE_VALUE_PAGES_FIRST+COMBINED_PAGE_LABELS) menuName=threeValuePageLabels[menuPage-THREE_VALUE_PAGES_FIRST];
				memcpy(tmpName, menuName, strlen(menuName) + 1);

				uint8_t tmpStrLen=removePatterns(tmpName); //remove special patterns from template
				if(tmpStrLen>UART_BUFFER_SIZE-4) tmpStrLen=UART_BUFFER_SIZE-4;
				memcpy(&uartTxMsg[4], tmpName,tmpStrLen); //copy entire string, to fill it with 0 at the end.
				memset(&uartTxMsg[4+tmpStrLen], 0x20, UART_BUFFER_SIZE-4-tmpStrLen);

				//uint8_t tmpStrLenName=strlen((char *)uds_params_array[function_is_diesel_enabled][params_setup_dashboardPageIndex-1].name);
				//uint8_t tmpStrLenUnits=strlen((char *)single_uds_params_array[uds_params_array[function_is_diesel_enabled][params_setup_dashboardPageIndex-1].udsParamId[currentParamElementSelection]].replyMeasurementUnit);
				//uint8_t tmpCharsToWrite=UART_BUFFER_SIZE-4-tmpStrLenName; //number of chars that we can still use in the string
				//if(tmpCharsToWrite>tmpStrLenUnits+1) tmpCharsToWrite= tmpStrLenUnits+1; //if we have more space than what we have to write, set the total number of chars to write
				//if(tmpCharsToWrite>0){
				//	uartTxMsg[4+tmpStrLenName]=' '; //add a space
				//	tmpCharsToWrite--;
				//}
				//if(tmpCharsToWrite>0) memcpy(&uartTxMsg[4+tmpStrLenName+1], &single_uds_params_array[uds_params_array[function_is_diesel_enabled][params_setup_dashboardPageIndex-1].udsParamId[currentParamElementSelection]].replyMeasurementUnit,tmpCharsToWrite);

				break;
		}

		//send to slave baccable
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);


	}

	void sendDashboardPageToSlaveBaccable(){
		uartTxMsg[0]= BhBusIDparamString; UART_TX_CLEAR_TAIL();//first char shall be a # to talk with slave canable connected to BH can bus

		// 4WD disabled overlay management // 4wd constraint relax change 24/08/2026
		if(fourWdOverlay(currentTime, function_4wd_disabler_enabled && _4wd_disabled>0, fourWdNoteMode)){ //3 s, then 1 s every minute
			memset(&uartTxMsg[1], ' ', DASHBOARD_MESSAGE_MAX_LENGTH);
			memcpy(&uartTxMsg[1], ">>4WD DISABLED<<", 16);
			addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
			return;
		}

		if(warnOverlay(currentTime,&uartTxMsg[1])){ //warning over the parameters page
			addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
			return;
		}

		char stringToPrint[25];
		buildLineWithFormat( uds_params_array[function_is_diesel_enabled][dashboardPageIndex].name ,  dashboardParamCouple, uds_params_array[function_is_diesel_enabled][dashboardPageIndex].udsParamId, stringToPrint); //build string to print

		uint8_t tmpStrLen=strlen(stringToPrint);
		if(tmpStrLen>DASHBOARD_MESSAGE_MAX_LENGTH) tmpStrLen=DASHBOARD_MESSAGE_MAX_LENGTH; //truncate it. no space left
		memcpy(&uartTxMsg[1], &stringToPrint,tmpStrLen); //prepare name of parameter

		if (tmpStrLen < DASHBOARD_MESSAGE_MAX_LENGTH) { //if required pad with zeros
			memset(&uartTxMsg[1+tmpStrLen], ' ', UART_BUFFER_SIZE-(1+tmpStrLen)); //set to zero remaining chars
		}
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
	}

	float getNativeParam(uint8_t paramId){

		switch(paramId){ //do preliminary additional stuff for special parameters (not uds)
			case 0: //print oil pressure
				return (float) oilPressure * single_uds_params_array[paramId].replyScale;
				break;
			case 1: //power in CV
				return (float)torque * (float)currentRpmSpeed * single_uds_params_array[paramId].replyScale ;
				break;
			case 2: //torque in NM
				return (float)torque;
				break;
			case 3: //battery state of charge (%)
				return (float)batteryStateOfCharge  * single_uds_params_array[paramId].replyScale;
				break;
			case 4: //battery current (A)
				return ((float)batteryCurrent * single_uds_params_array[paramId].replyScale) + single_uds_params_array[paramId].replyScaleOffset;
				break;
			case 5: //engine oil temperature
				return ((float)oilTemperature * single_uds_params_array[paramId].replyScale) + single_uds_params_array[paramId].replyScaleOffset;
				break;
			case 6: //current gear
				return (float)currentGear;
				break;
			case 7: //current speed (km/h)
				return currentSpeed_km_h;
				break;
			case 8: //DPF Regeneration type
				return (float)dieselEngineRegenerationMode;
				break;
			case 9: //stat 0-100km/h
				return chronometerElapsedTime_0_100_km_h; // >=20=MISSED , increase in progress= GO
				break;
			case 10: //stat 100-200km/h
				return chronometerElapsedTime_100_200_km_h; // >=40=MISSED , increase in progress= GO
				break;
			case 11: //Best stat 0-100km/h
				return readStatisticsFromFlash(1);
				break;
			case 12: //Best stat 100-200km/h
				return readStatisticsFromFlash(2);
				break;
			case 13: //seat belt alarm status
				return seatbeltAlarmDisabled;
				break;
			case 14://warm-up timer, minutes (was debug param)
				return warmupTimerMinutes();
				break;
			case 15://current Drive Style
				return currentDNAmode;
				break;
			case 16://was free RAM: instant consumption, L/100 km
				return (currentTime-fuelFlowTime>3000) ? NAN : gwFuelPer100(fuelFlowLh,currentSpeed_km_h);
			case 17://Pedal current Map
				return currentSchizzaforteMap;
				break;
			case 18://brake pedal press percentage, from 0x107 //brake in show params 10/10/2026
				return brakeTravelStatus;
				break;
			case 112: return (float)currentRpmSpeed; //idle page
			case 113: return (idleSpread==0xFF) ? NAN : (float)idleSpread; //no value: blank
			case 114: return overtakeTime; //80-120 km/h
			default:
				break;
		}
		return 0;
		}

	//buildLineWithFormat composes string to print, starting from template string and float parameters
	// syntax: $n.yf or $enum
	// n = 0..6 (integer part), y = 0..3 (decimal)

	void buildLineWithFormat(const char* template, float values[PAGE_VALUES_MAX], const uint8_t paramId[PAGE_VALUES_MAX], char* result) {
		//onboardLed_red_blink(5);
	    int i = 0;   // indice output
	    int which = 0; // 0 = val1, 1 = val2

	    for (const char* p = template; *p && i < DASHBOARD_MESSAGE_MAX_LENGTH; p++) {
	        if (*p == '$'){ //special char. it could be a param in the format $x.yf or in the format $enum
	        	if (*(p+2) == '.'){ //it should be a param in the format $x.yf
	        		if(*(p+4) == 'f'){
	        			if ((*(p+1) >= '0' && *(p+1) <= '9')  && (*(p+3) >= '0' && *(p+3) <= '9')) {
							int n = *(p+1) - '0'; // parte intera max
							int y = *(p+3) - '0'; // decimali
							int maxLen = n + (y>0 ? 1 : 0) + y;

							char buf[maxLen+1]; // buffer dimensionato sul campo

							switch(single_uds_params_array[paramId[which]].reqId){
								case 0x1A: //0-100 stat
									if(values[which]>20.0){ //missed
										for (const char* q=speedStatisticEnumStrings[0]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //MISSED
									}else{
										if(statistics_0_100_started){
											for (const char* q=speedStatisticEnumStrings[1]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //GO
										}else{ //show time
											floatToStr(buf, values[which], y, maxLen+1);
											for (char* q=buf; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH && (q-buf)<maxLen; q++) result[i++] = *q;
										}
									}
									break;
								case 0x1B: //100-200 stat
									if(values[which]>40.0){ //missed
										for (const char* q=speedStatisticEnumStrings[0]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //MISSED
									}else{
										if(statistics_100_200_started){
											for (const char* q=speedStatisticEnumStrings[1]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //GO
										}else{ //show time
											floatToStr(buf, values[which], y, maxLen+1);
											for (char* q=buf; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH && (q-buf)<maxLen; q++) result[i++] = *q;
										}
									}
									break;
								case 0x1C: //Best 0-100
									if(values[which]>20.0){ //missed
										for (const char* q=speedStatisticEnumStrings[0]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //MISSED
									}else{
										floatToStr(buf, values[which], y, maxLen+1);
										for (char* q=buf; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH && (q-buf)<maxLen; q++) result[i++] = *q;
									}
									break;
								case 0x1D: //Best 100-200
									if(values[which]>40.0){ //missed
										for (const char* q=speedStatisticEnumStrings[0]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q; //MISSED
									}else{
										floatToStr(buf, values[which], y, maxLen+1);
										for (char* q=buf; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH && (q-buf)<maxLen; q++) result[i++] = *q;
									}
									break;

								default:
									floatToStr(buf, values[which], y, maxLen+1);

									for (char* q=buf; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH && (q-buf)<maxLen; q++) result[i++] = *q;
							}


							which++;
							p += 4; // salta "n.yf"
	        			}else { result[i++] = *p; }
	        		}else { result[i++] = *p; }
	        	}else if (*(p+4) == 'm'){ //$enum enumerator

	        		switch(single_uds_params_array[paramId[which]].reqId){
						case 0x17: //if Current gear request data - currentGear
							if (values[which]==values[which] && (uint8_t)values[which]<11){ //no value yet (NAN): '-'
								result[i++] = gearArray[(uint8_t)values[which]];
							}else{
								result[i++] = '-';
							}
							break;
						case 0x19:
							if(values[which]!=values[which] || (uint8_t)values[which]>6) values[which]=7; //NAN included
							for (const char* q=dpfRegenEnumStrings[(uint8_t)values[which]]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q;
							break;

						case 0x1E:
							if((uint8_t)values[which]>1) values[which]=2;
							for (const char* q=setbeltEnumStrings[(uint8_t)values[which]]; *q && i<DASHBOARD_MESSAGE_MAX_LENGTH ; q++) result[i++] = *q;
							break;
						case 0x20:
							switch(currentDNAmode){
								case 0x00: //Natural
									result[i++]='N';
									break;
								case 0x08: //Dynamic
									result[i++]='D';
									break;
								case 0x10: //All Weather
									result[i++]='A';
									break;
								case 0x30: //Race
									result[i++]='R';
									break;
								default:
									result[i++]='?';
							}
							break;
						case 0x22: //current Pedal Map
							result[i++]=currentSchizzaforteMap;
							break;
						default:
							break;
	        		}
	        		which++;
	        		p += 4; // salta "enum"
	        	}else { result[i++] = *p; }
	        }else { result[i++] = *p; }
	    }
	    result[i] = '\0';
	}

	uint8_t removePatterns(char *str) {
	    char *p;
	    while ((p = strstr(str, "$")) != NULL) {
	        // Controllo che ci siano almeno 5 caratteri dopo '$'
	        if (strlen(p) >= 5) {
	            // pattern valido se termina con 'f' o 'm'
	            if (p[4] == 'f' || p[4] == 'm') {
	                // Rimuovo i 5 caratteri ($xxx[fm])
	                memmove(p, p + 5, strlen(p + 5) + 1);
	                continue; // riparto da qui
	            }
	        }
	        str = p + 1; // continuo la ricerca
	    }
	    return (uint8_t)strlen(str);

	}


	/**
	 * Calcola la RAM libera approssimativa
	 * Ritorna: bytes di RAM libera tra heap e stack
	 */
	uint32_t getFreeRAM(void) {
	    uint32_t stack_top;
	    uint32_t heap_end = (uint32_t)&_end;

	    // Ottieni il valore corrente dello stack pointer
	    stack_top = (uint32_t)__get_MSP();

	    // La RAM libera è lo spazio tra la fine dell'heap e lo stack corrente
	    if (stack_top > heap_end) {
	        return stack_top - heap_end;
	    }
	    return 0;
	}



	void clearDashboardBaccableMenu(){
		//prepare empty message
		uartTxMsg[0]=BhBusIDparamString; UART_TX_CLEAR_TAIL(); //# to send message to baccable slave connected to BH can bus
		for(uint8_t i=1;i<UART_BUFFER_SIZE;i++){
			uartTxMsg[i]=0x20; //space char
		}
		//send it
		addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);

	}

	// this function scales value received from can bus. It is assumed that pedal position (or motor rpm) will change vumeter volume represented with the leds strip
	float scaleVolume(uint8_t vol){
		//Scale this value to get a percentage between 0 and 100
		//sniffed data on can bus: msg id=0x412 , fourth byte goes from 0x33(51) to 0xE6(230)
		if (vol>50){
			vol=vol-51;
		}
		return (float)(((float)vol*100.0f)/180.0f);
	}

	//erases the settings page and writes count slots
	static uint8_t writeSettingsPage(const uint16_t *params, uint8_t paramsNumber){
		HAL_FLASH_Unlock(); //unlock flash

		//erase flash
		FLASH_EraseInitTypeDef eraseInitStruct;
		uint32_t pageError=0;
		eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
		eraseInitStruct.PageAddress=LAST_PAGE_ADDRESS; //last page address begin
		eraseInitStruct.NbPages=1;
		if(HAL_FLASHEx_Erase(&eraseInitStruct,&pageError)!=HAL_OK){ //error during erase
			HAL_FLASH_Lock();
			onboardLed_red_blink(8);
			return 254; //error
		}

		for (uint8_t i = 0; i < paramsNumber; i++) {
		    if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, LAST_PAGE_ADDRESS + (i * 4), params[i]) != HAL_OK) {
		        HAL_FLASH_Lock();
		        onboardLed_red_blink(9);
		        return 255;
		    }
		}

		//lock the flash
		HAL_FLASH_Lock();
		return 0;
	}

	uint8_t saveOnflash(){ //store params permanently on flash
		//last page to store on flash is 0x0801 F800 (we can store 2 bytes each time)
		// and we shall erase entire page before write. one page size is FLASH_PAGE_SIZE (2048 bytes in st32F072)
		//it seems that stm32F072 supports only writing 2byte words
		//write parameter
		uint8_t paramsNumber=42; //elm327 function 26/08/2026 - was 31 //DNA memory 18/10/2026 - was 32 //slots 34..40 added - was 33 //jingle 28/11/2026
		uint16_t params[42] = {
		  immobilizerEnabled,
		  function_smart_disable_start_stop_enabled,
		  function_led_strip_controller_enabled,
		  function_shift_indicator_enabled,
		  shift_threshold,
		  function_ipc_my23_is_installed,
		  function_route_msg_enabled,
		  function_dyno_mode_master_enabled,
		  function_acc_virtual_pad_enabled,
		  function_front_brake_forcer_master,
		  function_4wd_disabler_enabled,
		  function_remote_start_Enabled,
		  function_clear_faults_enabled,
		  function_esc_tc_customizator_enabled,
		  function_read_faults_enabled,
		  function_is_diesel_enabled,
		  function_regeneration_alert_enabled,
		  launch_torque_threshold,
		  function_seatbelt_alarm_enabled,
		  function_pedal_booster_enabled,
		  function_disable_odometer_blink,
		  function_show_race_mask,
		  function_park_mirror,
		  function_acc_autostart,
		  function_close_windows_with_door_lock,
		  function_open_windows_with_door_lock,
		  HAS_function_enabled,
		  QV_exhaust_flap_function_enabled,
		  (uint8_t)pedal_map_power,
		  parkSensorsMuteFunctionEnabled,  //slot 30: FRONT_PARK_MUTE
		  snifferFunctionEnabled,  //slot 31: SNIFFER //sniffer function 24/08/2026
		  elm327FunctionEnabled,  //slot 32: ELM327 //elm327 function 26/08/2026
		  dnaMemoryFunctionEnabled,  //slot 33: DNA_MEMORY //DNA memory 18/10/2026
		  function_jingle_enabled,  //slot 34: JINGLE //jingle 28/11/2026
		  [34]=dnaPagesND,  //slot 35 //page by drive style
		  [35]=dnaPagesAR,  //slot 36 //page by drive style
		  [36]=autoScrollMode,  //slot 37 //auto scroll
		  [37]=giuliaWatchMode, [38]=giuliaColdMode, //slots 38, 39
		  [39]=warnMode,  //slot 40 //warnings
		  [40]=screenRefreshMode,  //slot 41 //screen rate
		  [41]=fourWdNoteMode,  //slot 42 //4WD note
		};

		return writeSettingsPage(params, paramsNumber);
	}

	//deferred write of the main menu choices: every other slot keeps what is stored, not what is in ram
	static uint8_t saveMainMenuChoices(void){
		uint16_t slots[SETTINGS_SLOTS];
		for (uint8_t i = 0; i < SETTINGS_SLOTS; i++) slots[i]=*(volatile uint16_t*)(LAST_PAGE_ADDRESS+(i*4));
		if(!mergeMainMenuSlots(slots, dnaPagesND, dnaPagesAR, autoScrollMode)) return 0;
		return writeSettingsPage(slots, SETTINGS_SLOTS);
	}

	uint8_t resetStatisticsOnFlash(){

	HAL_FLASH_Unlock(); //unlock flash

			//erase flash
			FLASH_EraseInitTypeDef eraseInitStruct;
			uint32_t pageError=0;
			eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
			eraseInitStruct.PageAddress=LAST_PAGE_ADDRESS_STATISTICS;
			eraseInitStruct.NbPages=1;
			if(HAL_FLASHEx_Erase(&eraseInitStruct,&pageError)!=HAL_OK){ //error during erase
				HAL_FLASH_Lock();
				onboardLed_red_blink(8);
				return 254; //error
			}
			HAL_FLASH_Lock();
			return 0;
	}

	uint8_t saveStatisticsOnFlash(){
		//compare current stats with best stored times
		uint8_t weShallWriteFlash=0;
		uint16_t params[10];
		if(chronometerElapsedTime_0_100_km_h<readStatisticsFromFlash(1)){
			params[0]=(uint16_t)(chronometerElapsedTime_0_100_km_h *1000);
			weShallWriteFlash=1;
		}else{
			params[0]=(uint16_t)(readStatisticsFromFlash(1) * 1000);
		}

		if(chronometerElapsedTime_100_200_km_h<readStatisticsFromFlash(2)){
			params[1]=(uint16_t)(chronometerElapsedTime_100_200_km_h *1000);
			weShallWriteFlash=1;
		}else{
			params[1]=(uint16_t)(readStatisticsFromFlash(2) * 1000);
		}


		if(weShallWriteFlash){ //if new best time was found, save again all stats
			HAL_FLASH_Unlock(); //unlock flash

			//erase flash
			FLASH_EraseInitTypeDef eraseInitStruct;
			uint32_t pageError=0;
			eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
			eraseInitStruct.PageAddress=LAST_PAGE_ADDRESS_STATISTICS;
			eraseInitStruct.NbPages=1;
			if(HAL_FLASHEx_Erase(&eraseInitStruct,&pageError)!=HAL_OK){ //error during erase
				HAL_FLASH_Lock();
				onboardLed_red_blink(8);
				return 254; //error
			}

			//it seems that stm32F072 supports only writing 2byte words
			//write parameter

			for (uint8_t i = 0; i < 9; i++) {
				if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, LAST_PAGE_ADDRESS_STATISTICS + (i * 4), params[i]) != HAL_OK) {
					HAL_FLASH_Lock();
					onboardLed_red_blink(9);
					return 255;
				}
			}

			//lock the flash
			HAL_FLASH_Lock();
			return 0;

		}
		return 253;
	}


	uint8_t saveShownParamsOnflash(){
		//compare current stats with best stored times
		uint8_t weShallWriteFlash=0;
		uint16_t params[30]={0}; //was uninitialized: words 3..29 went to flash as stack garbage
		weShallWriteFlash=1;
		if(weShallWriteFlash){ //save shown params
			HAL_FLASH_Unlock(); //unlock flash

			//erase flash
			FLASH_EraseInitTypeDef eraseInitStruct;
			uint32_t pageError=0;
			eraseInitStruct.TypeErase= FLASH_TYPEERASE_PAGES;
			eraseInitStruct.PageAddress=LAST_PAGE_ADDRESS_SHOWN_PARAMS;
			eraseInitStruct.NbPages=1;
			if(HAL_FLASHEx_Erase(&eraseInitStruct,&pageError)!=HAL_OK){ //error during erase
				HAL_FLASH_Lock();
				onboardLed_red_blink(8);
				return 254; //error
			}

			//let's prepare variables
			compress_to_uint16(shownParamsArray, UDS_PAGES_MAX, params); //all bits: both fuels share them
			params[29]=SHOWN_PARAMS_MARK; //pages use words 0..14 at most

			//it seems that stm32F072 supports only writing 2byte words
			//write parameter

			for (uint8_t i = 0; i < 30; i++) {
				if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, LAST_PAGE_ADDRESS_SHOWN_PARAMS + (i * 4), params[i]) != HAL_OK) {
					HAL_FLASH_Lock();
					onboardLed_red_blink(9);
					return 255;
				}
			}

			//lock the flash
			HAL_FLASH_Lock();
			return 0;

		}
		return 253;
	}

	void compress_to_uint16(const uint8_t *input, size_t input_len, uint16_t *output) {
	    size_t out_index = 0;
	    uint16_t acc = 0;
	    uint8_t bit_count = 0;

	    for (size_t i = 0; i < input_len; ++i) {
	        acc = (acc << 1) | (input[i] & 1); // inserisce il bit in MSB-first
	        bit_count++;

	        if (bit_count == 16) {
	            output[out_index++] = acc;
	            acc = 0;
	            bit_count = 0;
	        }
	    }

	    // Scrive l'ultimo uint16_t se ci sono bit residui
	    if (bit_count > 0) {
	        acc <<= (16 - bit_count); // allinea i bit a sinistra
	        output[out_index] = acc;
	    }
	}


	void decompress_from_uint16(const uint16_t *input, size_t input_len, uint8_t *output, size_t output_len) {
	    size_t out_index = 0;

	    for (size_t i = 0; i < input_len && out_index < output_len; ++i) {
	        uint16_t value = input[i];
	        for (int b = 15; b >= 0 && out_index < output_len; --b) {
	            output[out_index++] = (value >> b) & 1;
	        }
	    }
	}

	void readShownParamsFromFlash(){
		//read from flash
		uint16_t params[30];
		for (uint8_t b = 0; b<30; b++) {
			params[b]=*(volatile uint16_t*)(LAST_PAGE_ADDRESS_SHOWN_PARAMS+(b*4));
		}

		//decompress
		decompress_from_uint16(params, 30, shownParamsArray, 240);
		shownParamsUpgrade(shownParamsArray, params[29], function_is_diesel_enabled);

		}

	float readStatisticsFromFlash(uint8_t paramId){ // 1=0-100km/h, 2=100/200km/h
		if(paramId<1) return 0;
		uint16_t tmpParam=*(volatile uint16_t*)(LAST_PAGE_ADDRESS_STATISTICS+((paramId-1)*4));

		return (float)(((float)tmpParam)/1000.0);

	}

	uint16_t readFromFlash(uint8_t paramId){
		if(paramId<1) return 0;
		uint16_t tmpParam=*(volatile uint16_t*)(LAST_PAGE_ADDRESS+((paramId-1)*4));
		switch(paramId){
			case 1: //IMMOBILIZER_ENABLED (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(IMMOBILIZER_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 2: //SMART_DISABLE_START_STOP enable status (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(SMART_DISABLE_START_STOP)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 3: //LED_STRIP_CONTROLLER_ENABLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(LED_STRIP_CONTROLLER_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 4: //SHIFT_INDICATOR_ENABLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(SHIFT_INDICATOR_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 5: //SHIFT_THRESHOLD
				if(tmpParam==0xFFFF){
					#if defined(SHIFT_THRESHOLD)
						return SHIFT_THRESHOLD;
					#else
						return 3500; // another default value
					#endif
				}
				break;
			case 6: //IPC_MY23_IS_INSTALLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(IPC_MY23_IS_INSTALLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 7: //ROUTE_MSG  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(ROUTE_MSG)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 8: //DYNO_MODE_MASTER  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(DYNO_MODE_MASTER)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 9: //ACC_VIRTUAL_PAD  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(ACC_VIRTUAL_PAD)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 10: //FRONT_BRAKE_FORCER_MASTER  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(FRONT_BRAKE_FORCER_MASTER)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 11: //_4WD_DISABLER  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(_4WD_DISABLER)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 12: //REMOTE_START_ENABLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(REMOTE_START_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 13: //CLEAR_FAULTS_ENABLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(CLEAR_FAULTS_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 14: //ESC_TC_CUSTOMIZATOR_MASTER  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(ESC_TC_CUSTOMIZATOR_MASTER)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 15: //READ_FAULTS_ENABLED  (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(READ_FAULTS_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 16: //IS_DIESEL  (1=enabled 0=disabled)
					if(tmpParam>1){
						#if defined(IS_DIESEL)
							return 1;
						#else
							return 0;
						#endif
					}
					break;
			case 17: //REGENERATION_ALERT_ENABLED  (1=enabled 0=disabled)
					if(tmpParam>1){
						#if defined(REGENERATION_ALERT_ENABLED)
							return 1;
						#else
							return 0;
						#endif
					}
					break;
			case 18: //LAUNCH_THRESHOLD
				if(tmpParam==0xFFFF){
					#if defined(LAUNCH_THRESHOLD)
						return LAUNCH_THRESHOLD;
					#else
						return 100; // another default value
					#endif
				}
				break;
			case 19: //SEATBELT_ALARM_DISABLED
				if(tmpParam>1){
					#if defined(SEATBELT_ALARM_DISABLED)
						return 0;
					#else
						return 1;
					#endif
				}
				break;
			case 20: //PEDAL_BOOSTER_ENABLED
				if(tmpParam>8){
					#if defined(PEDAL_BOOSTER_ENABLED)
						return PEDAL_BOOSTER_ENABLED;
					#else
						return 0;
					#endif
				}
				break;
			case 21: //DISABLE_ODOMETER_BLINK
				if(tmpParam>1){
					#if defined(DISABLE_ODOMETER_BLINK)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 22: //SHOW_RACE_MASK
				if(tmpParam>1){
					#if defined(SHOW_RACE_MASK)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 23: //PARK_MIRROR
				if(tmpParam>1){
					#if defined(PARK_MIRROR)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 24: //ACC_AUTOSTART
				if(tmpParam>2){
					#if defined(ACC_AUTOSTART)
						return ACC_AUTOSTART;
					#else
						return 0;
					#endif
				}
				break;
			case 25: //CLOSE_WINDOWS
				if(tmpParam>2){
					#if defined(CLOSE_WINDOWS)
						return CLOSE_WINDOWS;
					#else
						return 0;
					#endif
				}
				break;
			case 26: //OPEN_WINDOWS
				if(tmpParam>2){
					#if defined(OPEN_WINDOWS)
						return OPEN_WINDOWS;
					#else
						return 0;
					#endif
				}
				break;
			case 27: //HAS_VIRTUAL_PAD
				if(tmpParam>1){
					#if defined(HAS_VIRTUAL_PAD)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 28: //QV_EXHAUST_FLAP_FUNCTION_ENABLED (0=disabled, 1=enabled, 2=enabled + drive style) //exhaust valves DR 11/10/2026
				if(tmpParam>2){
					#if defined(QV_EXHAUST_FLAP_FUNCTION_ENABLED)
						return 1;
					#else
						return 0;
					#endif
				}
				break;
			case 29: //pedal map amplification factor
				if(tmpParam==0xFFFF){
					#if defined(PEDAL_MAP_POWER)
						return PEDAL_MAP_POWER;
					#else
						return 0; // another default value
					#endif
				}
				break;
			case 30: //FRONT_PARK_MUTE (1=enabled 0=disabled)
				if(tmpParam>1){
					#if defined(FRONT_PARK_MUTE) //user_config 28/08/2026
						return 1;
					#else
						return 0; // flash non inizializzata: default disabilitato
					#endif
				}
				break;
			case 31: //SNIFFER (1=enabled 0=disabled) //sniffer function 24/08/2026
				if(tmpParam>1){
					#if defined(SNIFFER) //user_config 28/08/2026
						return 1;
					#else
						return 0; // flash non inizializzata: default disabilitato
					#endif
				}
				break;
			case 32: //ELM327 (1=enabled 0=disabled) //elm327 function 26/08/2026
				if(tmpParam>1){
					#if defined(ELM327) //user_config 28/08/2026
						return 1;
					#else
						return 0; // flash non inizializzata: default disabilitato
					#endif
				}
				break;
			case 33: //DNA_MEMORY (1=enabled 0=disabled) //DNA memory 18/10/2026
				if(tmpParam>1) return 0; // flash non inizializzata: default disabilitato
				break;
			case 38: case 39: //blank flash and 0 both mean the default
				if(tmpParam>3) return 0;
				break;
			case 42: //4WD note: 0..2, blank flash means every 60 s
				if(tmpParam>2) return 0;
				break;
			case 41: //screen rate: 0..3, blank flash means 250 ms
				if(tmpParam>3) return 0;
				break;
			case 40: //warnings: 0 off, 1 text, 2 text and chime. blank flash means off
				if(tmpParam>2) return 0;
				break;
			case 35: //pages bound to N and D
			case 36: //pages bound to A and R
				if(tmpParam==0xFFFF) return 0;
				break;
			case 37: //auto scroll: 0 off, 1..3
				if(tmpParam>3) return 0;
				break;
			case 34: //JINGLE (0=disabled, 1 to 5=number of blips) //jingle 28/11/2026
				if(tmpParam>JINGLE_MAX_BLIPS) return 0; // flash non inizializzata: default disabilitato
				break;
			default:
				return 0;
				break;
		}
		return tmpParam;
	}

	uint8_t getParamIndexFromReqId(uint32_t searchedReqId){

		for (uint8_t i=0;i<total_pages_in_params_setup_dashboard_menu;i++){
			if(single_uds_params_array[uds_params_array[function_is_diesel_enabled][i].udsParamId[0]].reqId==searchedReqId) return i;
		}
		//if not found, search it in second param
		for (uint8_t i=0;i<total_pages_in_params_setup_dashboard_menu;i++){
			if(single_uds_params_array[uds_params_array[function_is_diesel_enabled][i].udsParamId[1]].reqId==searchedReqId) return i;
		}
		return 0; //means not found, or param0 (it could be an exception)
	}





	//drive style page, auto scroll and warnings - BEGIN
	//text of main menu row 16: "DNA N: " and the name of the page bound to the drive style in use
	void dnaPageMenuText(uint8_t *row){
		static const char letters[4]={'N','D','A','R'};
		uint8_t idx=dnaModeIndex(currentDNAmode);
		memset(row,' ',DASHBOARD_MESSAGE_MAX_LENGTH);
		memcpy(row,"DNA ?: ",7);
		if(idx>3) return;
		row[4]=letters[idx];
		uint8_t page=dnaPageGet(dnaPagesND,dnaPagesAR,idx,total_pages_in_params_setup_dashboard_menu);
		if(page==0xFF){
			memcpy(&row[7],"not bound",9);
			return;
		}
		char tmpName[UDS_PAGE_NAME_LEN];
		memcpy(tmpName, uds_params_array[function_is_diesel_enabled][page].name, strlen(uds_params_array[function_is_diesel_enabled][page].name) + 1);
		uint8_t len=removePatterns(tmpName);
		if(len>DASHBOARD_MESSAGE_MAX_LENGTH-7) len=DASHBOARD_MESSAGE_MAX_LENGTH-7;
		memcpy(&row[7],tmpName,len);
	}

	//RES on main menu row 16: binds the parameters page in use to the drive style in use, or frees it if it is already bound
	void dnaPageBindToggle(void){
		uint8_t idx=dnaModeIndex(currentDNAmode);
		if(idx>3) return;
		uint8_t bound=dnaPageGet(dnaPagesND,dnaPagesAR,idx,total_pages_in_params_setup_dashboard_menu);
		dnaPageSet(&dnaPagesND,&dnaPagesAR,idx,(bound==dashboardPageIndex) ? 0xFF : dashboardPageIndex);
		settingsSaveRequested=1; //written with the engine stopped
	}

	static void showParamsPage(uint8_t page){
		dashboardPageIndex=page;
		resetPageValues();
		if(baccableDashboardMenuVisible && dashboard_menu_indent_level==1 && main_dashboardPageIndex==1) sendDashboardPageToSlaveBaccable();
	}

	//called at every main loop, works every 100 ms
	//the ECM watch alarms go to the warning table, as levels. Slots: warnings.h
	static void giuliaWarnUpdate(uint8_t enabled){
		static const uint8_t bit[5]={GW_AL_COOLANT_HOT, GW_AL_NEW_FAULT, GW_AL_CAC_DROP, GW_AL_ICAIR_HOT, GW_AL_COOLANT_COLD};
		static const uint8_t slot[5]={1,2,3,4,7};
		for(uint8_t i=0;i<5;i++){
			uint8_t modeOk=(bit[i]==GW_AL_NEW_FAULT) ? GW_MODE_HAS_DTC(giuliaWatchMode) : GW_MODE_HAS_TEMP(giuliaWatchMode);
			uint8_t active=enabled && gwRunning && modeOk && (gw.active & bit[i]);
			char text[19]; text[0]=0;
			if(active) gwAlarmText(&gw,bit[i],text);
			uint8_t flags=WARN_F_CHIME | (bit[i]==GW_AL_COOLANT_HOT ? WARN_F_CRITICAL : 0);
			warnSet(slot[i],active,flags,text,currentTime);
		}
	}

	void warningsAndPagesPeriodic(void){
		static uint32_t lastRun=0, lastHiddenLine=0;
		static uint8_t hiddenLineShown=0;
		if(currentTime-lastRun<100) return;
		lastRun=currentTime;

		//warnings and chime
		if(warnMode){
			oilWarnEvaluate(currentTime, currentRpmSpeed, engineOnSinceMoreThan5seconds, oilTemperature, oilPressure, currentTime-oil4B2LastTime);
		}else{
			warnSet(WARN_ID_OIL_COLD,0,0,"",currentTime);
			warnSet(WARN_ID_OIL_PRESSURE,0,0,"",currentTime);
		}
		giuliaWarnUpdate(warnMode!=0); //one switch (Warnings) for all warnings
		if(warnChimePending(currentTime) && warnMode==2){
			uint8_t chimeMsg[1]={BhBusChimeRequest};
			addToUARTSendQueue(chimeMsg, 1);
		}
		//a critical warning is written even with the menu hidden
		if(!baccableDashboardMenuVisible){
			if(warnCriticalActive()){
				if(currentTime-lastHiddenLine>=500){
					lastHiddenLine=currentTime;
					uartTxMsg[0]=BhBusIDparamString; UART_TX_CLEAR_TAIL();
					if(warnOverlay(currentTime,&uartTxMsg[1])){
						addToUARTSendQueue(uartTxMsg, UART_BUFFER_SIZE);
						hiddenLineShown=1;
					}else if(hiddenLineShown){
						clearDashboardBaccableMenu();
						hiddenLineShown=0;
					}
				}
			}else if(hiddenLineShown){
				clearDashboardBaccableMenu();
				hiddenLineShown=0;
			}
		}else{
			hiddenLineShown=0;
		}

		//page bound to the drive style
		uint8_t page=dnaPageDecide(currentTime, currentDNAmode, dnaPagesND, dnaPagesAR, total_pages_in_params_setup_dashboard_menu);
		if(page!=0xFF && page!=dashboardPageIndex) showParamsPage(page);

		//auto scroll: parameters page on screen, engine running, hold mode off
		uint8_t allowed=baccableDashboardMenuVisible && dashboard_menu_indent_level==1 && main_dashboardPageIndex==1 && currentRpmSpeed>=400 && !maxHold_enabled;
		if(autoScrollDue(currentTime, autoScrollMode, allowed, dashboardPageIndex)){
			uint8_t next=stepShownPage(dashboardPageIndex,1);
			if(next!=dashboardPageIndex) showParamsPage(next);
		}
	}
	//drive style page, auto scroll and warnings - END

	//hold mode: 0=off, 1=keep the maximum, 2=keep the minimum. Returns the value to show.
	float applyHold(uint8_t sel, float value){
		if(!maxHold_enabled) return value;
		if(isnan(dashboardParamCouple[sel])){
			dashboardParamMaxHold[sel]=value; //first update after navigation: restart the hold
		}else if(maxHold_enabled==1 ? (value > dashboardParamMaxHold[sel]) : (value < dashboardParamMaxHold[sel])){
			dashboardParamMaxHold[sel]=value;
		}
		return dashboardParamMaxHold[sel];
	}

	// Event-driven max hold update for native CAN parameters.
	// Called directly at the extraction point of each native CAN variable,
	// so peaks are captured at CAN bus rate (e.g. every 10ms) rather than at the 500ms display cycle.
	// Only updates dashboardParamMaxHold; display (dashboardParamCouple) is still refreshed at 500ms.
	// Fast-returns if max hold is inactive or the params view is not shown.
	void nativeMaxHoldUpdate(uint8_t paramId){
		if(!maxHold_enabled || dashboard_menu_indent_level!=1 || main_dashboardPageIndex!=1 || !baccableDashboardMenuVisible) return;
		for(uint8_t sel=0; sel<pageValueCount(&uds_params_array[function_is_diesel_enabled][dashboardPageIndex]); sel++){
			if(uds_params_array[function_is_diesel_enabled][dashboardPageIndex].udsParamId[sel]==paramId){
				if(!isnan(dashboardParamCouple[sel])){ //only after the 500ms cycle has set the initial value
					float value=getNativeParam(paramId);
					if(maxHold_enabled==1 ? (value > dashboardParamMaxHold[sel]) : (value < dashboardParamMaxHold[sel])){ //min hold
						dashboardParamMaxHold[sel]=value;
					}
				}
				break;
			}
		}
	}

	//readFaults ECM 10/10/2026 - Read Faults reads the BODY (0x18DA40F1 -> 0x18DAF140) and then, if the list is not full,
	//the ECM (0x18DA10F1 -> 0x18DAF110) in the same way: its faults are appended to the list, shown as ECM (ENGINE on the
	//large display). The UDS sequence is the same for both (see processingExtendedMessage.c).

	//starts the sequence towards one ECU: extended session request (10 03), the reply moves on to ReadDTC.
	//The DTC list (faultsDTCcount, faultsDTCtotal) is not touched: the ECM faults are added after the BODY ones.
	void faultsStartEcuSession(uint8_t ecu){
		faultsEcu              = ecu;
		faultsTxHeader.ExtId   = (ecu==FAULTS_ECU_ECM) ? 0x18DA10F1 : 0x18DA40F1;
		faultsRxReceived       = 0;
		faultsRxExpected       = 0;
		faultsRecordFill       = 0;
		faultsRxNextSN         = 1;
		faultsResponsePending  = 0;
		faultsTimer            = currentTime;
		faultsStateMachine     = 0;
		faultsTxHeader.DLC     = 3;
		faultsTxData[0]        = 0x02; // PCI: SF 2 byte
		faultsTxData[1]        = 0x10; // SID: DiagnosticSessionControl
		faultsTxData[2]        = 0x03; // sub: extendedDiagnosticSession
		can_tx(&faultsTxHeader, faultsTxData);
	}

	//readFaults ABS 10/10/2026 - the ABS is on the C2 bus: C2 reads it and C1 collects the faults over uart (uart.h, FAULTS
	//ABS PROTOCOL). Here only the start request is queued; the periodic message to C2 (processUART) then asks the faults
	//from faultsAbsNextIndex, and faultsAbsProcess decodes the answers. State 0 = waiting for C2, as for BODY and ECM.
	static void faultsStartAbs(void){
		faultsEcu              = FAULTS_ECU_ABS;
		faultsAbsNextIndex     = 0;
		faultsAbsInboxTail     = faultsAbsInboxHead; // answers of a previous reading are dropped
		faultsResponsePending  = 0;
		faultsTimer            = currentTime;
		faultsStateMachine     = 0;
		uint8_t tmpArr[2]={C2BusID,C2cmdAbsFaultsStart};
		addToUARTSendQueue(tmpArr, 2);
	}

	//the ECU being read has finished: failed=0 whole response decoded, failed=1 negative response or timeout.
	//BODY ok and list not full: the ECM is read too. BODY failed: TIMEOUT, as before. ECM ok or failed and list not full:
	//the ABS is read too (by C2). At the end the list is shown, with the faults of the ECUs that answered.
	void faultsEcuEnded(uint8_t failed){
		SNIFFER_DEBUG2(0x2509, ((uint32_t)faultsEcu<<8)|failed, ((uint32_t)faultsDTCtotal<<16)|faultsDTCcount); //read faults: one ECU finished. v1=byte1 ECU (0 BODY, 1 ECM, 2 ABS), byte0 1 if failed (refused/timeout), v2=high 16 bit valid DTC in total, low 16 bit DTC in the list //readFaults ECM 10/10/2026
		faultsResponsePending = 0;
		if(faultsEcu==FAULTS_ECU_BODY){
			if(failed){
				faultsStateMachine = 4; // TIMEOUT display
				faultsTimer        = currentTime;
				return;
			}
			faultsDTCbodyCount=faultsDTCcount;
			faultsDTCecmEnd=faultsDTCcount; //readFaults ABS 10/10/2026
			if(faultsDTCcount<FAULTS_DTC_MAX){
				faultsStartEcuSession(FAULTS_ECU_ECM); // the list has room: read the ECM too (display stays on WAIT)
				return;
			}
		}else if(faultsEcu==FAULTS_ECU_ECM){ //readFaults ABS 10/10/2026
			faultsDTCecmEnd=faultsDTCcount;
			if(faultsDTCcount<FAULTS_DTC_MAX){
				faultsStartAbs(); // the list has still room: the ABS too (display stays on WAIT)
				return;
			}
		}
		faultsDTCsubmenuIndex = 0;
		faultsStateMachine    = 3; // DTC list ready
	}

	//readFaults ABS 10/10/2026 - two hex chars ('0'-'9', 'A'-'F') to a byte, -1 if they are not hex digits
	static int16_t faultsHexByte(const uint8_t *p){
		int16_t v=0;
		for(uint8_t i=0; i<2; i++){
			uint8_t c=p[i];
			v=(int16_t)(v<<4);
			if(c>='0' && c<='9') v=(int16_t)(v+(c-'0'));
			else if(c>='A' && c<='F') v=(int16_t)(v+(c-'A'+10));
			else return -1;
		}
		return v;
	}

	//readFaults ABS 10/10/2026 - decodes the C1cmdAbsFaultsReply messages copied by the uart interrupt (main loop only).
	//'B' C2 is still reading, 'E' the ABS did not answer (or is busy with dyno/front brake): the list keeps BODY and ECM.
	//'R' the faults from index [6]: appended if it is the index asked, otherwise (late or repeated message) ignored.
	void faultsAbsProcess(void){
		while(faultsAbsInboxTail!=faultsAbsInboxHead){
			uint8_t m[UART_BUFFER_SIZE];
			for(uint8_t i=0; i<UART_BUFFER_SIZE; i++) m[i]=faultsAbsInbox[faultsAbsInboxTail][i];
			faultsAbsInboxTail=(uint8_t)((faultsAbsInboxTail+1)%FAULTS_ABS_INBOX_LEN);

			if(faultsEcu!=FAULTS_ECU_ABS || faultsStateMachine!=0) continue; //not collecting the ABS (any more): dropped
			SNIFFER_DEBUG2(0x250A, ((uint32_t)m[2])|((uint32_t)m[5]<<8)|((uint32_t)m[6]<<16), ((uint32_t)faultsAbsNextIndex<<8)|faultsDTCcount); //read faults: ABS answer from C2. v1=byte0 status ('B' reading, 'E' failed, 'R' ready), byte1 kept ('A'+n), byte2 first index ('A'+i), v2=byte1 index asked, byte0 DTC in the list

			if(m[2]=='B'){ faultsTimer=currentTime; continue; } //C2 is reading: the timeout restarts
			if(m[2]=='E'){ faultsEcuEnded(1); continue; }
			if(m[2]!='R') continue;

			int16_t total=faultsHexByte(&m[3]);
			uint8_t kept=(uint8_t)(m[5]-'A');
			uint8_t first=(uint8_t)(m[6]-'A');
			if(total<0 || kept>ABS_FAULTS_DTC_MAX || first!=faultsAbsNextIndex) continue;
			faultsTimer=currentTime;
			if(faultsAbsNextIndex==0) faultsDTCtotal=(uint16_t)(faultsDTCtotal+total); //the ABS total, counted once in "n/m"

			for(uint8_t j=0; j<2; j++){
				uint8_t i=(uint8_t)(first+j);
				if(i>=kept || faultsDTCcount>=FAULTS_DTC_MAX) break;
				int16_t b0=faultsHexByte(&m[7+6*j]);
				int16_t b1=faultsHexByte(&m[9+6*j]);
				int16_t b2=faultsHexByte(&m[11+6*j]);
				if(b0<0 || b1<0 || b2<0) break; //corrupted: asked again from this index
				faultsDTCbytes[faultsDTCcount][0]=(uint8_t)b0;
				faultsDTCbytes[faultsDTCcount][1]=(uint8_t)b1;
				faultsDTCbytes[faultsDTCcount][2]=(uint8_t)b2;
				faultsDTCcount++;
				faultsAbsNextIndex=(uint8_t)(i+1);
			}
			if(faultsAbsNextIndex>=kept || faultsDTCcount>=FAULTS_DTC_MAX) faultsEcuEnded(0); //all the ABS faults, or list full
		}
	}


#endif
