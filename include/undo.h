#ifndef UNDO_H
#define UNDO_H


#include "global_macros.h"
#include "data_structs.h"


#define USELESS -1


/* Add / Remove action from stack */
ActionNode* addActionToStack(ActionNode* head, ActionType type, int l, int col, int sl, int sc, int el, int ec, char c, Line* line, char* buf);
ActionNode* popActionFromStack(ActionNode* head);
/* Process undo operation */
void undoAddChar(Action action, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
void undoRmChar(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
void undoDeleteLine(Action a, FileContent* fc);
void undoCut(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
void undoPaste(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
void undoMultilineComment(Action a, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
ActionNode* undoAction(ActionNode* undoStack, FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords);
/* Free memory */
void freeStack(ActionNode* undoStack);


#endif
