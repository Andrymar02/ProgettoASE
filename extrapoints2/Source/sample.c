/****************************************Copyright (c)****************************************************
**                                      
**                                 http://www.powermcu.com
**
**--------------File Info---------------------------------------------------------------------------------
** File name:               main.c
** Descriptions:            The GLCD application function
**
**--------------------------------------------------------------------------------------------------------
** Created by:              AVRman
** Created date:            2010-11-7
** Version:                 v1.0
** Descriptions:            The original version
**
**--------------------------------------------------------------------------------------------------------
** Modified by:             Paolo Bernardi
** Modified date:           03/01/2020
** Version:                 v2.0
** Descriptions:            basic program for LCD and Touch Panel teaching
**
*********************************************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "LPC17xx.h"
#include "GLCD/GLCD.h" 
#include "TouchPanel/TouchPanel.h"
#include "timer/timer.h"
#include "../common.h"

#ifdef SIMULATOR
extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif



const uint8_t tetromino_shape[7][4][4][4]={
	{	//I-shape
		{{1,1,1,1}, {0,0,0,0}, {0,0,0,0}, {0,0,0,0}},  // 0 rotation
	  {{0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0}},  // 90 rotation
	  {{0,0,0,0}, {1,1,1,1}, {0,0,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,1,0,0}}}, // 270 rotation
	{ //T-shape
		{{1,1,1,0}, {0,1,0,0}, {0,0,0,0}, {0,0,0,0}},  // 0 rotation
	  {{0,0,1,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}},  // 90 rotation
	  {{0,0,0,0}, {0,1,0,0}, {1,1,1,0}, {0,0,0,0}},  // 180 rotation
	  {{1,0,0,0}, {1,1,0,0}, {1,0,0,0}, {0,0,0,0}}}, // 270 rotation
	{//O-shape
		{{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 0 rotation
	  {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 90 rotation
	  {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,1,1,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}}}, // 270 rotation
	{//J-shape
		{{0,1,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,0,0}},  // 0 rotation
	  {{1,0,0,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 90 rotation
	  {{0,1,1,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,0,0,0}, {1,1,1,0}, {0,0,1,0}, {0,0,0,0}}}, // 270 rotation
	{//L-shape
		{{0,1,0,0}, {0,1,0,0}, {0,1,1,0}, {0,0,0,0}},  // 0 rotation
	  {{0,0,0,0}, {1,1,1,0}, {1,0,0,0}, {0,0,0,0}},  // 90 rotation
	  {{1,1,0,0}, {0,1,0,0}, {0,1,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,0,1,0}, {1,1,1,0}, {0,0,0,0}, {0,0,0,0}}}, // 270 rotation
	{//Z-shape
		{{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 0 rotation
	  {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}},  // 90 rotation
	  {{1,1,0,0}, {0,1,1,0}, {0,0,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,0,1,0}, {0,1,1,0}, {0,1,0,0}, {0,0,0,0}}}, // 270 rotation
	{//S-shape
		{{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},  // 0 rotation
	  {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}},  // 90 rotation
	  {{0,1,1,0}, {1,1,0,0}, {0,0,0,0}, {0,0,0,0}},  // 180 rotation
	  {{0,1,0,0}, {0,1,1,0}, {0,0,1,0}, {0,0,0,0}}}, // 270 rotation
};

const uint16_t colors[7]={Cyan, Magenta, Yellow, Blue,Orange , Red, Green};
uint16_t field[GRID_ROWS][GRID_COLS]={0};
Tetromino current;
State game_state=PAUSED;
int score=0, h_score=0, lines_count=0;
volatile int request_full_draw=0;
volatile int request_init_ui=0;
volatile int place_request=0;
volatile int request_rectangle=0;


/* ===================== EXTRAPOINT 2 VARS ===================== */
// ms_ticks deve essere incrementato nel RIT o nel SysTick Handler
volatile uint32_t ms_ticks = 0; 

float base_speed = 1.0f;    // Velocità target dal potenziometro
float current_speed = 1.0f; // Velocità effettiva di gioco

volatile int soft_drop_req = 0;
volatile int soft_drop_active = 0;
volatile int update_timer_req = 0;

volatile int slow_down_active = 0;
volatile uint32_t slow_down_end_ms = 0;

// Variabili globali gestione Audio
volatile int current_note_index = 0;
volatile int note_ticks_remaining = 0;
volatile int is_sound_effect_playing = 0; // Priorità SFX su musica

// Contatori per gestire la frequenza di spawn eventi
int total_lines_for_events = 0;
int last_powerup_threshold = 0;
int last_malus_threshold = 0;

// Melodia Tetris (Korobeiniki)
Note_t tetris_theme[] = {
    // Parte A
    {NOTE_E5, 4}, {NOTE_B4, 2}, {NOTE_C5, 2}, {NOTE_D5, 4},
    {NOTE_C5, 2}, {NOTE_B4, 2}, {NOTE_A4, 4},
    {NOTE_A4, 2}, {NOTE_C5, 2}, {NOTE_E5, 4},
    {NOTE_D5, 2}, {NOTE_C5, 2}, {NOTE_B4, 6},

    {NOTE_C5, 2}, {NOTE_D5, 4}, {NOTE_E5, 4},
    {NOTE_C5, 4}, {NOTE_A4, 4}, {NOTE_A4, 6},

    {NOTE_PAUSE, 2},

    // Parte B 
    {NOTE_D5, 4}, {NOTE_F4, 2}, {NOTE_A4, 4},
    {NOTE_G4, 2}, {NOTE_F4, 2}, {NOTE_E5, 6},
    {NOTE_C5, 2}, {NOTE_E5, 4},
    {NOTE_D5, 2}, {NOTE_C5, 2}, {NOTE_B4, 4},

    {NOTE_B4, 2}, {NOTE_C5, 2}, {NOTE_D5, 4},
    {NOTE_E5, 4}, {NOTE_C5, 4}, {NOTE_A4, 4},
    {NOTE_A4, 6}
};




int main(void)
{
  SystemInit();  												/* System Initialization (i.e., PLL)  */
  LCD_Initialization();
	LCD_Clear(Black);
	
	joystick_init();
	LPC_PINCON->PINSEL4 &=~((3<<22)|(3<<24));
	LPC_GPIO2->FIODIR &=~((1<<11)|(1<<12));
	ADC_init(); // Inizializzazione ADC per il potenziometro
	  // --- SETUP AUDIO (DAC P0.26) ---
    // P0.26 come funzione 2 (AOUT) o GPIO. 
    // Per il metodo IRQ_Timer1 descritto sopra, il pin deve essere DAC.
   LPC_PINCON->PINSEL1 |= (2 << 20);
	//timer 0: tempo di caduta -1s, 25 MHz
	
	init_timer(0, 0x017D7840);
	init_timer(1, 0xFFFFFFFF);
	init_timer(2,0);
	init_RIT(0x004C4B40);
	
	enable_RIT();
	h_score=0;
	reset_game();
	
	NVIC_SetPriority(RIT_IRQn, 0);      
	NVIC_SetPriority(TIMER0_IRQn, 1);   
	
	NVIC_EnableIRQ(TIMER0_IRQn);
	NVIC_EnableIRQ(RIT_IRQn);
	enable_timer(1);
	
	
  while (1)	{
		
		if (request_init_ui) {
        LCD_Clear(Black);
        LCD_FillRectangle(X_OFF-1, Y_OFF-1, GRID_COLS*BLOCK_SIZE+2, GRID_ROWS*BLOCK_SIZE+2, White);
        GUI_Text(130,40, (uint8_t*)"SCORE:", White, Black);
        GUI_Text(130,60, (uint8_t*)"HIGH:", White, Black);
        GUI_Text(130,80, (uint8_t*)"LINES:", White, Black);
				draw_board();
        update_ui();
        request_init_ui = 0;
    }
		if (request_full_draw) {
            draw_board();
            update_ui();
            request_full_draw = 0;
     }
		
		if(place_request){
			clear_lines();
			spawn_piece();
			place_request=0;
		}
		
		if(request_rectangle){
			LCD_FillRectangle(130,150,130,45,Black);
			request_rectangle=0;
		}
		__ASM("wfi");
  }
}

void draw_piece(uint16_t color){
	int r,c;
	for(r=0; r<4; r++)
		for(c=0; c<4; c++)
			if(tetromino_shape[current.type][current.rot][r][c])
				LCD_FillRectangle(X_OFF+(current.x+c)*BLOCK_SIZE, Y_OFF+(current.y+r)*BLOCK_SIZE, BLOCK_SIZE-1, BLOCK_SIZE-1, color);
}

void place_piece(){
	int r,c;
	for(r=0; r<4; r++){
		for(c=0; c<4; c++){
			if(tetromino_shape[current.type][current.rot][r][c]){
				int ty=current.y+r, tx=current.x+c;
				if(ty >= 0 && ty < GRID_ROWS && tx >= 0 && tx < GRID_COLS){
					field[ty][tx] = colors[current.type];
				}
			}
		}
	}
	score+=10;
	place_request=1;
}

int check_collision(int nx, int ny, int nr){
	int r,c;
	for( r=0; r<4; r++)
		for( c=0; c<4; c++)
			if(tetromino_shape[current.type][nr][r][c]){
				int tx=nx+c, ty=ny+r;
				if(tx<0||tx>=GRID_COLS||ty>=GRID_ROWS) return 1;
				if(ty>=0 && field[ty][tx]!=0) return 1;
			}
	return 0;
}			

void move_piece(int dx, int dy, int dr){
	int next_root=(current.rot+dr)%4;
	if(!check_collision(current.x+dx, current.y+dy, next_root)){
		draw_piece(Black);
		current.x+=dx; current.y+=dy; current.rot=next_root;
		draw_piece(colors[current.type]);
	}
	else if (dy>0) place_piece();
}

void spawn_piece(){
	current.type= LPC_TIM1->TC%7;
	current.rot=0;
	current.x=3; current.y =0;
	if(check_collision(current.x, current.y, current.rot)){
		game_state=GAME_OVER;
		int r,c;
		for( r=0; r<4; r++){
			for( c=0; c<4; c++){
				if(tetromino_shape[current.type][current.rot][r][c]){
					int tx=current.x+c, ty=current.y+r;
					if(tx>=0 && ty>=0 && tx<GRID_COLS && ty<GRID_ROWS){
						field[ty][tx]=colors[current.type];
					}
				}
			}
		}
		draw_board();
		if(score>h_score) h_score=score;
		disable_timer(0);
		GUI_Text(130,150, (uint8_t*)"GAME OVER!", Red, White);
		GUI_Text(130,170, (uint8_t*)"PRESS KEY1", Red, White);
	}
	else draw_piece(colors[current.type]);
}

void draw_board(){
	int r,c;
	for(r=0; r<GRID_ROWS; r++)
		for(c=0; c<GRID_COLS; c++)
	LCD_FillRectangle(X_OFF+c*BLOCK_SIZE, Y_OFF+r*BLOCK_SIZE, BLOCK_SIZE-1, BLOCK_SIZE-1, field[r][c]? field[r][c]: Black); 
}

void my_itoa(int n, char* s, int digits){
	int i;
	for(i=digits-1; i>=0; i--){
		s[i]=(n%10) + '0';
		n=n/10;
	}
	s[digits]='\0';
}

void update_ui(){
	char b[10];
	my_itoa(score,b,5); GUI_Text(180,40, (uint8_t*)b, White, Black);
	my_itoa(h_score,b,5); GUI_Text(180,60, (uint8_t*)b, White, Black);
	my_itoa(lines_count,b,5); GUI_Text(180,80, (uint8_t*)b, White, Black);
}

void reset_game(){
	int r,c;
	for(r=0; r<GRID_ROWS; r++){
		for(c=0; c<GRID_COLS; c++){
				field[r][c]=0;
		}
	}
	score=0; lines_count=0; 
	game_state=PAUSED;
	place_request=0;
	request_init_ui=1;
	request_full_draw=1;
	LPC_TIM0->TC=0;
	disable_timer(0);
}


void update_fall_timer(void) {
    // Clock Timer = 25MHz. Formula: (1 / speed) * 25M
	
    if (current_speed < 0.5f) current_speed = 0.5f; // Limite minimo sicurezza
    
    uint32_t match_value = (uint32_t)((1.0f / current_speed) * 25000000);
    LPC_TIM0->MR0 = match_value;
    
    LPC_TIM0->TCR = 2; // Reset: ferma e azzera il contatore TC
    LPC_TIM0->TCR = 1; // Enable: riavvia il timer da 0
}

void update_speed_adc(void) {
    if (slow_down_active) 
			return; // Il powerup ha priorità sul potenziometro

    // AD_current (da IRQ_adc.c) range 0 - 4095
    // Map to 1.0 - 5.0 squares/sec
    float pot_speed = 1.0f + ((float)AD_current / 4095.0f) * 4.0f;
    
    // Applica solo se c'è variazione significativa (isteresi minima)
    if (pot_speed < base_speed - 0.1f || pot_speed > base_speed + 0.1f) {
        base_speed = pot_speed;
        
        if (!soft_drop_active) {
            current_speed = base_speed;
            update_fall_timer();
        } else {
            // Se soft drop è attivo, ricalcolalo sulla nuova base
            apply_soft_drop();
        }
    }
}

void apply_soft_drop(void) {
    // Spec: holding joystick down doubles the current falling speed
    current_speed = base_speed * 2.0f;
    update_fall_timer();
}

void remove_soft_drop(void) {
    soft_drop_active = 0;
    // Se il powerup slow è attivo, torna a 1.0, altrimenti al potenziometro
    if (slow_down_active) current_speed = 1.0f;
    else update_speed_adc(); // Rilegge e imposta
    
    update_fall_timer();
}

void apply_slow_down(void) {
    // Spec: slows down to 1 square/second for 15 seconds
    current_speed = 1.0f;
    slow_down_active = 1;
    slow_down_end_ms = ms_ticks + 15000;
    update_fall_timer();
}


void powerup_clear_half(void) {
    int r, c;

    // Conta righe NON vuote
    int occupied_rows = 0;
    for (r = 0; r < GRID_ROWS; r++) {
        for (c = 0; c < GRID_COLS; c++) {
            if (field[r][c] != 0) {
                occupied_rows++;
                break;
            }
        }
    }

    if (occupied_rows == 0) return; // nulla da fare

    int lines_to_clear = occupied_rows / 2;
    if (lines_to_clear == 0) return;

    // Punteggio (gruppi di 4)
    int groups = lines_to_clear / 4;
    int remainder = lines_to_clear % 4;
    score += (groups * 600) + (remainder * 100);

    // Shift verso il basso
    for (r = GRID_ROWS - 1; r >= lines_to_clear; r--) {
        for (c = 0; c < GRID_COLS; c++) {
            field[r][c] = field[r - lines_to_clear][c];
        }
    }

    // Pulisci parte alta
    for (r = 0; r < lines_to_clear; r++) {
        for (c = 0; c < GRID_COLS; c++) {
            field[r][c] = 0;
        }
    }

    request_full_draw=1;
}

void activate_malus(void) {
    int r, c;
    
    // 1. Check Game Over in cima
    for (c = 0; c < GRID_COLS; c++) {
        if (field[0][c] != 0) {
            reset_game();
            return;
        }
    }
    
    // 2. Shift UP di 1
    for (r = 0; r < GRID_ROWS - 1; r++) {
        for (c = 0; c < GRID_COLS; c++) {
            field[r][c] = field[r+1][c];
        }
    }
    
    // 3. Crea riga malus in basso (7 blocchi casuali)
    // Pulisci riga
    for (c = 0; c < GRID_COLS; c++) field[GRID_ROWS-1][c] = 0;
    
    int placed = 0;
    while (placed < 7) {
        c = rand() % GRID_COLS;
        if (field[GRID_ROWS-1][c] == 0) {
            field[GRID_ROWS-1][c] = (rand() % 7) + 1; // Colore casuale
            placed++;
        }
    }
    request_full_draw=1;
}

/* Funzione per suonare una nota singola */
void play_sound(int freq, int duration_ms) {
    if (freq == 0) {
        LPC_TIM2->TCR = 0; // Disable
        LPC_DAC->DACR = 0;
        return;
    }

    // --- AGGIUNTA FONDAMENTALE ---
    // Avvisiamo il sistema che sta partendo un effetto sonoro
    is_sound_effect_playing = 1; 
    // Calcoliamo quanti tick del RIT (da 50ms) deve durare l'effetto
    // Esempio: 200ms / 50 = 4 ticks. Minimo 1 tick.
    note_ticks_remaining = duration_ms / 50;
    if (note_ticks_remaining == 0) note_ticks_remaining = 1;
    // -----------------------------

    LPC_TIM2->MR0 = 25000000 / (2 * freq);
    LPC_TIM2->MCR = 3; // Assicurati che Interrupt e Reset su MR0 siano attivi
    LPC_TIM2->TC  = 0;
    LPC_TIM2->TCR = 1; // Enable
}

/* Funzione chiamata dal RIT per gestire la musica di sottofondo */
void play_music_tick(void) {
    // 1. Gestione Priorità Effetti Sonori
    if (is_sound_effect_playing) {
        if (note_ticks_remaining > 0) {
            note_ticks_remaining--;
        } else {
            is_sound_effect_playing = 0; // Effetto finito
            // Forziamo il cambio nota immediato per riprendere la musica
            // Ma dobbiamo ricaricare il Timer con i parametri della musica corrente
            // O semplicemente lasciare che il blocco sotto esegua il setup della nota
            note_ticks_remaining = 0; 
        }
        return; //Se suona l'effetto, non fare altro in questo tick
    }

    // 2. Gestione Musica di Sottofondo
    if (game_state == PLAYING) {
        if (note_ticks_remaining > 0) {
            note_ticks_remaining--;
        } else {
            Note_t next = tetris_theme[current_note_index];

            if (next.freq != NOTE_PAUSE) {
                // Imposta Timer 2 per la nota musicale
                uint32_t match = (25000000 / next.freq) / 2;
                LPC_TIM2->TCR = 0; // Disable
                LPC_TIM2->MR0 = match;
                LPC_TIM2->MCR = 3; // Interrupt + Reset on Match
                LPC_TIM2->TC = 0;
                LPC_TIM2->TCR = 1; // Enable
            } else {
                LPC_TIM2->TCR = 0; // Disable (Silenzio)
                LPC_DAC->DACR = 0; // Azzera DAC per evitare ronzii DC
            }

            // Imposta durata nota
            note_ticks_remaining = next.duration;

            // Avanza indice (loop)
            current_note_index++;
            if (current_note_index >= THEME_LENGTH) {
                current_note_index = 0;
            }
        }
    } else {
        // Se in PAUSA o GAME OVER, muto
        LPC_TIM2->TCR = 0;
        LPC_DAC->DACR = 0;
    }
}

void spawn_powerup(void) {
    int r, c;
    int attempts = 0;
    
    // Tenta di trovare un blocco valido da trasformare (max 50 tentativi per non bloccare)
    while(attempts < 50) {
        r = (LPC_TIM1->TC) % GRID_ROWS;
        c = (LPC_TIM1->TC) % GRID_COLS;
        
        // Deve essere un blocco occupato (!= 0) e non già un powerup
        if (field[r][c] != 0 && field[r][c] != COLOR_HALF_CLEAR && field[r][c] != COLOR_SLOW_DOWN) {
            // Sceglie a caso tra i due tipi di powerup
            if ((LPC_TIM1->TC) % 2 == 0) {
                field[r][c] = COLOR_HALF_CLEAR;
            } else {
                field[r][c] = COLOR_SLOW_DOWN;
            }
            request_full_draw = 1; 
            return;
        }
        attempts++;
    }
}

/* ================= FUNZIONE MODIFICATA: CLEAR LINES ================= */

void clear_lines(void) {
    int r, c, tr, tc;
    int lines_cleared_this_step = 0;
    int previous_total_lines = lines_count; // Salva il conteggio prima dell'aggiornamento

    for (r = 0; r < GRID_ROWS; r++) {
        int full = 1;
        int powerup_found = 0; // 0: None, 1: Half Clear, 2: Slow Down

        // Controlla se la riga è piena e se contiene powerup
        for (c = 0; c < GRID_COLS; c++) {
            if (field[r][c] == 0) {
                full = 0;
                break;
            }
            if (field[r][c] == COLOR_HALF_CLEAR) powerup_found = 1;
            if (field[r][c] == COLOR_SLOW_DOWN)  powerup_found = 2;
        }

        if (full) {
            // --- GESTIONE ATTIVAZIONE POWERUP ---
            if (powerup_found == 1) {
                powerup_clear_half(); // Attiva Clear Half
                play_sound(1500, 200); // Suono feedback opzionale
            } 
            else if (powerup_found == 2) {
                apply_slow_down();    // Attiva Slow Down
                play_sound(1000, 200); // Suono feedback opzionale
            }

            // --- PULIZIA RIGA STANDARD ---
            // Eseguiamo lo shift solo se non è stato attivato il "Clear Half" 
         // Shift delle righe superiori verso il basso
            for (tr = r; tr > 0; tr--) {
                for (tc = 0; tc < GRID_COLS; tc++) {
                    field[tr][tc] = field[tr - 1][tc];
                }
            }
            // Pulisci la prima riga in alto
            for (tc = 0; tc < GRID_COLS; tc++) {
                field[0][tc] = 0;
            }
            
            lines_cleared_this_step++;
        }
    }

    // 2. Aggiornamento Punteggio e Linee
    if (lines_cleared_this_step > 0) {
        if (lines_cleared_this_step == 4) score += 600; 
        else score += (100 * lines_cleared_this_step);
        
        lines_count += lines_cleared_this_step;
        
        // Suono "Line Clear"
        play_sound(600 + (lines_cleared_this_step * 100), 100);
        
        request_full_draw = 1;
    }

    // 3. --- GESTIONE SPAWN POWERUP  ---
    // Ogni 5 linee totali (usa divisione intera per vedere se è scattato il multiplo)
    if ((lines_count / 5) > (previous_total_lines / 5)) {
        spawn_powerup();
    }

    // 4. --- GESTIONE RANDOM MALUS  ---
    // Ogni 10 linee totali
    if ((lines_count / 10) > (previous_total_lines / 10)) {
        activate_malus();
    }
}
/*********************************************************************************************************
      END FILE
*********************************************************************************************************/
