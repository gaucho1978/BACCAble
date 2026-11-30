// Fake hardware for the host simulation: time, CAN, the two serial lines and the flash pages.
// The board talks to the harness on stdin/stdout, one exchange per simulated millisecond.
//   board -> harness:  C <id> <ext> <dlc> <hex>   U <port> <hex>   F   then "." at the end of the step
//   harness -> board:  c <id> <ext> <dlc> <hex>   u <port> <hex>   g (run one more millisecond)   q (quit)
#include "stm32f0xx_hal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

#ifndef SIM_LOOPS_PER_MS
#define SIM_LOOPS_PER_MS 8
#endif
#define SHIFT 0x300000000000ULL
SCB_Type sim_scb; SysTick_Type sim_systick;
static uint32_t sim_ms=0;
static const char *flashFile=NULL;
int fw_main(void);

// ---- CAN
#define RXFIFO 3 //bxCAN keeps three frames
static struct { CAN_RxHeaderTypeDef h; uint8_t d[8]; } rxq[RXFIFO];
static int rxn=0; static unsigned rxLost=0;
HAL_StatusTypeDef HAL_CAN_Init(CAN_HandleTypeDef *h){ return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_ConfigFilter(CAN_HandleTypeDef *h, CAN_FilterTypeDef *f){ return HAL_OK; }
HAL_StatusTypeDef HAL_CAN_Start(CAN_HandleTypeDef *h){ return HAL_OK; }
uint32_t HAL_CAN_GetTxMailboxesFreeLevel(CAN_HandleTypeDef *h){ return 3; }
HAL_StatusTypeDef HAL_CAN_AddTxMessage(CAN_HandleTypeDef *h, CAN_TxHeaderTypeDef *t, uint8_t d[], uint32_t *mb){
	printf("C %x %d %u ", (unsigned)(t->IDE==CAN_ID_EXT ? t->ExtId : t->StdId), t->IDE==CAN_ID_EXT, (unsigned)t->DLC);
	for(unsigned i=0;i<t->DLC && i<8;i++) printf("%02x", d[i]);
	printf("\n"); if(mb) *mb=0; return HAL_OK;
}
uint32_t HAL_CAN_GetRxFifoFillLevel(CAN_HandleTypeDef *h, uint32_t f){ return (uint32_t)rxn; }
HAL_StatusTypeDef HAL_CAN_GetRxMessage(CAN_HandleTypeDef *h, uint32_t f, CAN_RxHeaderTypeDef *r, uint8_t d[]){
	if(!rxn) return HAL_ERROR;
	*r=rxq[0].h; memcpy(d,rxq[0].d,8); rxn--; memmove(&rxq[0],&rxq[1],sizeof(rxq[0])*rxn); return HAL_OK;
}

// ---- serial lines: port 2 = line between the three chips, port 1 = schizzaForte
typedef struct { UART_HandleTypeDef *h; uint8_t *rx; uint16_t rxLeft; uint32_t txDone; uint8_t txBusy; unsigned dropped; } simUart;
static simUart su[3];
static simUart *port(UART_HandleTypeDef *h){ return &su[h->Instance==USART1 ? 1 : 2]; }
HAL_StatusTypeDef HAL_HalfDuplex_Init(UART_HandleTypeDef *h){ port(h)->h=h; h->Instance->ISR|=USART_ISR_TC; h->Instance->CR1|=USART_CR1_RE|USART_CR1_TE; return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Receive_IT(UART_HandleTypeDef *h, uint8_t *b, uint16_t n){ simUart *u=port(h); u->h=h; u->rx=b; u->rxLeft=n; return HAL_OK; }
HAL_StatusTypeDef HAL_UART_Transmit_IT(UART_HandleTypeDef *h, uint8_t *b, uint16_t n){
	simUart *u=port(h); u->h=h; if(u->txBusy) return HAL_BUSY;
	printf("U %d ", h->Instance==USART1 ? 1 : 2); for(unsigned i=0;i<n;i++) printf("%02x", b[i]); printf("\n");
	u->txBusy=1; u->txDone=sim_ms+(n*10u*1000u+38399u)/38400u; h->Instance->ISR&=~USART_ISR_TC; return HAL_OK; //38400 baud, 10 bits per byte
}
static void uartBytes(int p, const char *hex){
	simUart *u=&su[p];
	for(;hex[0] && hex[1]; hex+=2){
		unsigned v; sscanf(hex,"%2x",&v);
		if(!u->h || !u->rxLeft || !(u->h->Instance->CR1 & USART_CR1_RE)){ u->dropped++; continue; }
		*u->rx++=(uint8_t)v;
		if(--u->rxLeft==0) HAL_UART_RxCpltCallback(u->h); //the firmware arms the next reception here
	}
}

// ---- flash
HAL_StatusTypeDef HAL_FLASH_Unlock(void){ return HAL_OK; }
static void flashSave(void){ if(!flashFile) return; FILE *f=fopen(flashFile,"wb"); if(f){ fwrite((void*)(SHIFT+0x08000000ULL),1,0x20000,f); fclose(f);} }
HAL_StatusTypeDef HAL_FLASH_Lock(void){ flashSave(); printf("F\n"); return HAL_OK; }
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *e, uint32_t *err){
	for(uint32_t p=0;p<e->NbPages;p++) memset((void*)(SHIFT+(uint32_t)e->PageAddress+p*FLASH_PAGE_SIZE),0xFF,FLASH_PAGE_SIZE);
	if(err) *err=0xFFFFFFFF; return HAL_OK;
}
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t addr, uint64_t data){
	uint8_t *p=(uint8_t*)(SHIFT+addr); int n= type==FLASH_TYPEPROGRAM_HALFWORD ? 2 : (type==FLASH_TYPEPROGRAM_WORD ? 4 : 8);
	for(int i=0;i<n;i++) p[i]&=(uint8_t)(data>>(8*i)); //flash bits only go from 1 to 0
	return HAL_OK;
}

// ---- everything else does nothing
HAL_StatusTypeDef HAL_Init(void){ return HAL_OK; }
void HAL_GPIO_Init(GPIO_TypeDef *g, GPIO_InitTypeDef *i){}
void HAL_GPIO_WritePin(GPIO_TypeDef *g, uint16_t p, GPIO_PinState s){}
void HAL_NVIC_EnableIRQ(IRQn_Type i){}
void HAL_NVIC_SetPriority(IRQn_Type i, uint32_t a, uint32_t b){}
HAL_StatusTypeDef HAL_RCCEx_PeriphCLKConfig(RCC_PeriphCLKInitTypeDef *p){ return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_ClockConfig(RCC_ClkInitTypeDef *c, uint32_t l){ return HAL_OK; }
HAL_StatusTypeDef HAL_RCC_OscConfig(RCC_OscInitTypeDef *o){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIMEx_ConfigBreakDeadTime(TIM_HandleTypeDef *h, const TIM_BreakDeadTimeConfigTypeDef *c){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIMEx_MasterConfigSynchronization(TIM_HandleTypeDef *h, const TIM_MasterConfigTypeDef *c){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_Base_Init(TIM_HandleTypeDef *h){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_ConfigClockSource(TIM_HandleTypeDef *h, const TIM_ClockConfigTypeDef *c){ return HAL_OK; }
void HAL_TIM_MspPostInit(TIM_HandleTypeDef *h){}
HAL_StatusTypeDef HAL_TIM_PWM_ConfigChannel(TIM_HandleTypeDef *h, const TIM_OC_InitTypeDef *c, uint32_t ch){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_Init(TIM_HandleTypeDef *h){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_Start_DMA(TIM_HandleTypeDef *h, uint32_t ch, const uint32_t *d, uint16_t n){ return HAL_OK; }
HAL_StatusTypeDef HAL_TIM_PWM_Stop_DMA(TIM_HandleTypeDef *h, uint32_t ch){ return HAL_OK; }

// ---- time and the exchange with the harness
uint32_t HAL_GetTick(void){ return sim_ms; }
static void stepMs(void){
	char line[256];
	printf(".\n"); fflush(stdout);
	for(;;){
		if(!fgets(line,sizeof line,stdin)) exit(0);
		if(line[0]=='g') break;
		if(line[0]=='q'){ fprintf(stderr,"%s: can frames lost %u, serial bytes dropped %u\n",SIM_BOARD,rxLost,su[2].dropped); exit(0); }
		if(line[0]=='c'){
			unsigned id,ext,dlc; char hex[32]=""; sscanf(line+1,"%x %u %u %31s",&id,&ext,&dlc,hex);
			if(rxn>=RXFIFO){ rxLost++; continue; }
			memset(&rxq[rxn],0,sizeof rxq[rxn]);
			rxq[rxn].h.IDE=ext?CAN_ID_EXT:CAN_ID_STD; rxq[rxn].h.RTR=CAN_RTR_DATA; rxq[rxn].h.DLC=dlc;
			if(ext) rxq[rxn].h.ExtId=id; else rxq[rxn].h.StdId=id;
			for(unsigned i=0;i<dlc && i<8;i++){ unsigned v=0; sscanf(hex+2*i,"%2x",&v); rxq[rxn].d[i]=(uint8_t)v; }
			rxn++;
		}
		if(line[0]=='u'){ int p; char hex[200]=""; sscanf(line+1,"%d %199s",&p,hex); if(p==1||p==2) uartBytes(p,hex); }
	}
	sim_ms++;
	for(int p=1;p<=2;p++) if(su[p].txBusy && sim_ms>=su[p].txDone){ su[p].txBusy=0; su[p].h->Instance->ISR|=USART_ISR_TC; HAL_UART_TxCpltCallback(su[p].h); }
}
void HAL_Delay(uint32_t ms){ while(ms--) stepMs(); }
void sim_loop_hook(void){ static unsigned n=0; if(++n%SIM_LOOPS_PER_MS==0) stepMs(); }
void sim_wfi(void){ stepMs(); }
void sim_reset(void){ printf("R\n"); fflush(stdout); exit(3); }

#undef main
int main(int argc, char **argv){
	void *a=mmap((void*)(SHIFT+0x40000000ULL),0x08002000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|MAP_FIXED,-1,0);
	void *b=mmap((void*)(SHIFT+0x08000000ULL),0x20000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|MAP_FIXED,-1,0);
	void *c=mmap((void*)(SHIFT+0x1FFFC000ULL),0x4000,PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANON|MAP_FIXED,-1,0);
	if(a==MAP_FAILED||b==MAP_FAILED||c==MAP_FAILED){ perror("mmap"); return 2; }
	memset(b,0xFF,0x20000);
	if(argc>1){ flashFile=argv[1]; FILE *f=fopen(flashFile,"rb"); if(f){ fread(b,1,0x20000,f); fclose(f);} }
	return fw_main();
}
