#include <stdlib.h>
#include <string.h>
#include <ncurses.h>
#include "undo.h"
#include "editor_cmd.h"


static inline void moveToLine(int targetLine, Line** headOfLineList){
    /* Function to traverse the list of nodes until targetLine is reached */
    for(int i = 0; i++ < targetLine; *headOfLineList = (*headOfLineList)->next);
}



ActionNode* popActionFromStack(ActionNode* head){
    /* Free the last ActionNode element from the stack of actions */

    /* Case 1: Empty stack */
    if (head == NULL) {
        return NULL;
    }

    ActionNode* lastNode;
    ActionNode* lastNodePrev;

    /* Case 2: Only 1 node left. In this case, you free the head and return NULL */
    if (head->next == NULL) {
        lastNode = head;
        head = NULL;
        goto freeLastNode;
    }

    /* Case 3: More than 1 node. In this case, you travel to the last node and free it */
    lastNodePrev = head;
    lastNode = head->next;

    while(lastNode->next != NULL) {
        lastNodePrev = lastNode;
        lastNode = lastNode->next;
    }

    lastNodePrev->next = NULL;

    /* Free the last node and return the head */
freeLastNode:
    if (lastNode->action.buf) {
        free(lastNode->action.buf);
    }

    if (!(lastNode->action.line)) {
        free(lastNode);
        return head;
    }

    if (lastNode->action.line->currLine.text) {
        free(lastNode->action.line->currLine.text);
    }
    if (lastNode->action.line->currLine.colPairText) {
        free(lastNode->action.line->currLine.colPairText);
    }
    if (lastNode->action.line) {
        free(lastNode->action.line);
    }
    free(lastNode);

    return head;
}



ActionNode* addActionToStack(ActionNode* head,
                             ActionType type,
                             int l,
                             int col,
                             int sl,
                             int sc,
                             int el,
                             int ec,
                             char c,
                             Line* line,
                             char* buf){
    /* Add an ActionNode element to the stack of actions */

    ActionNode* lastNode = head;

    if (head != NULL) {
        while(lastNode->next != NULL){
            lastNode = lastNode->next;
        }
    }

    ActionNode* newNode = (ActionNode*) malloc(sizeof(ActionNode));

    newNode->action.type = type;
    newNode->action.l = l;
    newNode->action.col = col;
    newNode->action.sl = sl;
    newNode->action.sc = sc;
    newNode->action.el = el;
    newNode->action.ec = ec;
    newNode->action.c = c;

    if (buf != NULL) {
        int len = strlen(buf) + 1;
        newNode->action.buf = (char*) malloc( len * sizeof(char) );
        strncpy(newNode->action.buf, buf, len);
    } else {
        newNode->action.buf = NULL;
    }

    if (line == NULL) {
        newNode->action.line = NULL;
    } else {
        newNode->action.line = (Line*) malloc(sizeof(Line));
        newNode->action.line->currLine.chunks = line->currLine.chunks;
        newNode->action.line->currLine.len = line->currLine.len;
        newNode->action.line->currLine.text = (char*) malloc( line->currLine.len * sizeof(char) );
        strncpy(newNode->action.line->currLine.text, line->currLine.text, line->currLine.len);
    }

    newNode->next = NULL;

    if (head == NULL) {
        head = newNode;
    } else {
        lastNode->next = newNode;
    }

    return head;
}



void undoAddChar(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Invert the addChar() action */

    Line* line = fc->head;
    moveToLine(a.l, &line);

    fc->currLine = a.l;
    if (a.c == '\n') {
        line->currLine.currPos = 0;
    } else {
        line->currLine.currPos = a.col + 1;
    }

    rmChar(fc, displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);

    return;
}



void undoRmChar(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Invert the rmChar() action */

    Line* line = fc->head;
    moveToLine(a.l, &line);

    fc->currLine = a.l;
    line->currLine.currPos = a.col;

    if (a.c != '\n') {
        addChar(fc, a.c, displayInfo, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);
    } else {
        addNewLine(fc, syntHighWords, INDENT_LINE, NULL, NOT_UPDATE_UNDO_STACK);
    }

    return;
}



void undoDeleteLine(Action a, FileContent* fc){
    /* Invert the deleteSingleLine() action */

    /* Copy line */
    Line* newLine = malloc(sizeof(Line));

    newLine->currLine.chunks = a.line->currLine.chunks;
    newLine->currLine.len = a.line->currLine.len;
    newLine->currLine.currPos = 0;

    newLine->currLine.text = (char*) malloc(newLine->currLine.chunks * CHUNK_LEN * sizeof(char));
    newLine->currLine.colPairText = (unsigned char*) malloc(newLine->currLine.chunks * CHUNK_LEN * sizeof(unsigned char));

    strncpy(newLine->currLine.text, a.line->currLine.text, newLine->currLine.len);


    /* Insert newline in correct position in the file */
    if (a.l == -1) {
        Line* nextLine = fc->head;
        fc->head = newLine;
        newLine->next = nextLine;
        nextLine->prev = newLine;
        fc->numLines++;
        return;
    }

    Line* prevLine = fc->head;
    moveToLine(a.l, &prevLine);

    Line* nextLine = prevLine->next;
    newLine->next = nextLine;
    newLine->prev = prevLine;
    prevLine->next = newLine;
    if (nextLine != NULL) {
        nextLine->prev = newLine;
    }

    fc->numLines++;
    return;
}



void undoCut(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Invert the copyBufferSelection() action with rmSel = true (i.e. cutting text) */

    BufferCopyPaste bufCpPstTmp;
    bufCpPstTmp.len = strlen(a.buf) + 1;
    bufCpPstTmp.buf = (char*) malloc(bufCpPstTmp.len * sizeof(char));
    strncpy(bufCpPstTmp.buf, a.buf, bufCpPstTmp.len);
    bufCpPstTmp.buf[bufCpPstTmp.len - 1] = '\0';

    fc->currLine = a.sl;
    Line* initLine = fc->head;
    moveToLine(fc->currLine, &initLine);
    initLine->currLine.currPos = a.sc;

    pasteBuffer(fc, displayInfo, &bufCpPstTmp, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);

    free(bufCpPstTmp.buf);
    return;
}



void undoPaste(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Invert the pasteBuffer() action */

    BufferSelection bufSelTmp;
    bufSelTmp.isActive = true;
    bufSelTmp.startLine = a.sl;
    bufSelTmp.startPos = a.sc;
    bufSelTmp.endLine = a.el;
    bufSelTmp.endPos = a.ec;

    BufferCopyPaste bufCpPstTmp = {0};
    bufCpPstTmp.buf = (char*) malloc(CHUNK_LEN * sizeof(char));

    copyBufferSelection(fc, displayInfo, &bufSelTmp, &bufCpPstTmp, CUT_MODE, syntHighWords, NULL, NOT_UPDATE_UNDO_STACK);

    free(bufCpPstTmp.buf);
    return;
}



void undoMultilineComment(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Invert the commentSelectedLines() action */

    BufferSelection bufSelTmp;
    bufSelTmp.isActive = true;
    bufSelTmp.startLine = a.sl;
    bufSelTmp.endLine = a.el;

    commentSelectedLines(fc, displayInfo, syntHighWords, &bufSelTmp, NULL, NOT_UPDATE_UNDO_STACK);

    return;
}



ActionNode* undoAction(ActionNode* undoStack, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords){
    /* Do the following operations:
       1. Invert the Action described in the last ActionNode of the ActionStack
       2. Pop the processed action from the stack
    */

    if (undoStack == NULL) {
        return undoStack;
    }

    ActionNode* lastAction = undoStack;
    while(lastAction->next != NULL) {
        lastAction = lastAction->next;
    }

    /* Invert action */
    switch (lastAction->action.type) {
        case ADD_CHAR:
            undoAddChar(lastAction->action, fc, displayInfo, syntHighWords);
            break;

        case REMOVE_CHAR:
            undoRmChar(lastAction->action, fc, displayInfo, syntHighWords);
            break;

        case DELETE_LINE:
            undoDeleteLine(lastAction->action, fc);
            break;

        case CUT:
            undoCut(lastAction->action, fc, displayInfo, syntHighWords);
            break;

        case PASTE:
            undoPaste(lastAction->action, fc, displayInfo, syntHighWords);
            break;

        case MULTILINE_COMMENT:
            undoMultilineComment(lastAction->action, fc, displayInfo,syntHighWords);
            break;

        default:
            break;
    }

    /* Remove action */
    undoStack = popActionFromStack(undoStack);

    return undoStack;
}



void freeStack(ActionNode* undoStack){
    /* Free the whole ActionStack */

    while(undoStack != NULL) {
        undoStack = popActionFromStack(undoStack);
    }

    return;

}