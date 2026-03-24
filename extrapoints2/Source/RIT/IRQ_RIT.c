#include "RIT.h"
#include "../common.h"
#include "../timer/timer.h"
#include "GLCD/GLCD.h" 
#include "TouchPanel/TouchPanel.h"

extern int request_rectangle;
extern volatile int slow_down_active;

void RIT_IRQHandler(void){	
	
	static int last_up=1, last_left=1, last_right=1, last_k1=1, last_k2=1;
	static int soft_drop_active=0;
	
	uint32_t p1=LPC_GPIO1->FIOPIN;
	uint32_t p2=LPC_GPIO2->FIOPIN;
	
	LPC_RIT->RICTRL |= 0x1;
	
	// --- EXTRAPOINT 2: GESTIONE VELOCITÀ ---
		if (game_state == PLAYING) {
        ADC_start_conversion(); // Richiede nuova conversione
        update_speed_adc();     // Legge il valore e aggiorna base_speed
     }
  
	 if (slow_down_active) {
			slow_down_active = 0;
      // Torna alla velocità base data dal potenziometro
        update_speed_adc(); 
    }
	// -------------------------------
	// Gestione BUTTON_1
	// -------------------------------
	int curr_k1=(p2>>11)&0x1;
	if(last_k1==1&& curr_k1==0){
			if(game_state==GAME_OVER){
				reset_game();
			}else if(game_state==PLAYING){ 
					game_state=PAUSED;
					GUI_Text(130,150, (uint8_t*)"GAME PAUSED", Red, White);
					GUI_Text(130,170, (uint8_t*)"PRESS KEY1", Red, White);
					disable_timer(0);
				}
			else if(game_state==PAUSED){
					request_rectangle=1;
					game_state=PLAYING;
					enable_timer(0);
			}
		}
		last_k1=curr_k1;
		
	// -------------------------------
	// Gestione BUTTON_2
	// -------------------------------
	
	if(game_state==PLAYING){
		
		int curr_k2=(p2>>12)&0x1;
		if(last_k2==1&& curr_k2==0){
			draw_piece(Black);
			while(!check_collision(current.x,current.y+1,current.rot)){
				current.y++;
			}
			draw_piece(colors[current.type]);
			place_piece();
		}
		last_k2=curr_k2;
		
	// -------------------------------
	// JOYSTICK LEFT
	// -------------------------------
		int curr_left=(p1>>27)&0x1;
		if(last_left==1&&curr_left==0){
			move_piece(-1,0,0);
		}
		last_left=curr_left;	
		
		
	
	// -------------------------------
	// JOYSTICK UP
	// -------------------------------
		int curr_up=(p1>>29)&0x1;
		if(curr_up==0&&last_up==1){
			move_piece(0,0,1);
		}
		last_up=curr_up;
		
	// -------------------------------
	// JOYSTICK RIGHT
	// -------------------------------
		int curr_right=(p1>>28)&0x1;
		if(last_right==1&&curr_right==0){
			move_piece(1,0,0);
		}
		last_right=curr_right;
		// -------------------------------
	// JOYSTICK DOWN
	// -------------------------------
	if (((p1>>26)&0x1)==0){
		if(!soft_drop_active){
			LPC_TIM0->MR0=0x016E3600/2;
			LPC_TIM0->TC=0;
			soft_drop_active=1;	
		}
	}else if(soft_drop_active){
			LPC_TIM0->MR0=0x016E3600;
			LPC_TIM0->TC=0;
			soft_drop_active=0;
		}
	}
	play_music_tick();
	
}
/******************************************************************************
**                            End Of File
******************************************************************************/
