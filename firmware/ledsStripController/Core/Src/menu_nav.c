#include "menu_nav.h"
#include <stddef.h>

//main menu. Rows: 0 title, 1 Show Parameters, 2 Read Faults, 3 Clear Faults, 4 Immobilizer, 5 Toggle DYNO, 6 Toggle ESC/TC,
//7 Front Brake, 8 4WD, 9 Main Setup Menu, 10 Params Setup Menu, 11 Enable HAS, 12 Toggle Exhaust, 13 Save Log to File,
//14 Reset Statistics, 15 Hold Mode, 16 Play Jingle, 17 Auto Scroll, 18 ECM DTC, 19 Cold Alarm, 20 DNA page.
//Groups: 0 parameters, 1 screen functions, 2 car functions, 3 setup menus, 4 service.
const uint8_t mainMenuOrder[MAIN_MENU_ROWS]={0,1, 15,17,20,18,19, 4,5,6,7,8,11,12,16, 9,10, 2,3,13,14};
const uint8_t mainMenuGroup[MAIN_MENU_ROWS]={0,0, 1,1,1,1,1,     2,2,2,2,2,2,2,2,    3,3,  4,4,4,4};

//setup menu. Rows: 0 SAVE&EXIT, 1 Start&Stop, 2 LaunchTorque, 3 Led Controller, 4 Shift Indicator, 5 Shift RPM, 6 My23 IPC,
//7 Regen. Alert, 8 Seatbelt Alarm, 9 Route Messages, 10 ESC/TC Custom., 11 Dyno, 12 ACC Virtual Pad, 13 Brakes Override,
//14 4WD Disabler, 15 Clear Faults, 16 Read Faults, 17 Remote Start, 18 Diesel Params, 19 Odometer Blink, 20 Pedal Booster,
//21 Pedal Power, 22 Park Mirror, 23 ACC Autostart, 24 Close Windows, 25 Open Windows, 26 HAS Virtual Pad, 27 Exhaust Flap,
//28 Front Park Mute, 29 SNIFFER, 30 ELM327, 31 DNA Memory, 32 Jingle, 33 ECM Watch, 34 Warnings, 35 Screen Rate, 36 4WD Note,
//37 EXIT NO SAVE, 38 Cold Alarm.
//Groups: 0 the two exits, 1 screen, 2 engine, 3 assistants, 4 comfort, 5 service.
const uint8_t setupMenuOrder[SETUP_MENU_ROWS]={0,37, 35,34,33,36,38,4,5,9,6,7,18, 1,31,2,20,21,27,32, 10,11,14,13,12,23,26, 8,22,24,25,28,19,3, 15,16,17,29,30};
const uint8_t setupMenuGroup[SETUP_MENU_ROWS]={0,0,  1,1,1,1,1,1,1,1,1,1,1,        2,2,2,2,2,2,2,       3,3,3,3,3,3,3,        4,4,4,4,4,4,4,       5,5,5,5,5};
const char setupGroupLetter[SETUP_MENU_GROUPS]={' ','S','E','A','C','V'};
const char * const setupGroupName[SETUP_MENU_GROUPS]={"","SCREEN","ENGINE","ASSIST","COMFORT","SERVICE"};
const char * const mainGroupName[MAIN_MENU_GROUPS]={"","SCREEN","CAR","SETUP","SERVICE"};

static uint8_t shown(const uint8_t *vis, uint8_t pos){ return vis==NULL || vis[pos]; }

uint8_t navFind(const uint8_t *order, uint8_t n, uint8_t row){
	for(uint8_t i=0;i<n;i++) if(order[i]==row) return i;
	return 0;
}

uint8_t navStep(const uint8_t *vis, uint8_t n, uint8_t pos, int8_t dir){
	if(n==0) return 0;
	if(pos>=n) pos=0;
	uint8_t p=pos;
	for(uint8_t k=0;k<n;k++){
		p=(dir>0) ? (uint8_t)((p+1)%n) : (uint8_t)((p+n-1)%n);
		if(shown(vis,p)) return p;
	}
	return pos; //nothing else is shown
}

uint8_t navJump(const uint8_t *group, const uint8_t *vis, uint8_t n, uint8_t pos, int8_t dir, uint8_t minSteps, uint8_t maxSteps){
	if(n==0) return 0;
	if(pos>=n) pos=0;
	uint8_t p=pos;
	for(uint8_t k=1;k<=maxSteps;k++){
		uint8_t q=navStep(vis,n,p,dir);
		if(q==p) return p; //nothing else is shown
		if(dir>0){
			if(q<=p) return q; //wrapped: the list starts again
			uint8_t boundary=(group[q]!=group[p]);
			p=q;
			if(boundary && k>=minSteps) return p;
		}else{
			p=q;
			uint8_t prev=navStep(vis,n,p,-1);
			if((prev>=p || group[prev]!=group[p]) && k>=minSteps) return p; //first shown row of the list or of its group
		}
	}
	return p;
}

void navTitle(uint8_t *line, uint8_t len, const char *name){
	uint8_t n=0;
	for(uint8_t i=0;i<len;i++) line[i]=' ';
	const char *parts[3]={"== ",name," =="};
	for(uint8_t k=0;k<3;k++) for(const char *c=parts[k]; *c && n<len; c++) line[n++]=(uint8_t)*c;
}

void navPosition(const uint8_t *group, const uint8_t *vis, uint8_t n, uint8_t pos, uint8_t *index, uint8_t *count){
	uint8_t idx=0, cnt=0;
	for(uint8_t i=0;i<n;i++){
		if(!shown(vis,i)) continue;
		if(group!=NULL && pos<n && group[i]!=group[pos]) continue;
		cnt++;
		if(i<=pos) idx=cnt;
	}
	*index=idx; *count=cnt;
}

void navTail(uint8_t *tail6, char letter, uint8_t index, uint8_t count){
	for(uint8_t i=0;i<6;i++) if(tail6[i]!=0 && tail6[i]!=' ') return; //the row uses these characters
	if(index>99 || count>99 || count==0) return;
	char t[7]; uint8_t n=0;
	if(letter!=' ') t[n++]=letter;
	if(index>=10) t[n++]=(char)('0'+index/10);
	t[n++]=(char)('0'+index%10);
	t[n++]='/';
	if(count>=10) t[n++]=(char)('0'+count/10);
	t[n++]=(char)('0'+count%10);
	for(uint8_t i=0;i<6;i++) tail6[i]=(i<6-n) ? ' ' : (uint8_t)t[i-(6-n)]; //right aligned: a space before it when it fits
}
