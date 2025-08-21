#ifndef MAIN_H
#define MAIN_H
#endif

// Teste
#ifdef RUN_TESTE
#define MAX_X  5
#define MAX_y  5

#else

#define MAX_X 60
#define MAX_Y 26
#endif

// ANSII macros
#define HIDE_CURSOR         "\e[?25l"   //hide cursor
#define SHOW_CURSOR         "\e[?25h"   //show cursor
#define MV_CURSOR_UPPERLEFT "\e[1;1H"   //moves the cursor to the upper left corner
#define CLEAR_SCREEN        "\e[2J"     //clears the screen
#define RESET_COLOR         "\e[m"      //resets color changes
// Colors
#define RED                 "\e[38;2;250;10;10m"

//  Math macros
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#define MIN(a,b) ((a) < (b) ? (a) : (b))

// Velocidade 
#define SPEED 0.1 // MENOR = MAIS RÁPIDO

// Assets
#define asset_gem           '$'
#define asset_gem_falling   's'
#define asset_rock          'O'
#define asset_rock_falling  'o'
#define asset_earth         '.'
#define asset_player        '@'
#define asset_border        'X'
#define asset_empty         ' '
#define asset_exit          'E'

// Lista de strings a serem adicionadas na parte de baixo do quadro
#define reset_message           '[R] reset level'
#define chose_level_message     '[1-9] chose level'
