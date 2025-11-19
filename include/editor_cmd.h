#ifndef EDITOR_H
#define EDITOR_H


#include "data_structs.h"
#include "global_macros.h"


/* Define values and macros */
#define ctrl(key)               ((key) & 0x1f)      /* Detect (CTRL + key) in ncurses getch() function. */
#define CTRL_7                  31
#define CTRL_KEY_RIGHT          561
#define CTRL_KEY_LEFT           546
#define CTRL_KEY_UP             567
#define CTRL_KEY_DOWN           526
#define SHIFT_KEY_RIGHT         KEY_SRIGHT
#define SHIFT_KEY_LEFT          KEY_SLEFT
#define SHIFT_KEY_UP            KEY_SR
#define SHIFT_KEY_DOWN          KEY_SF
#define CTRL_SHIFT_KEY_RIGHT    562
#define CTRL_SHIFT_KEY_LEFT     547
#define RIGHT                   1
#define LEFT                   -1
#define DOWN                    1
#define UP                     -1

#define NOT_ALLOC_TEXT_AND_COL false
#define ALLOC_TEXT_AND_COL true

#define INDENT_LINE true
#define NOT_INDENT_LINE false

#define UPDATE_UNDO_STACK true
#define NOT_UPDATE_UNDO_STACK false

#define CUT_MODE true
#define COPY_MODE false

#define MULTILINE_COMMENT_ABSENT false
#define MULTILINE_COMMENT_ACTIVE true

#define STR_BUF_GOTO 256
#define STR_BUF_FIND 256

#define PAUSE_FOR_SAVE 1000                         /* 1 s */
#define SAVE_MSG "Saving file..."

#define PAUSE_FOR_GO_TO_LINE 2000                   /* 2 s */
#define GO_TO_LINE_MSG "Go to line: "
#define ERR_GO_TO_LINE_MSG "Error: the value inserted must be an integer bigger than 0 and lower than the number of lines in the document (the line of the document)"

#define MAX_NUM_PATTERNS_FIND 5000
#define PAUSE_FOR_FIND_PATTERN 1000                 /* 1 s */
#define FIND_PATTERN_MSG "Pattern to find: "
#define ERR_FIND_PATTERN_MSG "Warning: Pattern not found from here on"
#define CONTINUE_FIND_PATTERN_MSG "Pattern was found and cursor is currently at that line. To quit, press 'q'. Use 'g' to go to next occurrence. Use 'd' to go to previous occurence."

#define PAUSE_BASITO 2000

#define SYNT_HIGH_ERR_MSG "Error: file extension not recognized for code-related functions like syntax highlighting or comments"
#define PAUSE_SYNT_HIGH_ERR 1500


/* Function headers */
UpdateMode mvCursorHorizontal(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorHorizontalFast(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorHorizontalSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorHorizontalFastSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorVertical(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorVerticalFast(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode mvCursorVerticalSelect(FileContent* fc, int direction, DisplayInfo* displayInfo, BufferSelection* bufSel);
UpdateMode rmChar(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack);
Line* addNewEmptyLine(Line* head, int currLineNum, bool allocTextAndCol);
void addNewLine(FileContent* fc, SyntaxHighlightingWords* syntHighWords, bool indentLine, ActionNode** undoStack, bool updateStack);
void saveDocument(FileContent* fc, const char* filename, ActionNode** undoStack);
void goToLine(FileContent* fc);
int findPattern(FileContent* fc, char* pattern, int startRow, int startCol, int* foundRowCol);
void findUserDefinedPattern(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail);
void printHelpCmd(int lineNumber,char* cmd, char* function);
void printHelp();
UpdateMode addChar(FileContent* fc, char c, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack);
UpdateMode insertChar(FileContent* fc, char c, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack);
void copyBufferSelection(FileContent* fc, DisplayInfo* displayInfo, BufferSelection* bufSel, BufferCopyPaste* bufCpPst, bool rmSel, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack);
void pasteBuffer(FileContent* fc, DisplayInfo* displayInfo, BufferCopyPaste* bufCpPst, SyntaxHighlightingWords* syntHighWords, ActionNode** undoStack, bool updateStack);
void syntaxHighlightingSwitch(FileContent* fc, SyntaxHighlightingWords* syntHighWords);
void deleteSingleLine(FileContent* fc, ActionNode** undoStack, bool updateStack);
void commentSelectedLines(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, BufferSelection* bufSel, ActionNode** undoStack, bool updateStack);
UpdateMode processInputKey(int inputKey, int* quit, FileContent* fc, DisplayInfo* displayInfo, const char* filename, BufferSelection* bufSel, BufferCopyPaste* bufCpPst, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail, ActionNode** undoStack);


#endif