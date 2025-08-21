#include <iostream>
#include <iomanip>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <signal.h>
#include <string.h>
#include <chrono>

#include "main.h"


//globals
std::chrono::steady_clock::time_point begin;

typedef struct 
{
    int key = 0;
    int pos_x = 0;
    int pos_y = 0; 
    int gems_collected = 0;
    int dead = 0;
    int won = 0;
    int level = 1;
    char old_screen[MAX_Y][MAX_X] = {};
    char screen[MAX_Y][MAX_X] = {};
} GameState;

static struct termios old_termios, new_termios;

//methods
void reset_terminal()
{
    printf(RESET_COLOR);
    printf(SHOW_CURSOR);
    printf("\e[%d;%dH\n", MAX_Y + 3, MAX_X);
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSANOW, &old_termios);
}

void configure_terminal()
{
    tcgetattr(STDIN_FILENO, &old_termios);
    new_termios = old_termios; //save it for reset

    new_termios.c_lflag &= ~(ICANON | ECHO); //disable echo + non-canonical
    new_termios.c_cc[VMIN] = 0;
    new_termios.c_cc[VTIME] = 0;

    tcsetattr(STDIN_FILENO, TCSANOW, &new_termios);
    printf(HIDE_CURSOR);
    atexit(reset_terminal);

}

static int exit_loop;

void signal_handler(int signum)
{
    exit_loop = 1;
}

int read_key(char* buf, int k)
{
    if (buf[k] == '\033' && buf[k + 1] == '[')
    {    
        switch (buf[k + 2])
        {
            case 'A': return 1; // CIMA
            case 'B': return 2; // BAIXO
            case 'C': return 3; // DIREITA
            case 'D': return 4; // ESQUERDA
        }
    }
    return 0;
}

void read_input(GameState* state)
{
    char buf[4096]; // buffer máximo de input ~4kb
    int n = read(STDIN_FILENO, buf, sizeof(buf));
    int final_key = 0;
    for (int k = 0; k <= n - 3; k += 3)
    {   
        int key = read_key(buf, k);
        if (key == 0) continue;
        final_key = key;
    }
    state->key = final_key;
}

void handle_player(GameState* state)
{
    switch (state->key)
    {
        case 1:
            switch (state->screen[state->pos_y - 1][state->pos_x])
            {
                case asset_gem:
                    state->gems_collected++;
                case asset_empty:
                case asset_earth:
                    state->screen[state->pos_y][state->pos_x] = asset_empty;
                    state->screen[state->pos_y - 1][state->pos_x] = asset_player;
                    --state->pos_y;
                    break;
                case asset_exit:
                    state->level > 5 ? state->won = 1 : state->level++;
                    break; 
                case asset_rock_falling:
                case asset_gem_falling:
                    state->dead = 1;
                    break;
                default:
                    break;
            }
            break;
        case 2:
            switch (state->screen[state->pos_y + 1][state->pos_x])
            {
                case asset_gem:
                    state->gems_collected++;
                case asset_empty:
                case asset_earth:
                    state->screen[state->pos_y][state->pos_x] = asset_empty;
                    state->screen[state->pos_y + 1][state->pos_x] = asset_player;
                    ++state->pos_y;
                    break;
                case asset_exit:
                    state->level > 5 ? state->won = 1 : state->level++;
                    break;
                default:
                    break;
            }
            break;
        case 3:
            switch (state->screen[state->pos_y][state->pos_x + 1])
            {
                case asset_gem:
                    state->gems_collected++;
                case asset_empty:
                case asset_earth:
                    state->screen[state->pos_y][state->pos_x] = asset_empty;
                    state->screen[state->pos_y][state->pos_x + 1] = asset_player;
                    ++state->pos_x;
                    break;
                case asset_exit:
                    state->level > 5 ? state->won = 1 : state->level++;
                    break;
                case asset_rock:
                    if (state->screen[state->pos_y][state->pos_x + 2] == asset_empty)
                    {
                        state->screen[state->pos_y][state->pos_x + 2] = asset_rock;
                        state->screen[state->pos_y][state->pos_x] = asset_empty;
                        state->screen[state->pos_y][state->pos_x + 1] = asset_player;
                        ++state->pos_x; 
                    }
                    break;
                default:
                    break;
            }
            break;
        case 4:
            switch (state->screen[state->pos_y][state->pos_x - 1])
            {
                case asset_gem:
                    state->gems_collected++;
                case asset_empty:
                case asset_earth:
                    state->screen[state->pos_y][state->pos_x] = asset_empty;
                    state->screen[state->pos_y][state->pos_x - 1] = asset_player;
                    --state->pos_x;
                    break;
                case asset_exit:
                    state->level > 5 ? state->won = 1 : state->level++; 
                    break;
                case asset_rock:
                    if (state->screen[state->pos_y][state->pos_x - 2] == asset_empty)
                    {
                        state->screen[state->pos_y][state->pos_x - 2] = asset_rock;
                        state->screen[state->pos_y][state->pos_x] = asset_empty;
                        state->screen[state->pos_y][state->pos_x - 1] = asset_player;
                        --state->pos_x; 
                    }
                    break;
                default:
                    break;
            }
            break;
    }
}

void handle_falling_rocks_gems(GameState* state, int x, int y)
{
    int gem = state->screen[y][x] == asset_gem_falling; // IS GEM? then save on a variable
    //check below
    if (state->screen[y + 1][x] == asset_empty)
    {
        state->screen[y][x] = asset_empty;
        if (gem)
        {
            state->screen[y + 1][x] = asset_gem_falling;
        }
        else
        {
            state->screen[y + 1][x] = asset_rock_falling;
        }
        return;
    }
    if (state->screen[y + 1][x] == asset_rock || state->screen[y + 1][x] == asset_gem)
    {
        //check left
        if (state->screen[y][x - 1] == asset_empty && state->screen[y + 1][x -1] == asset_empty )
        {
            state->screen[y][x] = asset_empty;
            if (gem)
            {
                state->screen[y][x - 1] = asset_gem_falling;
            }
            else
            {
                state->screen[y][x - 1] = asset_rock_falling;
            }
            return;
        }
        //check right
        if (state->screen[y][x + 1] == asset_empty && state->screen[y + 1][x + 1] == asset_empty )
        {
            state->screen[y][x] = asset_empty;
            if (gem)
            {
                state->screen[y][x + 1] = asset_gem_falling;
            }
            else
            {
                state->screen[y][x + 1] = asset_rock_falling;
            }
            return;
        }
    }
    if (state->screen[y + 1][x] == asset_rock_falling || state->screen[y + 1][x] == asset_gem_falling) return;
    if (state->screen[y + 1][x] == asset_player)
    {
        state->dead = 1;
    }
    if (gem) 
    {
        state->screen[y][x] = asset_gem;
    }
    else
    {
        state->screen[y][x] = asset_rock;
    }
}

void handle_rocks_gems(GameState* state, int x, int y)
{
    int gem = state->screen[y][x] == asset_gem; // IS GEM? then save on a variable
    if (state->screen[y + 1][x] == asset_empty)
    {
        if (gem)
        {
            state->screen[y][x] = asset_gem_falling;
        }
        else 
        {
            state->screen[y][x] = asset_rock_falling;
        }
        return;
    }
    if (state->screen[y + 1][x] == asset_rock || state->screen[y + 1][x] == asset_gem)
    {
        if (state->screen[y][x - 1] == asset_empty && state->screen[y + 1][x - 1] == asset_empty)
        {
            if (gem) 
            {
                state->screen[y][x] = asset_gem_falling;
            }
            else 
            {
                state->screen[y][x] = asset_rock_falling;
            }
        }
        if (state->screen[y][x + 1] == asset_empty && state->screen[y + 1][x + 1] == asset_empty)
        {
            if (gem) 
            {
                state->screen[y][x] = asset_gem_falling;
            }
            else 
            {
                state->screen[y][x] = asset_rock_falling;
            }
        }
    }
}

void update_all_elements(GameState* state)
{
    for (int j = MAX_Y - 1; j != 0; --j)
    {
        for (int i = MAX_X - 2; i != 0; --i)
        {
            switch (state->screen[j][i])
            {
                case asset_rock:
                case asset_gem:
                    handle_rocks_gems(state, i, j);
                    break;
                case asset_gem_falling:
                case asset_rock_falling:
                    handle_falling_rocks_gems(state, i, j);
                    break;
                default:
                    break;
            }
        }
    }
}

void update(GameState* state)
{
    memcpy(state->screen, state->old_screen, sizeof(state->screen));
    handle_player(state);
    update_all_elements(state);
}

void render(GameState* state)
{
    for (int j = 0; j < MAX_Y; ++j) 
    {
        for (int i = 0; i < MAX_X; ++i)
        {
            if (state->old_screen[j][i] != state->screen[j][i])
            {
                printf("\e[%d;%dH", j + 1, i + 1); 
                printf("%c", state->screen[j][i]);
            }
        }
    }
    fflush(stdout);
}

void find_player_position(GameState* state)
{
    for (int j = 0; j < MAX_Y; ++j)
    {
        for (int i = 0; i < MAX_X; ++i)
        {
            if (state->screen[j][i] == asset_player)
            {
                state->pos_y = j;
                state->pos_x = i;
                return;
            }            
        }
    }
}

void show_controls(GameState* state) //inicializa textos abaixo do mapa
{
    
}

void load_level(GameState* state) 
{
    std::string current_level = "./levels/level_";
    if (state->level > 5) //i bringed up 5 levels, if the level counter is bigger than 5, then you already got to the end screen
    {
        state->won = 1;
        current_level.append("final");
    }
    else 
    {
        current_level.append(std::to_string(state->level));
    }

    FILE *f = fopen(current_level.c_str() , "r");
    if (!f)
    {
        fprintf(stderr, "Failed to open %s", current_level.c_str());
        exit(EXIT_FAILURE);
    }
    if (fread(state->screen, 1, MAX_X * MAX_Y, f) != MAX_X * MAX_Y) //reads as many bytes of the file as our board size, if not equal of size, then error
    {
        fprintf(stderr, "Failed to read %s", current_level.c_str());
        fclose(f);
        exit(EXIT_FAILURE);
    }
    show_controls(state);
    render(state);
    find_player_position(state);
    memcpy(state->old_screen, state->screen, sizeof(state->screen));
    fclose(f);
}

void print_end_message(GameState* state)
{
    printf("\e[%d;%dH", MAX_Y + 2, 1);
    if (state->dead)
    {
        printf("Died, but you've colected %d Gems, that's good, i supose. \n", state->gems_collected);
    }
    else
    {
        printf("You won! And collected %d Gems! \n", state->gems_collected);
    }
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - begin).count();
    int seconds = duration / 1000; //isola os segundos dos milisegundos
    int miliseconds = duration % 1000; // milisegundos apenas
    printf("Time taken by program is : %i.%i seconds", seconds, miliseconds);
}

void game_start()
{
    begin = std::chrono::steady_clock::now();
    configure_terminal();

    signal(SIGINT, signal_handler);

    struct timespec req = {};
    struct timespec rem = {};

    GameState state = 
    {
        .pos_x = 5,
        .pos_y = 5
    };

    printf(CLEAR_SCREEN);
    load_level(&state);

    clock_t start, end;
    int localLevel = state.level;

    while (!exit_loop) 
    {
        start = clock();

        read_input(&state);
        update(&state);
        if (state.dead || state.won) // if endgame
        {
            print_end_message(&state);
            exit(EXIT_SUCCESS);
        }
        else if (localLevel != state.level) 
        {
            localLevel = state.level;
            load_level(&state);
        }
        render(&state);

        memcpy(state.old_screen, state.screen, sizeof(state.screen));

        //controle de frame
        end = clock();
        
        //se o loop demorou mais do que a velocidade configurada, pula o sleep
        double time_taken = ((double)(end - start)) / CLOCKS_PER_SEC;
        if (time_taken > SPEED) continue;

        //sleep que limita a velocidade do loop pra = Velocidade - TempoLevado pelo loop * 1 segundo(em nano segundos), assim todos os loops são consistentes independente da demora
        req.tv_sec = 0;
        req.tv_nsec = (SPEED - time_taken) * 1000000000; // speed * 1 segundo, se a velocidade for 0.1, então 0.1 segundos
        nanosleep(&req, &rem);
    }
    reset_terminal();
}

//### TEST VERSION ###
// int test_player_lives()
// {  
//     GameState state = 
//     {
//         .old_screen = {
//             {'X','X','X','X','\n'},
//             {'X','O','O','X','\n'},
//             {'X','@','.','X','\n'},
//             {'X','X','X','X','\n'}
//         },
//         .key = 3,
//         .pos_x = 1,
//         .pos_y = 2,        
//     };
//     char expected1[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X','o','O','X','\n'},
//         {'X',' ','@','X','\n'},
//         {'X','X','X','X','\n'}
//     };
//     char expected2[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X',' ','O','X','\n'},
//         {'X','o','@','X','\n'},
//         {'X','X','X','X','\n'}
//     };
//     char expected3[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X',' ','O','X','\n'},
//         {'X','O','@','X','\n'},
//         {'X','X','X','X','\n'}
//     };

//     update(&state);
//     int ret = memcmp(state.screen, expected1, sizeof(expected1));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         // memset(state.old_screen, '?', sizeof(state.old_screen));
//         // render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));
//     state.key = 0;

//     update(&state);
//     int ret = memcmp(state.screen, expected2, sizeof(expected2));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         memset(state.old_screen, '?', sizeof(state.old_screen));
//         render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     update(&state);
//     int ret = memcmp(state.screen, expected3, sizeof(expected3));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         memset(state.old_screen, '?', sizeof(state.old_screen));
//         render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     return 0;
// }

// int test_rock_rolls()
// {  
//     GameState state = 
//     {
//         .old_screen = {
//             {'X','X','X','X','\n'},
//             {'X',' ','O','X','\n'},
//             {'X',' ','O','X','\n'},
//             {'X','X','X','X','\n'}
//         },
//         .key = 3,
//         .pos_x = 1,
//         .pos_y = 2,        
//     };
//     char expected1[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X',' ','o','X','\n'},
//         {'X',' ','O','X','\n'},
//         {'X','X','X','X','\n'}
//     };
//     char expected2[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X','o',' ','X','\n'},
//         {'X',' ','O','X','\n'},
//         {'X','X','X','X','\n'}
//     };
//     char expected3[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X',' ',' ','X','\n'},
//         {'X','o','O','X','\n'},
//         {'X','X','X','X','\n'}
//     };
//     char expected3[4][5] = 
//     {
//         {'X','X','X','X','\n'},
//         {'X',' ',' ','X','\n'},
//         {'X','O','O','X','\n'},
//         {'X','X','X','X','\n'}
//     };

//     update(&state);
//     int ret = memcmp(state.screen, expected1, sizeof(expected1));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         // memset(state.old_screen, '?', sizeof(state.old_screen));
//         // render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     update(&state);
//     int ret = memcmp(state.screen, expected2, sizeof(expected2));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         memset(state.old_screen, '?', sizeof(state.old_screen));
//         render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     update(&state);
//     int ret = memcmp(state.screen, expected3, sizeof(expected3));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         memset(state.old_screen, '?', sizeof(state.old_screen));
//         render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     update(&state);
//     int ret = memcmp(state.screen, expected3, sizeof(expected3));
//     if (ret != 0) 
//     {
//         printf(RED "State after update() is not equal to expected1\n");
//         memset(state.old_screen, '?', sizeof(state.old_screen));
//         render(&state);
//         return 1;
//     }
//     memcpy(state.old_screen, state.screen, sizeof(state.screen));

//     return 0;
// }

// void game_start_test()
// {
//     int tests = 0;
//     int evaluation = 0;

//     int ret = test_rock_rolls();
//     if (ret)
// }

//### TEST VERSION ###

void restart_game() 
{
    game_start();
}

int main()
{
    //main
    #ifndef RUN_TESTE
    game_start(); //dessa forma, para poder resetar o game chamando o método caso restart ocorra
    #endif    
    
    //test
    #ifdef RUN_TESTE
    game_start_test();
    #endif

    return 0;
}


