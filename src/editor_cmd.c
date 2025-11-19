#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <ncurses.h>
#include "editor_cmd.h"
#include "syntax_highlighting.h"
#include "render.h"
#include "init.h"
#include "snake.h"
#include "undo.h"


static inline void moveToLine(int targetLine, Line** headOfLineList){
    /* Function to traverse the list of nodes until targetLine is reached */
    for(int i = 0; i++ < targetLine; *headOfLineList = (*headOfLineList)->next );
}



UpdateMode mvCursorHorizontal(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    UpdateMode updateMode;
    Line* line = fc->head;

    /* If we are at first letter, we cannot move left */
    if (fc->currLine == 0 && fc->head->currLine.currPos == 0 && direction == -1) {
        return NONE;
    }

    /* If we are at last letter, we cannot move right */
    if (fc->currLine == fc->numLines-1 && direction == +1) {
        Line* lastLine = fc->head;
        moveToLine(fc->numLines-1, &lastLine);
        if (lastLine->currLine.currPos == lastLine->currLine.len-2) {
            return NONE;
        }
    }

    moveToLine(fc->currLine, &line);

    /* Move cursor */
    line->currLine.currPos += direction;

    /* Change row if required (previous or next) */
    if (line->currLine.currPos > line->currLine.len-2) {
        line->currLine.currPos = line->currLine.len-2;
        fc->currLine++;
        line = line->next;
        line->currLine.currPos = 0;
    }

    if (line->currLine.currPos < 0) {
        line->currLine.currPos = 0;
        fc->currLine--;
        line = line->prev;
        line->currLine.currPos = line->currLine.len-2;
    }

    /* If we surpass the boundaries that we currently see (both vertically or horizontally), we update everything; otherwise, nothing. If we are selecting stuff, we update row */
    int newStartRow = (fc->currLine / displayInfo->numTermRows) * displayInfo->numTermRows;
    int newStartCol = (line->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;

    if (newStartCol != displayInfo->startCol || newStartRow != displayInfo->startRow ){
        updateMode = FULL_SCREEN;
    } else if (bufSel->isActive) {
        updateMode = ROW_ONLY;
    } else {
        updateMode = NONE;
    }

    return updateMode;
}



UpdateMode mvCursorHorizontalFast(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);
    int initLine = fc->currLine;
    UpdateMode updateMode = ROW_ONLY;

    /* If I am on spaces, I reach a word and quit */
    while (isspace(line->currLine.text[line->currLine.currPos]) ) {
        updateMode = mvCursorHorizontal(fc, direction, displayInfo, bufSel);
        if (fc->currLine != initLine) {
            line = (fc->currLine < initLine) ? line->prev : line->next;
            initLine = fc->currLine;
        }
        /* Check if you are arrived at document boundaries (maybe the document finishes with a space) */
        if (fc->currLine == fc->numLines-1 && line->currLine.currPos == line->currLine.len-2 && direction == +1) { return updateMode; }
        if (fc->currLine == 0 && fc->head->currLine.currPos == 0 && direction == -1) { return updateMode; }
    }

    /* If updateMode has been modified, it means I encountered spaces and I have used the input to reach a word. I am ok with this. Note that mvCursorHorizontal cannot return ROW_ONLY. */
    if (updateMode != ROW_ONLY) { 
        return updateMode;
    }

    /* If I was not on spaces, I traverse a word until I find a space */
    while(!isspace(line->currLine.text[line->currLine.currPos])){
        updateMode = mvCursorHorizontal(fc, direction, displayInfo, bufSel);
        if (fc->currLine != initLine) {
            line = (fc->currLine < initLine) ? line->prev : line->next;
            initLine = fc->currLine;
        }
        /* Check if you are arrived at document boundaries (maybe the document finishes with a space) */
        if (fc->currLine == fc->numLines-1 && line->currLine.currPos == line->currLine.len-2 && direction == +1) { return updateMode; }
        if (fc->currLine == 0 && fc->head->currLine.currPos == 0 && direction == -1) { return updateMode; }
    }

    /* And then I traverse the space to get on the next word */
    while (isspace(line->currLine.text[line->currLine.currPos]) ) {
        updateMode = mvCursorHorizontal(fc, direction, displayInfo, bufSel);
        if (fc->currLine != initLine) {
            line = (fc->currLine < initLine) ? line->prev : line->next;
            initLine = fc->currLine;
        }
        /* Check if you are arrived at document boundaries (maybe the document finishes with a space) */
        if (fc->currLine == fc->numLines-1 && line->currLine.currPos == line->currLine.len-2 && direction == +1) { return updateMode; }
        if (fc->currLine == 0 && fc->head->currLine.currPos == 0 && direction == -1) { return updateMode; }
    }

    return updateMode;

}



UpdateMode mvCursorHorizontalSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);

    if (!bufSel->isActive) {
        bufSel->startLine = fc->currLine;
        bufSel->startPos = line->currLine.currPos;
        bufSel->isActive = true;
    }

    UpdateMode updateMode = mvCursorHorizontal(fc, direction, displayInfo, bufSel);

    line = fc->head;
    moveToLine(fc->currLine, &line);

    bufSel->endLine = fc->currLine;
    bufSel->endPos = line->currLine.currPos;

    updateMode = (updateMode == FULL_SCREEN) ? updateMode : ROW_ONLY;

    return updateMode;
}



UpdateMode mvCursorHorizontalFastSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);

    if (!bufSel->isActive) {
        bufSel->startLine = fc->currLine;
        bufSel->startPos = line->currLine.currPos;
        bufSel->isActive = true;
    }

    UpdateMode updateMode = mvCursorHorizontalFast(fc, direction, displayInfo, bufSel);

    line = fc->head;
    moveToLine(fc->currLine, &line);

    bufSel->endLine = fc->currLine;
    bufSel->endPos = line->currLine.currPos;

    return updateMode;

}



UpdateMode mvCursorVertical(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    UpdateMode updateMode;
    Line* line = fc->head;

    /* If start or end of the file is reached, cannot go further */
    if (fc->currLine == 0 && direction == -1) { return NONE; }
    if (fc->currLine == fc->numLines-1 && direction == +1) { return NONE; }

    /* Move cursor and choose position on the line depending on previous line position */
    moveToLine(fc->currLine, &line);
    int prevCurrPos = line->currLine.currPos;

    fc->currLine += direction;
    line = (direction == +1) ? line->next : line->prev;

    line->currLine.currPos = min(prevCurrPos, line->currLine.len - 2);

    /* If we surpass the boundaries that we currently see, we update everything; otherwise, nothing */
    int newStartRow = (fc->currLine / displayInfo->numTermRows) * displayInfo->numTermRows;
    int newStartCol = (line->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;

    if (newStartCol != displayInfo->startCol || newStartRow != displayInfo->startRow || bufSel->isActive){
        updateMode = FULL_SCREEN;
    } else {
        updateMode = NONE;
    }

    return updateMode;
}



UpdateMode mvCursorVerticalFast(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);
    UpdateMode updateMode = ROW_ONLY;
    int foundBeginBlockFromSpace = 0;

    int newStartRow;
    int newStartCol;

    /* Move up by one line if going upward: done to exit from the first line of a block if you are already there */
    if (direction == -1) {
        if (fc->currLine == 0 && direction == -1) { return NONE; }
        if (fc->currLine == fc->numLines-1 && direction == +1) { return NONE; }
        fc->currLine += direction;
        line = (direction == +1) ? line->next : line->prev;
        line->currLine.currPos = 0;
    }

    /* Skip spaces: get to previous/next block if necessary */
    while(line->currLine.len == 2) {
        if (fc->currLine == 0 && direction == -1) { goto defineUpdateMode; }
        if (fc->currLine == fc->numLines-1 && direction == +1) { goto defineUpdateMode; }
        fc->currLine += direction;
        line = (direction == +1) ? line->next : line->prev;
        line->currLine.currPos = 0;
        foundBeginBlockFromSpace = 1;
    }

    /* If you are going downward and started from a space: stop here, you are at the beginning of the block */
    if (foundBeginBlockFromSpace && direction == +1) {
        goto defineUpdateMode;
    }

    /* If going upward or if going downward from within a block: go through the whole block */
    while (line->currLine.len > 2) {
        if (fc->currLine == 0 && direction == -1) { goto defineUpdateMode; }
        if (fc->currLine == fc->numLines-1 && direction == +1) { goto defineUpdateMode; }
        fc->currLine += direction;
        line = (direction == +1) ? line->next : line->prev;
        line->currLine.currPos = 0;
    }

    /* If going upward: simply go down by 1 and you are at the beginning of the block */
    if (direction == -1) {
        updateMode = mvCursorVertical(fc, -direction, displayInfo, bufSel);
        goto defineUpdateMode;
    }

    /* If you are going downward and started from within a block: skip also the spaces after the block to get to the next block */
    while (line->currLine.len == 2) {
        if (fc->currLine == fc->numLines-1 && direction == +1) { goto defineUpdateMode; }
        fc->currLine += direction;
        line = (direction == +1) ? line->next : line->prev;
        line->currLine.currPos = 0;
    }

    goto defineUpdateMode;

    /* Part where update mode is defined */
defineUpdateMode:

    newStartRow = (fc->currLine / displayInfo->numTermRows) * displayInfo->numTermRows;
    newStartCol = (line->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;

    if (newStartCol != displayInfo->startCol || newStartRow != displayInfo->startRow ){
        updateMode = FULL_SCREEN;
    } else {
        updateMode = NONE;
    }

    return updateMode;

}



UpdateMode mvCursorVerticalSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel){

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);

    if (!bufSel->isActive) {
        bufSel->startLine = fc->currLine;
        bufSel->startPos = line->currLine.currPos;
        bufSel->isActive = true;
    }

    UpdateMode updateMode = mvCursorVertical(fc, direction, displayInfo, bufSel);

    line = fc->head;
    moveToLine(fc->currLine, &line);

    bufSel->endLine = fc->currLine;
    bufSel->endPos = line->currLine.currPos;

    return updateMode;
}



UpdateMode rmChar(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack){

    /* If at beginning of file, cannot cancel anything */
    if (fc->currLine == 0 && fc->head->currLine.currPos == 0) {
        return NONE;
    }

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);
    char c;                                      /* Cancelled char (used to store in undoStack) */

    /* If in the middle of the current line, simply erase the char */
    if (line->currLine.currPos > 0) {
        c = line->currLine.text[line->currLine.currPos - 1];
        for(int i = line->currLine.currPos; i < line->currLine.len; i++){
            line->currLine.text[i-1] = line->currLine.text[i];
            line->currLine.colPairText[i-1] = line->currLine.colPairText[i];
        }
        line->currLine.len--;
        line->currLine.currPos--;
        assignColorsToLine(line, MULTILINE_COMMENT_ABSENT, syntHighWords);

        /* Store action in undo stack */
        if (updateStack) {
            *undoStack = addActionToStack(*undoStack, REMOVE_CHAR, fc->currLine, line->currLine.currPos, USELESS, USELESS, USELESS, USELESS, c, NULL, NULL);
        }

        /* If we surpass the boundaries that we currently see, we update everything; otherwise, nothing */
        int newStartCol = (line->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;
        return ((newStartCol != displayInfo->startCol) ? FULL_SCREEN : ROW_ONLY);
    }

    /* If at the beginning of the line and pressing backspace, the current line must be placed after the previous one (erasing the current line) */
    line = line->prev;
    line->currLine.len -= 2;                                /* Remove \n and \0 from previous line, they are inherited from the current line*/
    int finalCursorPos = line->currLine.len;

    for(int j = 0; j < line->next->currLine.len; j++){
        line->currLine.len++;
        if (line->currLine.len == line->currLine.chunks * CHUNK_LEN -1) {
            extendLineText(line);
        }
        line->currLine.text[line->currLine.len-1] = line->next->currLine.text[j];
        line->currLine.colPairText[line->currLine.len-1] = line->next->currLine.colPairText[j];
    }
    assignColorsToLine(line, MULTILINE_COMMENT_ABSENT, syntHighWords);
    fc->currLine--;
    line->currLine.currPos = finalCursorPos;

    Line* nodeToRemove = line->next;
    line->next = nodeToRemove->next;
    if (nodeToRemove->next != NULL) {
        nodeToRemove->next->prev = line;
    }

    nodeToRemove->next = NULL;
    nodeToRemove->prev = NULL;
    free(nodeToRemove->currLine.text);
    free(nodeToRemove->currLine.colPairText);
    free(nodeToRemove);

    fc->numLines--;

    /* Update undo stack if required */
    if (updateStack) {
            *undoStack = addActionToStack(*undoStack, REMOVE_CHAR, fc->currLine, line->currLine.currPos, USELESS, USELESS, USELESS, USELESS, '\n', NULL, NULL);
        }

    return FULL_SCREEN;
}



Line* addNewEmptyLine(Line* head, int currLineNum, bool allocTextAndCol){
    /* Function to add a new empty line node after the line with line number currLineNum */

    Line* currLine = head;

    /* Go to desired position */
    moveToLine(currLineNum, &currLine);

    /* Alloc memory for the node and set values */
    Line* newLine = (Line*) malloc(sizeof(Line));
    if (!newLine){
        endwin();
        fprintf(stderr, "Error: could not allocate newLine pointer with malloc() in addNewEmptyLine function.\n");
        exit(ERR_MALLOC);
    }

    newLine->currLine.chunks = 1;
    newLine->currLine.len = 0;
    newLine->currLine.currPos = 0;

    if (allocTextAndCol) {
        newLine->currLine.text = (char*) malloc(newLine->currLine.chunks * CHUNK_LEN * sizeof(char));
        newLine->currLine.colPairText = (uint8_t*) malloc(newLine->currLine.chunks * CHUNK_LEN * sizeof(uint8_t));
        if (!(newLine->currLine.text) || !(newLine->currLine.colPairText)){
            endwin();
            fprintf(stderr, "Error: could not allocate text or colPairText pointer with malloc() in addNewEmptyLine function.\n");
            exit(ERR_MALLOC);
        }
    }

    /* Update pointers in case of adding to end of list */
    if (currLine->next == NULL){ 
        newLine->prev = currLine;
        currLine->next = newLine;
        newLine->next = NULL;
        return head;
    }

    /* Update pointers in other cases (NOTE: does not include adding newline as new head, but this does not happen in this program - or at least I hope so) */
    Line* oldNext = currLine->next;

    oldNext->prev = newLine;
    newLine->prev = currLine;

    currLine->next = newLine;
    newLine->next = oldNext;

    return head;
}



void addNewLine(FileContent* fc, SyntaxHighlightingWords* syntHighWords, bool indentLine, ActionNode** undoStack, bool updateStack){

    /* Add new empty line */
    fc->head = addNewEmptyLine(fc->head, fc->currLine, ALLOC_TEXT_AND_COL);
    fc->numLines++;

    Line* line = fc->head;
    moveToLine(fc->currLine, &line);

    /* Indent stuff with spaces, if required */
    if (indentLine) {
        int indentChars;
        for(indentChars = 0; line->currLine.text[indentChars] == ' ' && indentChars < line->currLine.currPos; indentChars++);

        for(int i = 0; i < indentChars; i++){
            line->next->currLine.len++;
            if (line->next->currLine.len == line->next->currLine.chunks * CHUNK_LEN -1) {
                extendLineText(line->next);
            }
            line->next->currLine.text[i] = ' ';
        }
        line->next->currLine.currPos = line->next->currLine.len;
    }

    /* Move the characters from previous line, if required */
    for(int j = line->currLine.currPos; j < line->currLine.len; j++){
        line->next->currLine.len++;
        if (line->next->currLine.len == line->next->currLine.chunks * CHUNK_LEN -1) {
            extendLineText(line->next);
        }
        line->next->currLine.text[line->next->currLine.currPos + j - line->currLine.currPos] = line->currLine.text[j];
        line->next->currLine.colPairText[line->next->currLine.currPos + j - line->currLine.currPos] = line->currLine.colPairText[j];
    }

    line->currLine.len = line->currLine.currPos+2;
    line->currLine.text[line->currLine.currPos] = '\n';
    line->currLine.colPairText[line->currLine.currPos] = DEFAULT_COLOR_PAIR;
    line->currLine.text[line->currLine.currPos+1] = '\0';
    line->currLine.colPairText[line->currLine.currPos+1] = DEFAULT_COLOR_PAIR;

    assignColorsToLine(line, MULTILINE_COMMENT_ABSENT, syntHighWords);
    assignColorsToLine(line->next, MULTILINE_COMMENT_ABSENT, syntHighWords);

    fc->currLine++;

    /* Update undo stack, if required */
    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, ADD_CHAR, fc->currLine, 0, USELESS, USELESS, USELESS, USELESS, '\n', NULL, NULL);
    }

    return;
}



void saveDocument(FileContent* fc, const char* filename, ActionNode** undoStack){

    FILE* outFile = fopen(filename, "w");
    if (!outFile) {
        endwin();
        fprintf(stderr, "Could not open file for saving operations\n.");
        exit(ERR_SAVE_FILE);
    }

    attron(COLOR_PAIR(SAVE_COLOR_PAIR));
    move(0,0);
    clrtoeol();
    printw(SAVE_MSG);
    attroff(COLOR_PAIR(SAVE_COLOR_PAIR));

    refresh();

    Line* line = fc->head;
    for(int i = 0; i < fc->numLines; i++){
        for(int j = 0; j < line->currLine.len; j++) {

            if (line->currLine.text[j] == ' ') {
                int numSpaces = 1;
                for (int k = 1; k < TAB_LEN; k++) {
                    numSpaces = (line->currLine.text[j+k] == ' ') ? numSpaces+1 : numSpaces;
                }
                if (numSpaces == TAB_LEN) {
                    fputc('\t', outFile);
                    j += TAB_LEN - 1;
                    continue;
                }
            }

            if (isprint(line->currLine.text[j]) || line->currLine.text[j] == '\n') {
                fputc(line->currLine.text[j], outFile);
            }
        }
        line = line->next;
    }

    napms(PAUSE_FOR_SAVE);
    fclose(outFile);

    /* Reset undo stack */
    freeStack(*undoStack);
    *undoStack = NULL;

    return;
}



void goToLine(FileContent* fc){

    int c;
    char lineToReachStr[STR_BUF_GOTO];
    int countChars = 0;

    attron(COLOR_PAIR(GOTO_LINE_COLOR_PAIR));
    move(0,0);
    clrtoeol();
    printw(GO_TO_LINE_MSG);
    refresh();

    while ((c = getch()) != ctrl('m') && countChars < STR_BUF_GOTO) {
        if (c == KEY_BACKSPACE  && countChars > 0) {
            lineToReachStr[countChars-1] = ' ';
            move(0, strlen(GO_TO_LINE_MSG) + countChars - 1);
            clrtoeol();
            countChars--;
            refresh();
        }
        if (isprint(c)){
            lineToReachStr[countChars] = c;
            mvaddch(0, strlen(GO_TO_LINE_MSG) + countChars++, lineToReachStr[countChars-1]);
            refresh();
        }
        if (c == ctrl('q')) {
            return;
        }
    }
    lineToReachStr[countChars++] = '\0';

    attroff(COLOR_PAIR(GOTO_LINE_COLOR_PAIR));
    int lineToReachInt = atoi(lineToReachStr);

    if (lineToReachInt == 0 || lineToReachInt > fc->numLines) {
        attron(COLOR_PAIR(ERR_COLOR_PAIR));
        mvprintw(0, 0, ERR_GO_TO_LINE_MSG);
        attroff(COLOR_PAIR(ERR_COLOR_PAIR));
        refresh();
        napms(PAUSE_FOR_GO_TO_LINE);
        return;
    }

    fc->currLine = lineToReachInt - 1;
    return;
}



int findPattern(FileContent* fc, char* pattern, int startRow, int startCol, int* foundRowCol){

    Line* line = fc->head;
    moveToLine(startRow, &line);

    int patternLen = strlen(pattern);

    for(int col = startCol; col < line->currLine.len - patternLen -1; col++) {
        if (memcmp(pattern, line->currLine.text + col, patternLen) == 0) {
            foundRowCol[0] = startRow;
            foundRowCol[1] = col;
            for(int i = col; i < col + patternLen; line->currLine.colPairText[i++] = FIND_PATTERN_COLOR_PAIR);
            return 1;
        }
    }
    line = line->next;
    startRow++;
    for(int l = startRow; l < fc->numLines; l++){
        for(int col = 0; col < line->currLine.len - patternLen -1; col++) {
            if (memcmp(pattern, line->currLine.text + col, patternLen) == 0) {
                foundRowCol[0] = l;
                foundRowCol[1] = col;
                for(int i = col; i < col + patternLen; line->currLine.colPairText[i++] = FIND_PATTERN_COLOR_PAIR);
                return 1;
            }
        }
        line = line->next;
    }

    return 0;
}



void findUserDefinedPattern(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail){

    int* patternCoords = (int*) malloc(2 * MAX_NUM_PATTERNS_FIND * sizeof(int));
    int foundRowCol[2];
    foundRowCol[0] = 0; foundRowCol[1] = -1;
    int c;
    char pattern[STR_BUF_FIND];
    int countChars = 0;
    int foundPattern = 0;
    Line* line;

    attron(COLOR_PAIR(FIND_PATTERN_COLOR_PAIR));
    move(0,0);
    clrtoeol();
    printw(FIND_PATTERN_MSG);
    refresh();

    while ((c = getch()) != ctrl('m') && countChars < STR_BUF_FIND) {
        if (c == KEY_BACKSPACE  && countChars > 0) {
            pattern[countChars-1] = ' ';
            move(0, strlen(FIND_PATTERN_MSG) + countChars - 1);
            clrtoeol();
            countChars--;
            refresh();
        }
        if (isprint(c)){
            pattern[countChars] = c;
            mvaddch(0, strlen(FIND_PATTERN_MSG) + countChars++, pattern[countChars-1]);
            refresh();
        }
        if (c == ctrl('q')) {
            return;
        }
    }

    attroff(COLOR_PAIR(FIND_PATTERN_COLOR_PAIR));
    pattern[countChars++] = '\0';

    int maxIdx = 0;
    do {
        foundPattern = findPattern(fc, pattern, foundRowCol[0], foundRowCol[1]+1, foundRowCol);
        if (foundPattern) {
            patternCoords[maxIdx++] = foundRowCol[0];
            patternCoords[maxIdx++] = foundRowCol[1];
        }

    } while(foundPattern && maxIdx < 2 * MAX_NUM_PATTERNS_FIND - 2);

    if (maxIdx == 0) {
        move(0,0);
        clrtoeol();
        attron(COLOR_PAIR(ERR_COLOR_PAIR));
        mvprintw(0, 0, ERR_FIND_PATTERN_MSG);
        attroff(COLOR_PAIR(ERR_COLOR_PAIR));
        refresh();
        napms(PAUSE_FOR_FIND_PATTERN);
        goto FreeMemAndReturn;
    }

    int currPattern = 0;
    int x, y;
    do {

        switch(c) {
            case 'g':
                currPattern = min(currPattern + 2, maxIdx - 2);
                break;
            case 'd':
                currPattern = max(currPattern - 2, 0);
                break;
            default:
                break;
        }

        fc->currLine = patternCoords[currPattern];
        line = fc->head;
        moveToLine(fc->currLine, &line);
        line->currLine.currPos = patternCoords[currPattern + 1];

        displayInfo->updateMode = FULL_SCREEN;
        displayFileOnScreen(fc, displayInfo, syntHighWords, areMachineSpecsAvail);
        getyx(stdscr, y, x);

        attron(COLOR_PAIR(FIND_PATTERN_COLOR_PAIR));
        move(0, 0);
        clrtoeol();
        printw(CONTINUE_FIND_PATTERN_MSG);
        attroff(COLOR_PAIR(FIND_PATTERN_COLOR_PAIR));

        move(y, x);
        refresh();

    } while((c = getch()) != 'q');

FreeMemAndReturn:
    /* Fix colors after coloring found words, free memory and return */
    assignColorsToText(fc, syntHighWords);
    free(patternCoords);
    return;

}



void printHelpCmd(int lineNumber,char* cmd, char* function){
    attron(COLOR_PAIR(HELP_COLOR_PAIR));
    mvprintw(lineNumber, 0, "%s", cmd);
    attroff(COLOR_PAIR(HELP_COLOR_PAIR));
    mvprintw(lineNumber, strlen(cmd), "%c%s", ' ', function);
    return;
}



void printHelp(){

    clear();
    int lineNumber = 0;

    mvprintw(lineNumber++, 0, "Welcome to BED help!");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Fundamental commands:");
    printHelpCmd(lineNumber++, "CTRL+H", "Enter/exit help");
    printHelpCmd(lineNumber++, "CTRL+Q", "Close editor");
    printHelpCmd(lineNumber++, "CTRL+S", "Save document");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Basic navigation commands:");
    printHelpCmd(lineNumber++, "RIGHT_ARROW", "Move right");
    printHelpCmd(lineNumber++, "LEFT_ARROW", "Move left");
    printHelpCmd(lineNumber++, "DOWN_ARROW", "Move down");
    printHelpCmd(lineNumber++, "UP_ARROW", "Move up");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Fast navigation commands:");
    printHelpCmd(lineNumber++, "CTRL+RIGHT_ARROW", "Move right word by word");
    printHelpCmd(lineNumber++, "CTRL+LEFT_ARROW", "Move left word by word");
    printHelpCmd(lineNumber++, "CTRL+DOWN_ARROW", "Move down to the beginning of the paragraph (paragraphs are separated by empty lines)");
    printHelpCmd(lineNumber++, "CTRL+UP_ARROW", "Move up to the beginning of the paragraph (paragraphs are separated by empty lines)");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Basic text selection commands:");
    printHelpCmd(lineNumber++, "SHIFT+RIGHT_ARROW", "Move right and select letters for copy/paste options");
    printHelpCmd(lineNumber++, "SHIFT+LEFT_ARROW", "Move left and select letters for copy/paste options");
    printHelpCmd(lineNumber++, "SHIFT+DOWN_ARROW", "Move down and select letters for copy/paste options");
    printHelpCmd(lineNumber++, "SHIFT+UP_ARROW", "Move up and select letters for copy/paste options");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Fast text selection commands:");
    printHelpCmd(lineNumber++, "CTRL+SHIFT+RIGHT_ARROW", "Move right word by word and select letters for copy/paste options (could now work if your default terminal shortcut overwrite this one)");
    printHelpCmd(lineNumber++, "CTRL+SHIFT+LEFT_ARROW", "Move left word by word and select letters for copy/paste options (could now work if your default terminal shortcut overwrite this one)");
    lineNumber++;
    mvprintw(lineNumber++, 0, "Other commands:");
    printHelpCmd(lineNumber++, "BACKSPACE", "Delete character");
    printHelpCmd(lineNumber++, "ENTER", "Add newline");
    printHelpCmd(lineNumber++, "CTRL+Z", "Undo");
    printHelpCmd(lineNumber++, "CTRL+C", "Copy selected characters");
    printHelpCmd(lineNumber++, "CTRL+X", "Cut selected characters");
    printHelpCmd(lineNumber++, "CTRL+V", "Paste previously copied characters");
    printHelpCmd(lineNumber++, "CTRL+D", "Delete the current line");
    printHelpCmd(lineNumber++, "CTRL+7", "Comment/Uncomment selected lines");
    printHelpCmd(lineNumber++, "CTRL+L", "Go to a specific line");
    printHelpCmd(lineNumber++, "CTRL+F", "Find a pattern in the file");
    printHelpCmd(lineNumber++, "CTRL+Y", "Enable/Disable syntax highlighting (if available for your file extension)");
    printHelpCmd(lineNumber++, "CTRL+E", "Enable/Disable insert mode (i.e. replace current chars instead of adding new chars when writing)");
    printHelpCmd(lineNumber++, "CTRL+P", "Play snake (you deserve some rest every now and then)");
    printHelpCmd(lineNumber++, "F4", "Italian culture meme");

    refresh();

    for (int c = ' '; c != ctrl('h'); c = getch());

    return;
}



UpdateMode addChar(FileContent* fc, char c, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack){
    /* Function to add a printable character to a line */

    Line* lineToModify = fc->head;
    moveToLine(fc->currLine, &lineToModify);

    /* Update undo stack, if required */
    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, ADD_CHAR, fc->currLine, lineToModify->currLine.currPos, USELESS, USELESS, USELESS, USELESS, c, NULL, NULL);
    }

    /* Add character */
    lineToModify->currLine.len++;

    if (lineToModify->currLine.len > lineToModify->currLine.chunks * CHUNK_LEN - 2) {
        extendLineText(lineToModify);
    }

    for(int i = lineToModify->currLine.len-2; i >= lineToModify->currLine.currPos; i--){
        lineToModify->currLine.text[i+1] = lineToModify->currLine.text[i];
        lineToModify->currLine.colPairText[i+1] = lineToModify->currLine.colPairText[i];
    }

    lineToModify->currLine.text[lineToModify->currLine.currPos] = c;
    lineToModify->currLine.colPairText[lineToModify->currLine.currPos++] = DEFAULT_COLOR_PAIR;

    bool updateAllColors = false;
    if (syntHighWords->multiLineComment != NULL) {
        int len = strlen(syntHighWords->multiLineComment);
        for (int i = 0; i < len; i++) {
            if (c == syntHighWords->multiLineComment[i]) { updateAllColors = true; }
        }
    }

    if (updateAllColors) {
        assignColorsToText(fc, syntHighWords);
    } else {
        assignColorsToLine(lineToModify, MULTILINE_COMMENT_ABSENT, syntHighWords);
    }

    int newStartCol = (lineToModify->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;

    if (newStartCol != displayInfo->startCol || updateAllColors){
        return FULL_SCREEN;
    } else {
        return ROW_ONLY;
    }

}



UpdateMode insertChar(FileContent* fc, char c, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack){
    /* Function to insert a character in the current line (this function overwrites the char at the cursor position) */

    Line* lineToModify = fc->head;
    moveToLine(fc->currLine, &lineToModify);

    /* If end of line, simply add the char */
    if (lineToModify->currLine.currPos == lineToModify->currLine.len - 2) {
        return addChar(fc, c, displayInfo, syntHighWords, undoStack, UPDATE_UNDO_STACK);
    }

    /* If not end of line, overwrite char in cursor position */
    char oldChar = lineToModify->currLine.text[lineToModify->currLine.currPos];
    *undoStack = addActionToStack(*undoStack, REMOVE_CHAR, fc->currLine, lineToModify->currLine.currPos, USELESS, USELESS, USELESS, USELESS, oldChar, NULL, NULL);
    *undoStack = addActionToStack(*undoStack, ADD_CHAR, fc->currLine, lineToModify->currLine.currPos, USELESS, USELESS, USELESS, USELESS, c, NULL, NULL);
    lineToModify->currLine.text[lineToModify->currLine.currPos] = c;
    lineToModify->currLine.colPairText[lineToModify->currLine.currPos++] = DEFAULT_COLOR_PAIR;

    assignColorsToLine(lineToModify, MULTILINE_COMMENT_ABSENT, syntHighWords);

    int newStartCol = (lineToModify->currLine.currPos / displayInfo->numTermCols) * displayInfo->numTermCols;

    return ((newStartCol != displayInfo->startCol) ? FULL_SCREEN : ROW_ONLY);

}



void copyBufferSelection(FileContent* fc, DisplayInfo* displayInfo, BufferSelection* bufSel, BufferCopyPaste* bufCpPst, bool rmSel, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack){
    /* Function to copy the selected part of text into a text buffer (like a clipboard).
       When rmSel is true, this works as "cut" option. If it is false, it acts as "copy" option. */

    
    if (!bufSel->isActive) {
        return;
    }

    if (bufSel->startLine > bufSel->endLine) {
        swapInt(&(bufSel->startLine), &(bufSel->endLine));
        swapInt(&(bufSel->startPos), &(bufSel->endPos));
    }

    if (bufSel->startLine == bufSel->endLine && bufSel->startPos > bufSel->endPos) {
        swapInt(&(bufSel->startPos), &(bufSel->endPos));
    }

    bufCpPst->len = 0;
    bufCpPst->chunks = 1;

    char* tmp = (char*) realloc(bufCpPst->buf, CHUNK_LEN * sizeof(char));
    if (!tmp){
        endwin();
        fprintf(stderr, "Error while reallocating buffer for copy paste in CopyBufferSelection() function\n");
        exit(ERR_REALLOC);
    }
    bufCpPst->buf = tmp;
    tmp = NULL;

    /* Start from the beginning of the selection and copy it */
    Line* line = fc->head;
    moveToLine(bufSel->startLine, &line);

    int currLine = bufSel->startLine;
    int col = bufSel->startPos;

    while(currLine != bufSel->endLine || col != bufSel->endPos) {

        if (bufCpPst->len > bufCpPst->chunks * CHUNK_LEN - 2) {
            bufCpPst->chunks++;
            tmp = (char*) realloc(bufCpPst->buf, bufCpPst->chunks * CHUNK_LEN * sizeof(char));
            if (!tmp){
                endwin();
                fprintf(stderr, "Error while reallocating buffer for copy paste in CopyBufferSelection() function\n");
                exit(ERR_REALLOC);
            }
            bufCpPst->buf = tmp;
            tmp = NULL;
        }

        if (isprint(line->currLine.text[col])){
            bufCpPst->buf[bufCpPst->len++] = line->currLine.text[col++];
            continue;
        }

        if (line->currLine.text[col] == '\n'){
            if (currLine == bufSel->endLine && col == bufSel->endPos) {
                break;
            }
            bufCpPst->buf[bufCpPst->len++] = line->currLine.text[col];
            currLine++;
            col = 0;
            line = line->next;
        }

    }

    bufCpPst->buf[bufCpPst->len++] = '\0';

    if (!rmSel) {
        return;
    }

    /* Remove the selected characters, if required (cut option) */

    /* Update undo stack if required */
    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, CUT, USELESS, USELESS, bufSel->startLine, bufSel->startPos, USELESS, USELESS, USELESS, NULL, bufCpPst->buf);
    }

    /* First remove whole lines (if any whole line must be removed) */
    if (bufSel->endLine > bufSel->startLine + 1) {
        line = fc->head;
        moveToLine(bufSel->startLine + 1, &line);
        for (int i = bufSel->startLine+1; i < bufSel->endLine; i++){
            Line* tmpLine = line;
            line->prev->next = line->next;
            line->next->prev = line->prev;
            line = line->next;

            tmpLine->next = NULL;
            tmpLine->prev = NULL;
            free(tmpLine->currLine.text);
            free(tmpLine->currLine.colPairText);
            free(tmpLine);
            fc->numLines--;
        }
    }

    /* Finally remove remaining characters between partially selected lines */
    fc->currLine = (bufSel->startLine == bufSel->endLine) ? bufSel->startLine : bufSel->startLine + 1;
    line->currLine.currPos = bufSel->endPos;

    while (fc->currLine != bufSel->startLine || line->currLine.currPos != bufSel->startPos) {

        rmChar(fc, displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);

        line = fc->head;
        moveToLine(fc->currLine, &line);

    }

    return;
}



void pasteBuffer(FileContent* fc, DisplayInfo* displayInfo, BufferCopyPaste* bufCpPst, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack){
    /* Paste the copied/cut buffer */

    if (bufCpPst->buf == NULL) {
        return;
    }

    int sl, sc;
    Line* line = fc->head;

    sl = fc->currLine;
    moveToLine(fc->currLine, &line);
    sc = line->currLine.currPos;

    int i = 0;
    while (bufCpPst->buf[i]) {

        if (isprint(bufCpPst->buf[i])) {
            addChar(fc, bufCpPst->buf[i], displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);
        }

        if (bufCpPst->buf[i] == '\n') {
            addNewLine(fc, syntHighWords, NOT_INDENT_LINE, NULL, NOT_UPDATE_UNDO_STACK);
        }

        i++;

    }

    int el, ec;
    line = fc->head;
    el = fc->currLine;
    moveToLine(fc->currLine, &line);
    ec = line->currLine.currPos;

    assignColorsToText(fc, syntHighWords);

    /* Update stack, if required */
    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, PASTE, USELESS, USELESS, sl, sc, el, ec, USELESS, NULL, NULL);
    }

    return;
}



static inline void printSyntHighErrMsg(){
    /* Print an error message when trying to use syntax highlighting and it is not available */

    move(0,0);
    clrtoeol();
    attron(COLOR_PAIR(ERR_COLOR_PAIR));
    printw(SYNT_HIGH_ERR_MSG);
    attroff(COLOR_PAIR(ERR_COLOR_PAIR));
    refresh();
    napms(PAUSE_SYNT_HIGH_ERR);

    return;
}



void syntaxHighlightingSwitch(FileContent* fc, SyntaxHighlightingWords* syntHighWords){
    /* Function to activate/deactivate syntax highlighting */

    if (syntHighWords->isAvailable) {
        syntHighWords->isActive = !syntHighWords->isActive;
        assignColorsToText(fc, syntHighWords);
    } else {
        printSyntHighErrMsg();
    }

    return;
}



void deleteSingleLine(FileContent* fc, ActionNode** undoStack, bool updateStack) {
    /* Function to delete only the line where the cursor is currently pointing */

    if (fc->numLines == 1) {
        return;
    }

    Line* lineToRemove = fc->head;
    moveToLine(fc->currLine, &lineToRemove);

    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, DELETE_LINE, fc->currLine-1, USELESS, USELESS, USELESS, USELESS, USELESS, USELESS, lineToRemove, NULL);
    }

    if (fc->currLine == 0) {
        fc->head = lineToRemove->next;
        lineToRemove->next->prev = fc->head;
    }
    else if (fc->currLine == fc->numLines - 1) {
        lineToRemove->prev->next = NULL;
    }
    else {
        lineToRemove->next->prev = lineToRemove->prev;
        lineToRemove->prev->next = lineToRemove->next;
    }

    lineToRemove->next = NULL;
    lineToRemove->prev = NULL;
    free(lineToRemove->currLine.text);
    free(lineToRemove->currLine.colPairText);
    free(lineToRemove);

    if (fc->currLine == fc->numLines-1) {
        fc->currLine--;
    }
    fc->numLines--;

    return;
}



void commentSelectedLines(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, BufferSelection* bufSel, ActionNode** undoStack, bool updateStack){
    /* Transform selected lines into single-line-commented lines. If the lines are ALL already commented, uncomment them */

    /* Check prerequisites */
    if (!bufSel->isActive){
        return;
    }

    if (!syntHighWords->isAvailable){
        printSyntHighErrMsg();
        return;
    }

    if (bufSel->startLine > bufSel->endLine) {
        swapInt(&(bufSel->startLine), &(bufSel->endLine));
    }

    /* Check if lines are already commented */
    Line* line = fc->head;
    moveToLine(bufSel->startLine, &line);

    char* text;
    char* singleLineComment = syntHighWords->singleLineComment;
    int lenSLComment = strlen(singleLineComment);
    bool areLinesCommented = true;

    for (int i = bufSel->startLine; i < bufSel->endLine + 1; i++){
        text = line->currLine.text;
        while(isspace(*text++));
        text--;
        if (*text == '\0') {
            line = line->next;
            continue;
        }
        if (memcmp(text, singleLineComment, lenSLComment) != 0){
            areLinesCommented = false;
            break;
        }
        line = line->next;
    }

    /* Add / remove comment */
    line = fc->head;
    moveToLine(bufSel->startLine, &line);

    for (int i = bufSel->startLine; i < bufSel->endLine + 1; i++) {
        fc->currLine = i;

        if (areLinesCommented) {
            int pos = 0;
            text = line->currLine.text;
            while(isspace(text[pos++]));
            pos--;
            if (text[pos] == '\0') {
                line = line->next;
                continue;
            }
            line->currLine.currPos = pos + lenSLComment;
            for (int c = 0; c < lenSLComment; c++){
                rmChar(fc, displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);
            }
        } else {
            if (line->currLine.text[0] == '\n') {
                line = line->next;
                continue;
            }
            line->currLine.currPos = 0;
            for(int c = 0; c < lenSLComment; addChar(fc, singleLineComment[c++], displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK));
        }

        line = line->next;
    }

    /* Reassign colors */
    assignColorsToText(fc, syntHighWords);

    /* Update undo stack, if required */
    if (updateStack) {
        *undoStack = addActionToStack(*undoStack, MULTILINE_COMMENT, USELESS, USELESS, bufSel->startLine, USELESS, bufSel->endLine, USELESS, ' ', NULL, NULL);
    }

    return;
}



UpdateMode processInputKey(int inputKey, int* quit, FileContent* fc, DisplayInfo* displayInfo, const char* filename, BufferSelection* bufSel, BufferCopyPaste* bufCpPst, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail, ActionNode** undoStack){

    UpdateMode updateMode = NONE;
    bool resetBufferSel = true;

    /* Reset colors if selecting some lines (because if selection changes we want colors to update too, and for color update in multiline comments we need info on whole text) */
    if (bufSel->isActive) {
        assignColorsToText(fc, syntHighWords);
    }

    /* Process navigation keys or key combos */
    switch (inputKey) {

        case ctrl('q'):
            *quit = 1;
            break;

        case KEY_LEFT:
            updateMode = mvCursorHorizontal(fc, LEFT, displayInfo, bufSel);
            break;

        case CTRL_KEY_LEFT:
            updateMode = mvCursorHorizontalFast(fc, LEFT, displayInfo, bufSel);
            break;

        case SHIFT_KEY_LEFT:
            updateMode = mvCursorHorizontalSelect(fc, LEFT, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case CTRL_SHIFT_KEY_LEFT:
            updateMode = mvCursorHorizontalFastSelect(fc, LEFT, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case KEY_RIGHT:
            updateMode = mvCursorHorizontal(fc, RIGHT, displayInfo, bufSel);
            break;

        case CTRL_KEY_RIGHT:
            updateMode = mvCursorHorizontalFast(fc, RIGHT, displayInfo, bufSel);
            break;

        case SHIFT_KEY_RIGHT:
            updateMode = mvCursorHorizontalSelect(fc, RIGHT, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case CTRL_SHIFT_KEY_RIGHT:
            updateMode = mvCursorHorizontalFastSelect(fc, RIGHT, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case KEY_UP:
            updateMode = mvCursorVertical(fc, UP, displayInfo, bufSel);
            break;

        case CTRL_KEY_UP:
            updateMode = mvCursorVerticalFast(fc, UP, displayInfo, bufSel);
            break;

        case SHIFT_KEY_UP:
            updateMode = mvCursorVerticalSelect(fc, UP, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case KEY_DOWN:
            updateMode = mvCursorVertical(fc, DOWN, displayInfo, bufSel);
            break;

        case CTRL_KEY_DOWN:
            updateMode = mvCursorVerticalFast(fc, DOWN, displayInfo, bufSel);
            break;

        case SHIFT_KEY_DOWN:
            updateMode = mvCursorVerticalSelect(fc, DOWN, displayInfo, bufSel);
            resetBufferSel = false;
            break;

        case KEY_BACKSPACE:
            updateMode = rmChar(fc, displayInfo, syntHighWords, undoStack, UPDATE_UNDO_STACK);
            break;

        case ctrl('m'):
            addNewLine(fc, syntHighWords, INDENT_LINE, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('s'):
            saveDocument(fc, filename, undoStack);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('l'):
            goToLine(fc);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('f'):
            findUserDefinedPattern(fc, displayInfo, syntHighWords, areMachineSpecsAvail);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('y'):
            syntaxHighlightingSwitch(fc, syntHighWords);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('e'):
            fc->editingMode = (fc->editingMode == NORMAL) ? INSERT : NORMAL;
            updateMode = FULL_SCREEN;
            break;

        case ctrl('c'):
            copyBufferSelection(fc, displayInfo, bufSel, bufCpPst, COPY_MODE, syntHighWords, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('x'):
            copyBufferSelection(fc, displayInfo, bufSel, bufCpPst, CUT_MODE, syntHighWords, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('v'):
            pasteBuffer(fc, displayInfo, bufCpPst, syntHighWords, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case CTRL_7:
            commentSelectedLines(fc, displayInfo, syntHighWords, bufSel, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('d'):
            deleteSingleLine(fc, undoStack, UPDATE_UNDO_STACK);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('p'):
            playSnake(displayInfo->areColorsAvail);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('z'):
            *undoStack = undoAction(*undoStack, fc, displayInfo, syntHighWords);
            updateMode = FULL_SCREEN;
            break;

        case KEY_F(4):
            move(0,0);
            clrtoeol();
            attron(COLOR_PAIR(ERR_COLOR_PAIR));
            printw("F4: basito");
            attroff(COLOR_PAIR(ERR_COLOR_PAIR));
            refresh();
            napms(PAUSE_BASITO);
            updateMode = FULL_SCREEN;
            break;

        case ctrl('h'):
            printHelp();
            updateMode = FULL_SCREEN;
            break;

        default:
            break;

    }

    /* Char insertion or addition */
    if (isprint(inputKey) && fc->editingMode == NORMAL) {
        updateMode = addChar(fc, inputKey, displayInfo, syntHighWords, undoStack, UPDATE_UNDO_STACK);
    }

    if (isprint(inputKey) && fc->editingMode == INSERT) {
        updateMode = insertChar(fc, inputKey, displayInfo, syntHighWords, undoStack);
    }

    /* Autocomplete for parentheses (and bring back cursor by 1 to stay in the middle of the parentheses). In insert mode, do not let autocomplete overwrite stuff. */
    char autoCompleteChars[]  = "([{\'\"";
    char complementaryChars[] = ")]}\'\"";

    for (int i = 0; i < (int)strlen(autoCompleteChars); i++) {
        if (inputKey != autoCompleteChars[i]) {
            continue;
        }
        updateMode = addChar(fc, complementaryChars[i], displayInfo, syntHighWords, undoStack, UPDATE_UNDO_STACK);
        Line* line = fc->head;
        moveToLine(fc->currLine, &line);
        line->currLine.currPos--;
    }

    /* Tabs */
    if (inputKey == '\t' && fc->editingMode == NORMAL) {
        for(int i = 0; i++ < TAB_LEN; updateMode = addChar(fc, ' ', displayInfo, syntHighWords, undoStack, UPDATE_UNDO_STACK));
    }

    if (inputKey == '\t' && fc->editingMode == INSERT) {
        for(int i = 0; i++ < TAB_LEN; updateMode = insertChar(fc, ' ', displayInfo, syntHighWords, undoStack));
    }

    /* End line selection, if required */
    if (resetBufferSel) {
        bufSel->isActive = false;
        assignColorsToText(fc, syntHighWords);
        updateMode = FULL_SCREEN;
    }

    /* Color line selection, if required */
    if (bufSel->isActive) {
        colorSelectedLines(fc, bufSel, displayInfo->areColorsAvail);
        updateMode = FULL_SCREEN;
    }

    return updateMode;
}