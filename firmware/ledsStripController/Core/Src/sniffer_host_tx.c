//see sniffer_host_tx.h
#include "sniffer_host_tx.h"

static uint8_t hostRecord[SNIFFER_HOST_RECORD_SIZE];
static uint8_t hostRecordLength;
static uint8_t hostArmed;
static uint8_t  hostBusSeen;		//a frame arrived since the reset
static uint8_t  hostStatusStarted;
static uint32_t hostNow;			//time of the last tick
static uint32_t hostLastRx;		//time of the last received frame
static uint32_t hostLastStatus;
static uint32_t hostRxInPeriod;

void snifferHostReset(void){
	hostRecordLength=0;
	hostArmed=0;
	hostBusSeen=0;
	hostStatusStarted=0;
	hostRxInPeriod=0;
}

void snifferHostNoteRx(void){
	hostBusSeen=1;
	hostLastRx=hostNow;
	hostRxInPeriod++;
}

void snifferHostTick(uint32_t now, uint32_t busErrors){
	hostNow=now;
	if(!hostStatusStarted){
		hostStatusStarted=1;
		hostLastStatus=now;
		return;
	}
	if(now-hostLastStatus>=SNIFFER_HOST_STATUS_MS){
		hostLastStatus=now;
		snifferHostAck(SNIFFER_HOST_ACK_STATUS, hostRxInPeriod, busErrors);
		hostRxInPeriod=0;
	}
}

uint8_t snifferHostArmed(void){
	return hostArmed;
}

//1 while the bytes collected so far can still be the beginning of a record
static uint8_t hostPrefixValid(void){
	static const uint8_t hostGuard[3]={'B','A','C'};
	uint8_t first=hostRecord[0];
	uint8_t i;
	if(first!=SNIFFER_HOST_ARM && first!=SNIFFER_HOST_DISARM){
		if((first&0xF0)!=SNIFFER_HOST_SEND_NIBBLE || (first&0x0F)>8) return 0;
	}
	for(i=1; i<hostRecordLength && i<4; i++){
		if(hostRecord[i]!=hostGuard[i-1]) return 0;
	}
	return 1;
}

static void hostExecute(void){
	uint32_t id=(uint32_t)hostRecord[4] | ((uint32_t)hostRecord[5]<<8) | ((uint32_t)hostRecord[6]<<16) | ((uint32_t)hostRecord[7]<<24);
	uint8_t first=hostRecord[0];
	uint8_t extended;

	if(first==SNIFFER_HOST_DISARM){
		hostArmed=0;
		snifferHostAck(SNIFFER_HOST_ACK_ARMED, 0, 0);
		return;
	}
	if(first==SNIFFER_HOST_ARM){
		hostArmed=(hostRecord[4]=='E' && hostRecord[5]=='N' && hostRecord[6]=='T' && hostRecord[7]=='X');
		snifferHostAck(SNIFFER_HOST_ACK_ARMED, hostArmed, 0);
		return;
	}
	extended=(id>0x7FF);
	id&=0x1FFFFFFF;
	if(!hostArmed){
		snifferHostAck(SNIFFER_HOST_ACK_REFUSED, id, 0);
		return;
	}
	if(!hostBusSeen || hostNow-hostLastRx>SNIFFER_HOST_SILENT_MS){
		snifferHostAck(SNIFFER_HOST_ACK_BUS_SILENT, id, 0);
		return;
	}
	if(!snifferHostSendFrame(id, extended, first&0x0F, &hostRecord[8])) snifferHostAck(SNIFFER_HOST_ACK_QUEUE_FULL, id, 0);
}

void snifferHostRxBytes(const uint8_t *buf, uint32_t len){
	uint32_t i;
	uint8_t  k;
	for(i=0; i<len; i++){
		hostRecord[hostRecordLength++]=buf[i];
		//drop leading bytes until what is left can be the beginning of a record
		while(hostRecordLength>0 && !hostPrefixValid()){
			hostRecordLength--;
			for(k=0; k<hostRecordLength; k++) hostRecord[k]=hostRecord[k+1];
		}
		if(hostRecordLength==SNIFFER_HOST_RECORD_SIZE){
			hostExecute();
			hostRecordLength=0;
		}
	}
}
