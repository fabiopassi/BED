#include <ncurses.h>
#include "render.h"


static inline void moveToLine(int targetLine, Line** headOfLineList){
    /* Function to traverse the list of nodes until targetLine is reached */
    for(int i = 0; i++ < targetLine; *headOfLineList = (*headOfLineList)->next );
}



static inline void coloredPrintw(int y, int x, const char* text, int colPair, bool areColorsAvail){
    /* Function to print colored stuff on terminal (including check if colors are available, else standard colors are used) */

    if (areColorsAvail) attron(COLOR_PAIR(colPair));
    mvprintw(y, x, "%s", text);
    if (areColorsAvail) attroff(COLOR_PAIR(colPair));

    return;
}



void renderHeader(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail){

    /* Print info on editing mode */
    attron(A_BOLD);
    mvprintw(0, PRINT_NUM_LINE_COLS+1, "Editing mode: ");
    int x, y;
    getyx(stdscr, y, x);
    switch (fc->editingMode) {
        case NORMAL:
            coloredPrintw(y, x,   "N", GREEN_BKG_COLOR_PAIR, displayInfo->areColorsAvail);
            coloredPrintw(y, x+2, "I", RED_BKG_COLOR_PAIR,   displayInfo->areColorsAvail);
            break;
        case INSERT:
            coloredPrintw(y, x,   "N", RED_BKG_COLOR_PAIR,   displayInfo->areColorsAvail);
            coloredPrintw(y, x+2, "I", GREEN_BKG_COLOR_PAIR, displayInfo->areColorsAvail);
            break;
        default:
            break;
    }

    /* Print info on syntax highlighting */
    mvprintw(y, displayInfo->numTermCols / 4 - 10, "Syntax Highlighting: ");
    getyx(stdscr, y, x);
    if (syntHighWords->isActive){
        coloredPrintw(y, x, "Y", GREEN_BKG_COLOR_PAIR, displayInfo->areColorsAvail);
    } else {
        coloredPrintw(y, x, "N", RED_BKG_COLOR_PAIR,   displayInfo->areColorsAvail);
    }

    /* Print BED version */
    mvprintw(y, displayInfo->numTermCols / 2 - 5, "BED %s", BED_VERSION);

    /* Print info on CPU and RAM usage */
    if (areMachineSpecsAvail) {
        x = 3* displayInfo->numTermCols / 4 - 8;
        char text[BUFSIZE_TEXT];

        snprintf(text, BUFSIZE_TEXT, "[ CPU used: %d %%]", displayInfo->usedCpu);
        coloredPrintw(y, x, text, CPU_COLOR_PAIR, displayInfo->areColorsAvail);

        getyx(stdscr, y, x);
        x += displayInfo->numTermCols / 15;
        snprintf(text, BUFSIZE_TEXT, "[ RAM used: %d %%]", displayInfo->usedRam);
        coloredPrintw(y, x, text, RAM_COLOR_PAIR, displayInfo->areColorsAvail);
    }
    
    attroff(A_BOLD);

    return;
}



void displayFileOnScreen(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail){
    /* Function to display the file content on screen. */

    /* Update cursor postion */
    displayInfo->yCursor = fc->currLine;
    Line* tmpLine = fc->head;
    moveToLine(fc->currLine, &tmpLine);
    displayInfo->xCursor = tmpLine->currLine.currPos;

    /* Find starting line/column and number of lines/columns depending on cursor position */
    displayInfo->startRow = (displayInfo->yCursor / displayInfo->numTermRows) * displayInfo->numTermRows;
    displayInfo->nlines = min(displayInfo->numTermRows, fc->numLines - displayInfo->startRow);

    displayInfo->startCol = (displayInfo->xCursor / displayInfo->numTermCols) * displayInfo->numTermCols;

    /* Clear the required portion of screen before writing */
    bool render = true;
    bool row_only = false;

    switch (displayInfo->updateMode) {
        case NONE:
            render = false;
            break;
        case ROW_ONLY:
            row_only = true;
            move(NUM_HEADER_LINES + displayInfo->yCursor % displayInfo->numTermRows, 0);
            clrtoeol();
            break;
        case FULL_SCREEN:
            erase();
            break;
        default:
            break;
    }

    /* If no text update required, move cursor and quit */
    if (!render){
        move(NUM_HEADER_LINES + displayInfo->yCursor % displayInfo->numTermRows, PRINT_NUM_LINE_COLS + displayInfo->xCursor % displayInfo->numTermCols);
        return;
    }

    /* Update first line (dedicated to header for printing info on editing mode) if required. Header is updated only when FULL_SCREEN updateMode is set */
    if (displayInfo->updateMode == FULL_SCREEN){
        renderHeader(fc, displayInfo, syntHighWords, areMachineSpecsAvail);
    }

    /* Move to required line and find max line number value that can be displayed in line number column */
    Line* curr = fc->head;
    moveToLine(displayInfo->startRow, &curr);

    int maxLineNum = 1;
    for (int i = 0; i++ < PRINT_NUM_LINE_COLS; maxLineNum *= 10);

    /* Print line numbers (for row only update, print only the required row) */
    attron(COLOR_PAIR(NUM_LINE_COLOR_PAIR));
    for (int i = 0; i < displayInfo->nlines; i++) {
        if (row_only && displayInfo->startRow + i != fc->currLine) {
            continue;
        }
        int lineNumber = (displayInfo->startRow + 1 + i) % maxLineNum;
        mvprintw(i + NUM_HEADER_LINES, 0, "%5d", lineNumber);
        if (row_only && displayInfo->startRow + i == fc->currLine) {
            break;
        }
    }
    attroff(COLOR_PAIR(NUM_LINE_COLOR_PAIR));

    /* Print lines (separation with line numbers cycle is done because line numbers have only 1 color pair and we reduce the number of times we change color pair) */
    int currentColorPair = NUM_LINE_COLOR_PAIR;

    for (int i = 0; i < displayInfo->nlines; i++) {
        if (row_only && displayInfo->startRow + i != fc->currLine) {
            curr = curr->next;
            continue;
        }
        displayInfo->ncols = min(displayInfo->numTermCols, curr->currLine.len - 2 - displayInfo->startCol );

        for (int j = displayInfo->startCol; j < displayInfo->startCol + displayInfo->ncols; j++) {
            if (curr->currLine.colPairText[j] != currentColorPair){
                attroff(COLOR_PAIR(currentColorPair));
                currentColorPair = curr->currLine.colPairText[j];
                attron(COLOR_PAIR(currentColorPair));
                if (currentColorPair == DEFAULT_COLOR_PAIR) {
                    attroff(A_BOLD);
                    attron(A_NORMAL);
                } else {
                    attroff(A_NORMAL);
                    attron(A_BOLD);
                }
            }
            mvaddch(i + NUM_HEADER_LINES, PRINT_NUM_LINE_COLS + j - displayInfo->startCol, curr->currLine.text[j]);
        }
        curr = curr->next;
    }
    attroff(COLOR_PAIR(currentColorPair));
    if (currentColorPair != DEFAULT_COLOR_PAIR){
        attroff(A_BOLD);
        attron(A_NORMAL);
    }

    /* Move cursor on screen to correct location */
    move(NUM_HEADER_LINES + displayInfo->yCursor % displayInfo->numTermRows, PRINT_NUM_LINE_COLS + displayInfo->xCursor % displayInfo->numTermCols);

    return;
}
