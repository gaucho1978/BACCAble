//host test of sniffer_host_tx.c: records written by the usb host while the SNIFFER function runs
#include <stdio.h>
#include <string.h>
#include "sniffer_host_tx.h"

static int fails, sent, acks, queueRoom;
static uint32_t lastId, lastAckValue, lastAckValue2, now; static uint16_t lastAck; static int statuses;
static uint8_t lastExt, lastDlc, lastData[8];
#define CK(c,m) do{ if(c) printf("ok   %s\n",m); else { printf("FAIL %s\n",m); fails++; } }while(0)

uint8_t snifferHostSendFrame(uint32_t id, uint8_t extended, uint8_t dlc, const uint8_t *data){
	if(queueRoom==0) return 0;
	queueRoom--; sent++; lastId=id; lastExt=extended; lastDlc=dlc; memcpy(lastData,data,8);
	return 1;
}
void snifferHostAck(uint16_t code, uint32_t value, uint32_t value2){ if(code==SNIFFER_HOST_ACK_STATUS){ statuses++; lastAckValue2=value2; lastId=value; return; } acks++; lastAck=code; lastAckValue=value; }
static void alive(void){ now+=10; snifferHostTick(now,0); snifferHostNoteRx(); }

static void rec(uint8_t *r, uint8_t first, uint32_t id, const uint8_t *d){
	memset(r,0,16); r[0]=first; r[1]='B'; r[2]='A'; r[3]='C';
	r[4]=id; r[5]=id>>8; r[6]=id>>16; r[7]=id>>24;
	if(d) memcpy(r+8,d,8);
}
static void zero(void){ sent=0; acks=0; queueRoom=100; lastAck=0; alive(); }
static void arm(void){ uint8_t r[16]; rec(r,SNIFFER_HOST_ARM,0x58544E45,0); snifferHostRxBytes(r,16); }

int main(void){
	uint8_t r[16], big[64], d[8]={1,2,3,4,5,6,7,8};
	int i;

	snifferHostReset(); zero();
	rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==0 && lastAck==SNIFFER_HOST_ACK_REFUSED && lastAckValue==0x1EF,"send before arm: refused, nothing sent");

	zero(); rec(r,SNIFFER_HOST_ARM,0x11223344,0); snifferHostRxBytes(r,16);
	CK(!snifferHostArmed() && lastAck==SNIFFER_HOST_ACK_ARMED && lastAckValue==0,"arm record with a wrong key: stays disarmed");

	zero(); arm();
	CK(snifferHostArmed() && lastAck==SNIFFER_HOST_ACK_ARMED && lastAckValue==1,"arm record: armed and acknowledged");

	zero(); rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==1 && acks==0 && lastId==0x1EF && !lastExt && lastDlc==8 && !memcmp(lastData,d,8),"11 bit frame, 8 bytes");

	zero(); rec(r,0xB3,0x18DA40F1,d); snifferHostRxBytes(r,16);
	CK(sent==1 && lastId==0x18DA40F1 && lastExt && lastDlc==3,"id above 0x7FF goes out as 29 bit, dlc 3");

	zero(); rec(r,0xB0,0x80000123,0); snifferHostRxBytes(r,16);
	CK(sent==1 && lastId==0x123 && lastExt && lastDlc==0,"bit 31 forces 29 bit for a small id, dlc 0");

	zero(); rec(r,0xB9,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==0 && acks==0,"dlc 9: not a record");

	zero(); rec(r,0xB8,0x1EF,d); r[2]='X'; snifferHostRxBytes(r,16);
	CK(sent==0 && acks==0,"wrong guard: not a record");

	zero(); rec(r,0xB8,0x2F0,d); for(i=0;i<16;i++) snifferHostRxBytes(r+i,1);
	CK(sent==1 && lastId==0x2F0,"record split into single bytes");

	zero(); memset(big,0xB8,7); big[7]='A'; big[8]='T'; big[9]='\r'; rec(big+10,0xB2,0x305,d); rec(big+26,0xB1,0x307,d);
	snifferHostRxBytes(big,42);
	CK(sent==2 && lastId==0x307 && lastDlc==1,"junk before two records: both found");

	zero(); memcpy(big,"AT+GCAP\rATZ\rATE0\r\x00\xff\xb8" "BA",23); for(i=0;i<50;i++) snifferHostRxBytes(big,23);
	CK(sent==0 && acks==0,"modem probe text: nothing sent");

	zero(); rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,10); rec(r,0xB8,0x3E0,d); snifferHostRxBytes(r,16);
	CK(sent<=1,"record cut short then a new one: at most one frame");

	snifferHostReset(); arm(); zero(); queueRoom=2;
	for(i=0;i<4;i++){ rec(big+16*i,0xB8,0x100+i,d); } snifferHostRxBytes(big,64);
	CK(sent==2 && acks==2 && lastAck==SNIFFER_HOST_ACK_QUEUE_FULL && lastAckValue==0x103,"queue full: 2 sent, 2 reported");

	zero(); rec(r,SNIFFER_HOST_DISARM,0,0); snifferHostRxBytes(r,16); rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==0 && !snifferHostArmed() && lastAck==SNIFFER_HOST_ACK_REFUSED,"disarm record: next send refused");

	arm(); snifferHostReset(); zero(); rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==0,"new session (reset): disarmed again");

	snifferHostReset(); now+=10; snifferHostTick(now,0); arm(); sent=0; acks=0; queueRoom=100;
	rec(r,0xB8,0x1EF,d); snifferHostRxBytes(r,16);
	CK(sent==0 && lastAck==SNIFFER_HOST_ACK_BUS_SILENT && lastAckValue==0x1EF,"armed, no frame ever received: send refused, bus silent");
	alive(); sent=0; snifferHostRxBytes(r,16);
	CK(sent==1,"one frame received: send goes out");
	now+=1000; snifferHostTick(now,0); sent=0; snifferHostRxBytes(r,16);
	CK(sent==1,"last frame 1000 ms ago: still sent");
	now+=1; snifferHostTick(now,0); sent=0; snifferHostRxBytes(r,16);
	CK(sent==0 && lastAck==SNIFFER_HOST_ACK_BUS_SILENT,"last frame 1001 ms ago: refused");

	snifferHostReset(); now+=5; snifferHostTick(now,0); statuses=0;
	for(i=0;i<999;i++){ now++; snifferHostTick(now,0); if(i%10==0) snifferHostNoteRx(); }
	CK(statuses==0,"999 ms after the start: no status yet");
	now++; snifferHostTick(now,0x5A);
	CK(statuses==1 && lastId==100 && lastAckValue2==0x5A,"1000 ms: one status, 100 frames, error word passed");
	for(i=0;i<3000;i++){ now++; snifferHostTick(now,0); }
	CK(statuses==4 && lastId==0,"silent bus: one status a second, 0 frames");
	now=0xFFFFFF00u; snifferHostReset(); snifferHostTick(now,0); statuses=0;
	for(i=0;i<2000;i++){ now++; snifferHostTick(now,0); }
	CK(statuses==2,"time counter wraps: still one status a second");

	printf("%d fails\n",fails);
	return fails?1:0;
}
