
#include "LPC17xx.h"
#include "timer.h"

void init_timer(uint8_t timer_num, uint32_t TimerInterval) {
    if (timer_num == 0) {
        LPC_TIM0->MR0 = TimerInterval;
        LPC_TIM0->MCR = 3;
        NVIC_EnableIRQ(TIMER0_IRQn);
		}
		else if ( timer_num == 1 ){
				LPC_TIM1->MR0 = TimerInterval;
				LPC_TIM1->MCR = 3;				/* Interrupt and Reset on MR0 */
				NVIC_EnableIRQ(TIMER1_IRQn);
    } else {
			LPC_SC->PCONP |= (1 << 22);
			
        // Configurazione Timer 2 per Audio
        LPC_TIM2->MR0 = TimerInterval;
        LPC_TIM2->MCR = 3; // Interrupt e Reset su MR0
        LPC_TIM2->TCR = 0; // Disabilitato inizialmente
        NVIC_EnableIRQ(TIMER2_IRQn);
    }
}

void enable_timer(uint8_t timer_num) {
    if (timer_num == 0)
        LPC_TIM0->TCR = 1;
		else if (timer_num == 1) 
			LPC_TIM1->TCR = 1;
		else if (timer_num == 2) 
			LPC_TIM2->TCR = 1; 
}

void disable_timer(uint8_t timer_num) {
    if (timer_num == 0)
        LPC_TIM0->TCR = 0;
		else if (timer_num == 1) 
			LPC_TIM1->TCR = 0; 
		else if (timer_num == 2) 
			LPC_TIM2->TCR = 0; 
}

void reset_timer(uint8_t timer_num) {
    if (timer_num == 0) {
        LPC_TIM0->TCR = 2;
        LPC_TIM0->TCR = 1;
    }
		else if (timer_num == 1) {
        LPC_TIM1->TCR = 2;
        LPC_TIM1->TCR = 1;
    }
    else if (timer_num == 2) {
        LPC_TIM2->TCR = 2;
        LPC_TIM2->TCR = 1;
    }
}

/******************************************************************************
**                            End Of File
******************************************************************************/
