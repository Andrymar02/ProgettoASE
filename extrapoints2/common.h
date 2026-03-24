#ifndef __COMMON_H
#define __COMMON_H

/*
	Questo file contiene tutte le dichiarazioni comuni ai diversi
	file. Le variabili sono successivamente dichiarate dentro sample.c
*/
#include "inttypes.h"
#include "LPC17xx.h"
/*SystemFrequency defined in file system_LPC17xx.c initialized during SystemInit()*/
extern uint32_t SystemFrequency;
extern unsigned char led_value;

//IRQ priorities
#define PRIO_0 0U
#define PRIO_1 1U
#define PRIO_2 2U
#define PRIO_3 3U
#define PRIO_4 4U
#define PRIO_5 5U

#define N 6

#define RIT_PERIOD_MS 50U
// Button and Joystick deboucing time
#define SHORT_PRESS_MS 300U
#define LONG_PRESS_MS 1000U

typedef enum {
	STATE_IDLE,
	STATE_RESET
} state_t;

extern volatile state_t state;

// Get Current Ticks
uint32_t Sys_GetTick(void);

/* LCD color */
#define Black          0x0000
#define Blue           0x001F
#define Orange         0xFD20
#define Red            0xF800
#define Magenta        0xF81F
#define Green          0x07E0
#define Cyan           0x7FFF
#define Yellow         0xFFE0

#define GRID_ROWS 20
#define GRID_COLS 10
#define BLOCK_SIZE 11
#define X_OFF 10
#define Y_OFF 10

/* ===================== AUDIO DEFINES ===================== */
// Frequenze note (Hz)
#define NOTE_B3  247
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_PAUSE 0

// ID Speciali per i Powerup nella matrice field
#define POWERUP_HALF_CLEAR_ID 10
#define POWERUP_SLOW_DOWN_ID  11

// Colori Powerup
#define COLOR_HALF_CLEAR      Grey
#define COLOR_SLOW_DOWN       Black

#define THEME_LENGTH (sizeof(tetris_theme)/sizeof(Note_t))

typedef struct{ 
	int x, y, type, rot;
} Tetromino;

// Struttura Nota
typedef struct {
    uint16_t freq;
    uint16_t duration; // in unità di 50ms (tick del RIT)
} Note_t;


typedef enum{
	PAUSED, PLAYING, GAME_OVER
} State;


extern uint16_t field[GRID_ROWS][GRID_COLS];
extern Tetromino current;
extern State game_state;
extern int score, h_score, lines_count;
extern const uint16_t colors[7];
extern const uint8_t tetromino_shape [7][4][4][4];

// Variabile esterna definita in IRQ_adc.c
extern unsigned short AD_current; 

int check_collision(int nx, int ny, int nr);
void spawn_piece(void);
void place_piece(void);
void clear_lines(void);
void move_piece(int dx, int dy, int dr);
void draw_piece(uint16_t color);
void draw_board(void);
void reset_game(void);
void update_ui(void);
void my_itoa(int n, char*s, int digits);

// Extrapoint 2 Specifiche
extern void update_fall_timer(void);
extern void apply_soft_drop(void);
extern void remove_soft_drop(void);
extern void apply_slow_down(void);
extern void update_speed_adc(void);
extern void spawn_random_powerup(void);
extern void activate_malus(void);
extern void powerup_clear_half(void);
extern void play_sound(int freq, int duration_ms);

/******************************************************************************
**                            End Of File
******************************************************************************/

#endif // __COMMON_H
