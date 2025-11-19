#ifndef DATA_STRUCTS_H
#define DATA_STRUCTS_H


#include <stdbool.h>


/*********************************************************************************************
***                                                                                         **
***     Data structures used for bed. A brief explanation is given for each structure       **
***                                                                                         **
**********************************************************************************************/


/* CpuCycleInfo: stores information about the CPU clock cycles */
typedef struct {
    unsigned long long lastTotalUser;
    unsigned long long lastTotalUserLow;
    unsigned long long lastTotalSys;
    unsigned long long lastTotalIdle;
} CpuCycleInfo;


/* EditingMode: decides how document has to be edited (e.g. overwrite char, add char, in future maybe multiline, etc...) */
typedef enum {
    NORMAL,
    INSERT
} EditingMode;


/* UpdateMode: regulates refresh of screen content. Useful to avoid flickering while moving cursor fast */
typedef enum {
    NONE,
    ROW_ONLY,
    FULL_SCREEN
} UpdateMode;


/* SyntaxHighlightingWords: Keywords and symbols for syntax highlighting */
typedef struct {
    bool isAvailable;
    bool isActive;
    char** external;
    char** types;
    char** keywords;
    char** stdFunctions;
    char* mathSymbols;
    char* otherSymbols;
    char* stringDelimiters;
    char* singleLineComment;
    char* multiLineComment;
} SyntaxHighlightingWords;


/* DisplayInfo: info required to print text on screen, e.g. terminal width/height, start/final row of the document to display, cursor position, ... */
typedef struct {
    int startRow;
    int nlines;
    int numTermRows;
    int startCol;
    int ncols;
    int numTermCols;
    int xCursor;
    int yCursor;
    UpdateMode updateMode;
    int usedRam;
    int usedCpu;
    bool areColorsAvail;
} DisplayInfo;


/* BufferSelection: used to track selection of some text by user (which can then be copied/cut and pasted) */
typedef struct {
    bool isActive;
    int startLine;
    int startPos;
    int endLine;
    int endPos;
} BufferSelection;


/* BufferCopyPaste: contains the text that has been cut/copied by the user (like clipboard) */
typedef struct {
    char* buf;
    int len;
    int chunks;
} BufferCopyPaste;


/* Here are reported the structures used to load the text in memory.

   The text in bed is organized as follows:

   -> Each line of the document is stored as a node of a doubly linked list (Line struct).

   -> The content of the line (LineText struct) is organized as follows:
        # The text is a dynamically allocated array of chars (text)
        # The color for each word given by syntax highlighting is stored in an integer 8 array (colPairText)
        # (len) tracks the text length
        # Initially, the text array has length (CHUNK_LEN * LineText.chunks, with LineText.chunks = 1). When the condition (len > CHUNK_LEN * LineText.chunks), (chunks) is incremented by 1 and the (text) array is extended.
        # The current position in the line is tracked by (currPos)  
   
   -> The whole file (FileContent struct) contains global info like number of lines, head of the linked list, current line and editing mode.
*/

typedef struct {
    char* text;
    unsigned char* colPairText;
    int len;
    int chunks;
    int currPos;
} LineText;


typedef struct Line {
    LineText currLine;
    struct Line* prev;
    struct Line* next;
} Line;


typedef struct {
    Line* head;
    int numLines;
    int currLine;
    EditingMode editingMode;
} FileContent;


/* Here are reported the structures used to implement the UNDO command:

   -> ActionType: type of action chosen by the user (add character, cut, paste, ...)
   -> Action: structure recording the type of action taken and the lines of the document involved

*/

typedef enum {
    ADD_CHAR,
    // INSERT_CHAR,             Insert is remove + add
    REMOVE_CHAR,
    DELETE_LINE,
    CUT,
    PASTE,
    MULTILINE_COMMENT
} ActionType;

typedef struct {
    ActionType type;
    int l;
    int col;
    int sl;
    int sc;
    int el;
    int ec;
    char c;
    Line* line;
    char* buf;
} Action;

typedef struct ActionNode {
    Action action;
    struct ActionNode* next;
} ActionNode;


#endif
