#ifndef INC_SNIFFER_HOST_TX_H_
#define INC_SNIFFER_HOST_TX_H_
//sniffer host tx: frames sent on the bus on request of the usb host, while the SNIFFER function is running.
//Pure logic: no HAL, no globals of the firmware. Built into the host test as it is.
//
//The host writes 16 byte records, same size as the ones it reads:
//  byte 0     : 0xB0 | DLC   send one frame (DLC 0..8)
//               0xD1         arm: sending is refused until this record arrives
//               0xD0         disarm
//  byte 1..3  : 'B' 'A' 'C'  guard, a record without it is not a record
//  byte 4..7  : can id, 32 bit little endian. Above 0x7FF it is sent as a 29 bit id; bit 31 forces 29 bit.
//               arm record: 'E' 'N' 'T' 'X'
//  byte 8..15 : payload
//Sending is disarmed at every start of the function, so a port opened by a program that knows nothing
//about this (a modem probe, a terminal) cannot put a frame on the bus: it needs the guard and the arm record.
//Bytes that do not form a record are skipped one at a time until a record start is found again.
//
//Answers go back as debug records (0xC0|N), code point in byte 4..5:
#define SNIFFER_HOST_ACK_ARMED		0x7E00	//value 1 = 1 armed, 0 disarmed
#define SNIFFER_HOST_ACK_REFUSED	0x7E01	//send record while disarmed. value 1 = can id
#define SNIFFER_HOST_ACK_QUEUE_FULL	0x7E02	//the can tx queue had no room. value 1 = can id
#define SNIFFER_HOST_ACK_BUS_SILENT	0x7E03	//no frame received in the last second: a frame sent now would never be
											//acknowledged and the controller would repeat it forever. value 1 = can id
#define SNIFFER_HOST_ACK_STATUS		0x7E10	//once a second, also on a silent bus, so the host can tell a silent bus from a
											//board that stopped. value 1 = frames received in that second, value 2 = bus error word

#include <stdint.h>

#define SNIFFER_HOST_RECORD_SIZE	16
#define SNIFFER_HOST_SEND_NIBBLE	0xB0
#define SNIFFER_HOST_ARM			0xD1
#define SNIFFER_HOST_DISARM			0xD0

void    snifferHostReset(void);									//disarms, drops a partial record, bus counted as silent
uint8_t snifferHostArmed(void);
void    snifferHostRxBytes(const uint8_t *buf, uint32_t len);	//bytes arrived from usb
void    snifferHostNoteRx(void);								//one frame received from the bus
void    snifferHostTick(uint32_t now, uint32_t busErrors);		//every main loop iteration, now in ms

#define SNIFFER_HOST_STATUS_MS		1000
#define SNIFFER_HOST_SILENT_MS		1000

//supplied by the firmware (functions_Common.c) or by the host test
uint8_t snifferHostSendFrame(uint32_t id, uint8_t extended, uint8_t dlc, const uint8_t *data); //1 = queued
void    snifferHostAck(uint16_t code, uint32_t value1, uint32_t value2);

#endif
