/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           IRQ_timer.c
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        functions to manage T0 and T1 interrupts
** Correlated files:    timer.h
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include <string.h>
#include "LPC17xx.h"
#include "timer.h"
#include "../GLCD/GLCD.h" 
#include "../TouchPanel/TouchPanel.h"
#include <stdio.h> /*for sprintf*/
#include "../common.h"

static int speaker_state = 0;


void TIMER0_IRQHandler (void)
{
	if(game_state==PLAYING){
		move_piece(0,1,0);
	}	
  LPC_TIM0->IR = 1;			/* clear interrupt flag */
  return;
}


void TIMER1_IRQHandler (void)
{
  LPC_TIM1->IR = 1;			/* clear interrupt flag */
  return;
}

void TIMER2_IRQHandler(void) {
    if (LPC_TIM2->IR & 1) {
        LPC_TIM2->IR = 1;

        speaker_state = !speaker_state;

        if (speaker_state)
            LPC_DAC->DACR = (0x180 << 6);
        else
            LPC_DAC->DACR = 0;
    }
}
/******************************************************************************
**                            End Of File
******************************************************************************/
