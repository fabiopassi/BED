#include <stdlib.h>
#include <time.h>
#include <ncurses.h>
#include "snake.h"


void defineSnakeColPairs(){
    /* Function to define the colors and color pairs used in snake game */

    init_color(SNAKE_HEAD_FRONT_COLOR, 90, 800, 90);
    init_color(SNAKE_HEAD_BACK_COLOR, 70, 700, 70);
    init_color(SNAKE_FRONT_COLOR, 50, 666, 50);
    init_color(SNAKE_BACK_COLOR, 40, 580, 40);
    init_color(APPLE_FRONT_COLOR, 900, 0, 0);
    init_color(APPLE_BACK_COLOR, 700, 0, 0);
    init_color(WALL_FRONT_COLOR, 500, 500, 500);
    init_color(WALL_BACK_COLOR, 400, 400, 400);
    init_color(BORDER_FRONT_COLOR, 800, 800, 800);
    init_color(BORDER_BACK_COLOR, 900, 900, 900);

    init_pair(SNAKE_HEAD_COL_PAIR, SNAKE_HEAD_FRONT_COLOR, SNAKE_HEAD_BACK_COLOR);
    init_pair(SNAKE_COL_PAIR, SNAKE_FRONT_COLOR, SNAKE_BACK_COLOR);
    init_pair(APPLE_COL_PAIR, APPLE_FRONT_COLOR, APPLE_BACK_COLOR);
    init_pair(WALL_COL_PAIR, WALL_FRONT_COLOR, WALL_BACK_COLOR);
    init_pair(BORDER_COL_PAIR, BORDER_FRONT_COLOR, BORDER_BACK_COLOR);

    return;
}



int chooseLevel(){
    /* Function to choose snake level */

    int level = -1;

	mvprintw(0, 0, "Which level do you wanna play? Please, insert a number between 0 and 2");
	mvprintw(1, 0, "%d : Vanilla snake", LEVEL_VANILLA);
	mvprintw(2, 0, "%d : Faster snake", LEVEL_FAST);
	mvprintw(3, 0, "%d : Walls in the map", LEVEL_WALLS);
	mvprintw(4, 0, "Level = ");
    refresh();

    int input = (int) '9';
    for(; input < '0' || input > '2'; input = getch());

    level = input - '0';
    int x, y;
    getyx(stdscr, y, x);
    mvprintw(y, x, "%d", level);
    refresh();
    napms(500);

    return level;
}



Snake initSnake(){
    /* Function to initialize the snake */

    Snake snake;

    snake.body = (BodyPart*) malloc(MAX_SNAKE_LEN * sizeof(BodyPart));
    snake.body[0].y = 1 + rand() % (NUM_ROWS-2);
    snake.body[0].x = 1 + rand() % (NUM_COLS-2);
    snake.length = 1;
    snake.vx = 0;
    snake.vy = 0;

    return snake;
}



Wall* initWalls(int level, Snake snake){
    /* Function to initialize walls (not too close to snake) */

    if (level != LEVEL_WALLS) {
        return NULL;
    }

    Wall* walls = (Wall*) malloc(NUM_WALLS * sizeof(Wall));
    bool overlapX, overlapY;
    bool overlapSnake, overlapPrevWalls;

    for (int i = 0; i < NUM_WALLS; i++) {
        do {
            overlapSnake = false;
            overlapPrevWalls = false;

            walls[i].x = rand()%(NUM_COLS - 2) + 1;
            walls[i].y = rand()%(NUM_ROWS - 2) + 1;

            /* Check overlap with previous walls */
            for (int j = 0; j < i; j++) {
                if (walls[j].x == walls[i].x && walls[j].y == walls[i].y) {
                    overlapPrevWalls = true;
                    break;
                }
            }

            /* Check if new wall is too close to snake */
            overlapX = walls[i].x >= snake.body[0].x -1 && walls[i].x <= snake.body[0].x +1;
            overlapY = walls[i].y >= snake.body[0].y -1 && walls[i].y <= snake.body[0].y +1;
            overlapSnake = overlapX && overlapY;

        } while( overlapSnake || overlapPrevWalls );
    }

    return walls;
}



void placeNthApple(Apple* apples, int n, Snake snake, Wall* walls, bool firstPlacement){
    /* Place the nth apple avoiding overlap with other apples, snake and walls (if existent) */

    bool overlapWalls;
    bool overlapSnake;
    bool overlapPrevApples;

    do {
        overlapWalls = false;
        overlapSnake = false;
        overlapPrevApples = false;

        apples[n].x = 1 + rand() % (NUM_COLS-2);
        apples[n].y = 1 + rand() % (NUM_ROWS-2);

        int maxIdx = firstPlacement ? n : INIT_NUM_APPLES;
    
        for (int j = 0; j < maxIdx; j++) {
            if (apples[j].eaten) {
                continue;
            }
            if (apples[j].x == apples[n].x && apples[j].y == apples[n].y) {
                overlapPrevApples = true;
                break;
            }
        }

        for (int j = 0; j < snake.length; j++) {
            if (snake.body[j].x == apples[n].x && snake.body[j].y == apples[n].y){
                overlapSnake = true;
                break;
            }
        }

        if (!walls) {
            continue;
        }

        for (int j = 0; j < NUM_WALLS; j++) {
            if (walls[j].x == apples[n].x && walls[j].y == apples[n].y) {
                overlapWalls = true;
                break;
            }
        }

    } while(overlapWalls || overlapSnake || overlapPrevApples);

    apples[n].eaten = false;

    return;
}



Apple* initApples(Snake snake, Wall* walls){
    /* Function to initialize apples */

    Apple* apples = (Apple*) malloc(INIT_NUM_APPLES * sizeof(Apple));

    for(int i = 0; i < INIT_NUM_APPLES; i++){
        placeNthApple(apples, i, snake, walls, FIRST_PLACEMENT);
    }

    return apples;
}



void moveSnake(Snake* snake){
    /* Update the snake position */

    for (int i = snake->length-1; i > 0; i--) {
        snake->body[i] = snake->body[i-1];
    }
    snake->body[0].x += snake->vx;
    snake->body[0].y += snake->vy;

    /* Periodic boundary conditions*/
    snake->body[0].x = (snake->body[0].x + NUM_COLS) % NUM_COLS;
    snake->body[0].y = (snake->body[0].y + NUM_ROWS) % NUM_ROWS;

    return;
}



void checkApplesEaten(Apple* apples, Snake* snake){
    /* Check if apple has been eaten and elongate snake */

    for (int i = 0; i < INIT_NUM_APPLES; i++) {

        if ( apples[i].eaten || (apples[i].x != snake->body[0].x) || (apples[i].y != snake->body[0].y) ) {
            continue;
        }
  
        /* Apple has been eaten */
        apples[i].eaten = true;
        printf("\a");
        
        /* Snake gets longer: calculate tail 2D direction, add one part and check for PBC. */
        if (snake->length == 1) {
            snake->body[1].x = snake->body[0].x - snake->vx;
            snake->body[1].y = snake->body[0].y - snake->vx;
        } else {
            int dirX = snake->body[snake->length-1].x - snake->body[snake->length-2].x;
            int dirY = snake->body[snake->length-1].y - snake->body[snake->length-2].y;

            snake->body[snake->length].x = snake->body[snake->length -1].x + dirX;
            snake->body[snake->length].y = snake->body[snake->length -1].y + dirY;

            snake->body[snake->length].x = (snake->body[snake->length].x + NUM_COLS) % NUM_COLS;
            snake->body[snake->length].y = (snake->body[snake->length].y + NUM_ROWS) % NUM_ROWS;
        }

        snake->length++;
        break;

    }

    return;
}



bool checkGameover(Snake* snake, Wall* walls){
    /* Function to check for gameover */

    bool isGameover = false;
    bool crashX, crashY;

    /* Check if snake hits itself */
    for(int i = 1; i < snake->length; i++) {
        crashX = snake->body[0].x == snake->body[i].x;
        crashY = snake->body[0].y == snake->body[i].y;
        if (crashX && crashY) {
            isGameover = true;
            break;
        }
    }

    if (!walls) {
        return isGameover;
    }

    /* Check is snake hits walls */
    for (int i = 0; i < NUM_WALLS; i++) {
        crashX = snake->body[0].x == walls[i].x;
        crashY = snake->body[0].y == walls[i].y;
        if (crashX && crashY) {
            isGameover = true;
            break;
        }
    }

    return isGameover;
}



void refillApples(Apple* apples, Snake snake, Wall* walls){
    /* Function to create new apples when necessary */

    /* Check number of not eaten apples. If greater than minimum apples number, exit */
    int eatableApples = 0;
    for (int i = 0; i < INIT_NUM_APPLES; i++) {
        eatableApples = apples[i].eaten ? eatableApples : eatableApples+1;
    }

    if (eatableApples > MIN_NUM_APPLES) {
        return;
    }

    /* Otherwise, create a new apple in the first available entry in apples array */
    int newAppleIdx;
    for (newAppleIdx = 0; !(apples[newAppleIdx].eaten); newAppleIdx++);
    placeNthApple(apples, newAppleIdx, snake, walls, NOT_FIRST_PLACEMENT);
    apples[newAppleIdx].eaten = false;

    return;
}



void renderSnakeGame(Snake snake, Apple* apples, Wall* walls, bool areColorsAvail){
    /* Function to render the game elements on screen (snake, apples, ...) */

    attron(A_BOLD);

    /* Draw border */
    if (areColorsAvail) { attron(COLOR_PAIR(BORDER_COL_PAIR)); }
    for (int i = 0; i < NUM_COLS; i++) {
        mvaddch(0,          i, BOARD_HORIZONTAL_CHAR);
        mvaddch(NUM_COLS-1, i, BOARD_HORIZONTAL_CHAR);
    }

    for (int i = 1; i < NUM_ROWS-1; i++) {
        mvaddch(i, 0,          BOARD_VERTICAL_CHAR);
        mvaddch(i, NUM_COLS-1, BOARD_VERTICAL_CHAR);
    }
    if (areColorsAvail) { attroff(COLOR_PAIR(BORDER_COL_PAIR)); }

    /* Draw apples */
    if (areColorsAvail) { attron(COLOR_PAIR(APPLE_COL_PAIR)); }
    for (int i = 0; i < INIT_NUM_APPLES; i++){
        if (apples[i].eaten) { 
            continue;
        }
        mvaddch(apples[i].y, apples[i].x, APPLE_CHAR);
    }
    if (areColorsAvail) { attroff(COLOR_PAIR(APPLE_COL_PAIR)); }

    /* Draw snake head */
    if (areColorsAvail) { attron(COLOR_PAIR(SNAKE_HEAD_COL_PAIR)); }
    mvaddch(snake.body[0].y, snake.body[0].x, SNAKE_HEAD_CHAR);
    if (areColorsAvail) { attroff(COLOR_PAIR(SNAKE_HEAD_COL_PAIR)); }

    /* Draw snake body */
    if (areColorsAvail) { attron(COLOR_PAIR(SNAKE_COL_PAIR)); }
    for (int i = 1; i < snake.length; i++){
        mvaddch(snake.body[i].y, snake.body[i].x, SNAKE_BODY_CHAR);
    }
    if (areColorsAvail) { attroff(COLOR_PAIR(SNAKE_COL_PAIR)); }

    /* Draw walls */
    if (!walls) {
        goto exitSnakeRender;
    }

    if (areColorsAvail) { attron(COLOR_PAIR(WALL_COL_PAIR)); }
    for (int i = 0; i < NUM_WALLS; i++){
        mvaddch(walls[i].y, walls[i].x, WALL_CHAR);
    }
    if (areColorsAvail) { attroff(COLOR_PAIR(WALL_COL_PAIR)); }

exitSnakeRender:
    attroff(A_BOLD);
    return;
}



void printCommands(){
    /* Print commands to play snake */

    mvprintw(NUM_ROWS/2 -2, NUM_COLS + NUM_COLS/2, "Commands:");
	mvprintw(NUM_ROWS/2 -1, NUM_COLS + NUM_COLS/2, "    -> w : up");
	mvprintw(NUM_ROWS/2   , NUM_COLS + NUM_COLS/2, "    -> s : right");
	mvprintw(NUM_ROWS/2 +1, NUM_COLS + NUM_COLS/2, "    -> d : down");
	mvprintw(NUM_ROWS/2 +2, NUM_COLS + NUM_COLS/2, "    -> a : left");
	mvprintw(NUM_ROWS/2 +3, NUM_COLS + NUM_COLS/2, "    -> q : back to bed");

    return;
}



bool processSnakeInput(Snake* snake){
    /* Function to process player's input. Note: prevent snake from inverting motion in the same direction */

    bool quit = false;
    int inputKey = getch();

    switch (inputKey) {
        case 'a':
            if (snake->vx == SNAKE_RIGHT) break;
            snake->vx = SNAKE_LEFT;
            snake->vy = NONE;
            break;
        case 'd':
            if (snake->vx == SNAKE_LEFT) break;
            snake->vx = SNAKE_RIGHT;
            snake->vy = NONE;
            break;
        case 's':
            if (snake->vy == SNAKE_UP) break;
            snake->vy = SNAKE_DOWN;
            snake->vx = NONE;
            break;
        case 'w':
            if (snake->vy == SNAKE_DOWN) break;
            snake->vy = SNAKE_UP;
            snake->vx = NONE;
            break;
        case 'q':
            quit = true;
            break;
        default:
            break;
    }

    return quit;
}



void playSnake(bool areColorsAvail){

    /* Choose seed for random number generator */
    srand(time(NULL));

    /* Reset screen */
    clear();
    refresh();

    /* Hide cursor and set input to non-blocking mode */
    curs_set(0);
    nodelay(stdscr, TRUE);

    /* Initialize variables and data structures */
    bool quit = false;
    bool gameover = false;
    bool win = false;
    if (areColorsAvail) {
        defineSnakeColPairs();
    }
    int level = chooseLevel();
    Snake snake = initSnake();
    Wall* walls = initWalls(level, snake);
    Apple* apples = initApples(snake, walls);

    /* Game cycle */
    while (!quit && !gameover && !win) {

        /* Clear screen */
        erase();

        /* Check for apple eaten */
        checkApplesEaten(apples, &snake);

        /* Move snake */
        moveSnake(&snake);

        /* Check for gameover */
        gameover = checkGameover(&snake, walls);

        /* Check for win */
        win = (snake.length == MAX_SNAKE_LEN-1) ? true : false;

        /* Refill apples if necessary */
        refillApples(apples, snake, walls);

        /* Rendering */
        renderSnakeGame(snake, apples, walls, areColorsAvail);
        printCommands();
        mvprintw(SCORE_ROW, 0, "Score : %d", snake.length-1);
        refresh();

        /* Wait time */
        if (level == 1) {
            napms(PAUSE_FASTER * SEC);
        } else {
            napms(PAUSE * SEC);
        }

        /* Register user input */
        quit = processSnakeInput(&snake);

    }

    /* Endgame messages */
    if (gameover) {
        mvprintw(END_MSG_ROW, 0, "Game over! Final score = %d", snake.length-1);
    }

    if (win) {
        mvprintw(END_MSG_ROW, 0, "Congratulations! You won! You've reached the maximum snake size! Final score = %d", snake.length-1);
    }

    if (quit) {
        mvprintw(END_MSG_ROW, 0, "Thank you for having played! Final score = %d", snake.length-1);
    }

    /* Free memory */
    free(snake.body);
    if (walls) { free(walls); }
    free(apples);

    /* Show cursor and set input to blocking mode before returning to editor */
    curs_set(1);
    nodelay(stdscr, FALSE);

    /* Quit message */
    mvprintw(QUIT_MSG_ROW, 0, "Press any key to go back to bed");
    refresh();
    getch();

    return;
}
