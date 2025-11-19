#ifndef SNAKE_H
#define SNAKE_H


#include "global_macros.h"
#include <stdbool.h>


/* Constants and macros */
#define LEVEL_VANILLA   0
#define LEVEL_FAST      1
#define LEVEL_WALLS     2
#define SNAKE_LEFT      -1
#define SNAKE_RIGHT     +1
#define SNAKE_UP        -1
#define SNAKE_DOWN      +1
#define NONE            0
#define NUM_ROWS        20
#define NUM_COLS        20
#define SCORE_ROW       NUM_ROWS+2
#define END_MSG_ROW     SCORE_ROW+2
#define QUIT_MSG_ROW    END_MSG_ROW+2
#define MAX_SNAKE_LEN   350
#define NUM_WALLS       10
#define INIT_NUM_APPLES 40
#define MIN_NUM_APPLES  15
#define FIRST_PLACEMENT true
#define NOT_FIRST_PLACEMENT false
#define PAUSE           0.13    /* Pause for normal game (seconds) */
#define PAUSE_FASTER    0.09    /* Shorter pause for level 1 (seconds) */

#define SNAKE_HEAD_FRONT_COLOR  100
#define SNAKE_HEAD_BACK_COLOR   101
#define SNAKE_FRONT_COLOR       102
#define SNAKE_BACK_COLOR        103
#define APPLE_FRONT_COLOR       104
#define APPLE_BACK_COLOR        105
#define WALL_FRONT_COLOR        106
#define WALL_BACK_COLOR         107
#define BORDER_FRONT_COLOR      108
#define BORDER_BACK_COLOR       109

#define SNAKE_HEAD_COL_PAIR     150
#define SNAKE_COL_PAIR          151
#define APPLE_COL_PAIR          152
#define WALL_COL_PAIR           153
#define BORDER_COL_PAIR         154

#define SNAKE_HEAD_CHAR         '@'
#define SNAKE_BODY_CHAR         '~'
#define APPLE_CHAR              'o'
#define WALL_CHAR               '#'
#define BOARD_HORIZONTAL_CHAR   '-'
#define BOARD_VERTICAL_CHAR     '|'


/* Useful data structures */
typedef struct {
    int x,y;
} BodyPart;

typedef struct {
    int length;
    int vx,vy;
    BodyPart* body;
} Snake;

typedef struct {
    int x,y;
    bool eaten;
} Apple;

typedef struct {
    int x,y;
} Wall;


/* Function headers */
void defineSnakeColPairs();
int chooseLevel();
Snake initSnake();
Wall* initWalls(int level, Snake snake);
void placeNthApple(Apple* apples, int n, Snake snake, Wall* walls, bool firstPlacement);
Apple* initApples(Snake snake, Wall* walls);
void moveSnake(Snake* snake);
void checkApplesEaten(Apple* apples, Snake* snake);
bool checkGameover(Snake* snake, Wall* walls);
void refillApples(Apple* apples, Snake snake, Wall* walls);
void renderSnakeGame(Snake snake, Apple* apples, Wall* walls, bool areColorsAvail);
void printCommands();
bool processSnakeInput(Snake* snake);
void playSnake(bool areColorsAvail);


#endif
