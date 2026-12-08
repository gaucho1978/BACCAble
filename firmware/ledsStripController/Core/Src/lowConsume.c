#include "lowConsume.h"
#include "can.h" //wake on can errors 08/12/2026 - can_disable()/can_enable()

#if defined(C1baccable)

	//wake on can errors 08/12/2026 - BEGIN
	//While sleeping, CAN_LOW_CONSUME puts in low power also the transceiver of C1 (its RS pin is on the same net,
	//see the schematic, U11 pin 8). On some boards that transceiver, in low power, still passes the bus activity but
	//distorted: the controller sees only reception errors, never a valid frame, so lastReceivedCanMsgTime is never
	//updated and C1 never wakes up. With the bus really asleep there are no errors at all, so reception errors are a
	//reliable sign that the bus woke up: if the receive error counter grew by at least LOWCONSUME_WAKE_REC_DELTA since
	//sleep began, or the controller went error passive or bus off, C1 wakes up as if a frame had been received.
	#define LOWCONSUME_WAKE_REC_DELTA 8
	static uint8_t lowConsumeRecAtSleep=0; //receive error counter when sleep began

	static uint8_t lowConsumeCanErrorsSeen(void){
		uint32_t esr=CAN->ESR;
		uint8_t rec=(uint8_t)((esr >> 24) & 0xFF);
		if(esr & (CAN_ESR_EPVF | CAN_ESR_BOFF)) return 1;
		if(rec >= lowConsumeRecAtSleep && (uint8_t)(rec - lowConsumeRecAtSleep) >= LOWCONSUME_WAKE_REC_DELTA) return 1;
		return 0;
	}
	//wake on can errors 08/12/2026 - END

	// Initialize GPIOs
	void lowConsume_init(void){
		__HAL_RCC_GPIOA_CLK_ENABLE();
		GPIO_InitTypeDef GPIO_InitStruct;
		GPIO_InitStruct.Pin = CHIP_LOW_CONSUME_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD; //open drain so that when we set it to 1 it stays float (the other chip will set it to 3,3V)
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
		Remove_Reset_From_Other_Chips();


		GPIO_InitStruct.Pin = CAN_LOW_CONSUME_Pin;
		GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP; //we need to be able to set it to 3,3V
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
		CAN_LOW_CONSUME_Off();


		//HAL_GPIO_WritePin(CAN_LOW_CONSUME, 1);
		//HAL_GPIO_WritePin(CHIP_LOW_CONSUME, 0);
	}


	void Reset_Other_Chips(void){
		HAL_GPIO_WritePin(CHIP_LOW_CONSUME, 0); // resets the other chips
	}


	void Remove_Reset_From_Other_Chips(void){
		HAL_GPIO_WritePin(CHIP_LOW_CONSUME, 1); // remove reset of other chips
	}

	void CAN_LOW_CONSUME_On(void){
		HAL_GPIO_WritePin(CAN_LOW_CONSUME, 1); //set other can transceivers to Sleep
	}

	void CAN_LOW_CONSUME_Off(void){
		HAL_GPIO_WritePin(CAN_LOW_CONSUME, 0); //set other can transceivers to wakeUp
	}


	// Process time-based events
	void lowConsume_process(void){
		//if(lowConsumeIsActive==0) onboardLed_red_on();
		//statistics_0_100_started++;
		if(lowConsumeIsActive){ //se siamo in basso consumo

			//se l'ultimo messaggio ricevuto é meno vecchio di 5 secondi, risveglia gli altri chip
			//wake on can errors 08/12/2026 - or if the bus woke up but the low power transceiver gives only errors
			uint8_t wakeOnErrors=lowConsumeCanErrorsSeen();
			if(currentTime-lastReceivedCanMsgTime<TIMING__C1____CAN_ACTIVITY_WINDOW_FOR_WAKEUP_MS || wakeOnErrors){
				if(wakeOnErrors){
					//the controller collected only errors: restart it (clears error passive/bus off at once) and count
					//the wake up as bus activity, otherwise the inactivity timeout would put C1 back to sleep at once.
					//The transceivers are back to normal mode in wakeUpAllProcessorsAndTransceivers() just below.
					can_disable();
					can_enable();
					lastReceivedCanMsgTime=currentTime;
				}

				wakeUpAllProcessorsAndTransceivers();

				restartUart(&huart2);//restart serial line between chips

				lowConsumeIsActive=0;

				allProcessorsWakeupTime=currentTime;
				instructSlaveBoardsTriggerEnabled=1;
				dnaMemoryWakeUp=1; //the car slept: DNA memory setting read again, drive style restored at the next engine start //DNA memory 18/10/2026
			}
		}else{ //altrimenti se non siamo in basso consumo
			//se l'ultimo messaggio ricevuto é piú vecchio di 2,5 secondi, riduci i consumi
			if(currentTime-lastReceivedCanMsgTime>TIMING__C1____CAN_INACTIVITY_TIMEOUT_BEFORE_SLEEP_MS){
				//sniffer function 24/08/2026 / elm327 function 26/08/2026 - never sleep while a recording or a
				//diagnostic session is running, on this chip or on a slave. elm327InUse covers the waiting phase
				//too: giving up on it is elm327CheckActivationTimeout()'s job, not low consume's.
				if(usbConnectedToSlave==0 && snifferInUse==0 && elm327InUse==0){
					lowConsumeIsActive=1;

					pauseUart(&huart2); //stop serial line between chips

					reduceConsumption();
				}
			}
		}
	}

	void reduceConsumption(void){
		CAN_LOW_CONSUME_On(); //reduce consumption of other can transceivers (set then as only RX)

		Reset_Other_Chips(); //reduce consumption of other chips (left under reset)
		lowConsumeRecAtSleep=(uint8_t)((CAN->ESR >> 24) & 0xFF); //wake on can errors 08/12/2026
		front_brake_forced=0;//ensure we disabled relative functions status in master baccable
		DynoModeEnabledOnMaster=0;//ensure we disabled dyno status on master baccable too
		onboardLed_blue_on();
		//if(lowConsumeIsActive==1) onboardLed_red_on();



	}

	void wakeUpAllProcessorsAndTransceivers(void){
		if(lowConsumeIsActive){
			CAN_LOW_CONSUME_Off(); //wake up transceivers
			Remove_Reset_From_Other_Chips(); //wake up other processors
			onboardLed_blue_on();
		}
	}
#endif
