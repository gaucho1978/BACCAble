// host replacement of the CMSIS core header: types and no-op interrupt control
#ifndef SIM_CORE_CM0_H
#define SIM_CORE_CM0_H
#include <stdint.h>
#define __I volatile const
#define __O volatile
#define __IO volatile
#define __IM volatile const
#define __OM volatile
#define __IOM volatile
#define __STATIC_INLINE static inline
#define __INLINE inline
#define __weak __attribute__((weak))
#define __packed __attribute__((packed))
#define __ALIGN_BEGIN
#define __ALIGN_END
#define __NOP() ((void)0)
#define __WFI() sim_wfi()
#define __disable_irq() ((void)0)
#define __enable_irq() ((void)0)
#define UNUSED(x) ((void)(x))
typedef struct { volatile uint32_t CPUID, ICSR, RESERVED0, AIRCR, SCR, CCR, RESERVED1, SHP[2], SHCSR; } SCB_Type;
typedef struct { volatile uint32_t CTRL, LOAD, VAL, CALIB; } SysTick_Type;
extern SCB_Type sim_scb; extern SysTick_Type sim_systick;
#define SCB (&sim_scb)
#define SysTick (&sim_systick)
#define SCB_SCR_SLEEPDEEP_Msk (1UL<<2)
#define SysTick_CTRL_TICKINT_Msk (1UL<<1)
#define SysTick_CTRL_ENABLE_Msk 1UL
#define SysTick_CTRL_CLKSOURCE_Msk (1UL<<2)
void sim_wfi(void); void sim_reset(void);
static inline void NVIC_EnableIRQ(int n){(void)n;}
static inline void NVIC_DisableIRQ(int n){(void)n;}
static inline void NVIC_ClearPendingIRQ(int n){(void)n;}
static inline void NVIC_SetPriority(int n, uint32_t p){(void)n;(void)p;}
static inline void NVIC_SystemReset(void){ sim_reset(); }
static inline uint32_t __get_PRIMASK(void){return 0;}
static inline void __set_PRIMASK(uint32_t v){(void)v;}
static inline void __set_MSP(uint32_t v){(void)v;}
#endif
