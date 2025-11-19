#include <stdlib.h>
#include <unistd.h>
#include <ncurses.h>
#include "init.h"


static inline void moveToLine(int targetLine, Line** headOfLineList){
    /* Function to traverse the list of nodes until targetLine is reached */
    for(int i = 0; i++ < targetLine; *headOfLineList = (*headOfLineList)->next );
    return;
}



bool initTermAndNcurses(){
    /* Function to define the terminal settings and to initialize ncurses colors */

    /* ncurses settings */
    noecho();                                       /* Do not print the user's input characters on terminal automatically */
    nonl();                                         /* Disable options related to newline */
    raw();                                          /* Get user's input in raw mode (e.g. CTRL+C does not return SIGINT but returns CTRL+C, which can be used as editor's shortcut) */
    keypad(stdscr, true);                           /* Enables recognition of terminal's function keys (e.g. KEY_LEFT) */
    timeout(REFRESH_RAM_CPU_INTERVAL * SEC);        /* Wait up to the given amount of milliseconds for user's input. After that, getch() returns ERR (useful to update CPU and RAM usage) */

    /* Check for colors availability */
    bool areColorsAvailable = true;

    if (use_default_colors() == ERR) {
        areColorsAvailable = false;
    };

    if (!has_colors()) {
        areColorsAvailable = false;
    }

    if (start_color() != OK) {
        areColorsAvailable = false;
    }

    return areColorsAvailable;
}



DisplayInfo initDisplayInfo(bool areColorsAvailable){
    /* Function to initialize a displayInfo variable */

    DisplayInfo displayInfo = {0};

    getmaxyx(stdscr, displayInfo.numTermRows, displayInfo.numTermCols);
    displayInfo.numTermCols -= PRINT_NUM_LINE_COLS;
    displayInfo.numTermRows -= NUM_HEADER_LINES;

    displayInfo.areColorsAvail = areColorsAvailable;
    displayInfo.updateMode = FULL_SCREEN;

    return displayInfo;
}



FILE* openFile(int argc, char** argv, int* accessMode){
    /* Function to open file correctly, checking errors in argv. If file esists, it is opened in read mode. Otherwise, file is created via write mode. */

    FILE* fileToEdit;

    if (argc == 1) {
        endwin();
        fprintf(stderr, "Error: no file was supplied.\nPlease supply one file to the editor.\n");
        exit(ERR_MISSING_ARGV);
    }

    if (argc > 2) {
        endwin();
        fprintf(stderr, "Error: too many command line arguments were supplied.\nPlease supply only one file to the editor.\n");
        exit(ERR_TOO_MANY_ARGV);
    }

    if (access(argv[1], F_OK) == 0) {
        fileToEdit = fopen(argv[1], "r");
        *accessMode = READ_MODE;
    } else {
        fileToEdit = fopen(argv[1], "w");
        *accessMode = WRITE_MODE;
    }

    return fileToEdit;
}



FileContent initFileContent(FILE* fp, int accessMode) {
    /* Function to initialize the file content. If the file already exists (READ_MODE), the number of lines is counted for faster allocation in readFileContent() function */

    FileContent fc;

    fc.editingMode = NORMAL;
    fc.currLine = 0;
    fc.numLines = 1;

    if (accessMode == READ_MODE) {
        long unsigned int len = 0;
        int newLen;
        char* buffer;
        while((newLen = getline(&(buffer), &len, fp)) != -1) {
            len = newLen;
            fc.numLines++;
        }

        free(buffer);               /* malloc hidden in getline() function */
    }

    fc.head = (Line*) malloc(sizeof(Line));
    fc.head->currLine.chunks = 1;
    fc.head->currLine.len = 0;
    fc.head->currLine.currPos = 0;
    fc.head->currLine.text = NULL;
    fc.head->currLine.colPairText = NULL;
    fc.head->prev = NULL;
    fc.head->next = NULL;

    return fc;
}



void extendLineText(Line* line){
    /* Function to increase length of text and color arrays. This is triggered elsewhere whenever maximum length (according to current chunks) is reached. */

    line->currLine.chunks++;

    char* tmpText = (char*) realloc(line->currLine.text, line->currLine.chunks * CHUNK_LEN * sizeof(char));
    uint8_t* tmpCol = (uint8_t*) realloc(line->currLine.colPairText, line->currLine.chunks * CHUNK_LEN * sizeof(uint8_t));

    if (!tmpText || !tmpCol) {
        endwin();
        fprintf(stderr, "Error: could not reallocate memory correctly.\n");
        exit(ERR_REALLOC);
    }

    line->currLine.text = tmpText;
    line->currLine.colPairText = tmpCol;
    tmpText = NULL;
    tmpCol = NULL;

    return;
}



void readFileContent(FileContent* fc, FILE* fp, int accessMode){
    /* Function to load in memory the content of the supplied file. */

    /* Alloc all the nodes at the beginning */
    Line* line = fc->head;

    /* Allocate all the lines before reading text. The function addNewEmptyLine() defined in editor_cmd.h is not used because allocation would scale like N^2, where N is the number of lines (that function contains another for loop on lines). */
    for(int l = 0; l < fc->numLines-1; l++) {
        Line* newLine = (Line*) malloc(sizeof(Line));
        if (!newLine){
            endwin();
            fprintf(stderr, "Error: could not allocate newLine pointer with malloc() in addNewEmptyLine() function.\n");
            exit(ERR_MALLOC);
        }
        newLine->currLine.chunks = 1;
        newLine->currLine.len = 0;
        newLine->currLine.currPos = 0;
        newLine->currLine.text = NULL;
        newLine->currLine.colPairText = NULL;
        newLine->prev = line;
        line->next = newLine;
        newLine->next = NULL;

        line = line->next;
    }

    /* Read file content */
    long unsigned int lineLen = 0;
    line = fc->head;

    if (accessMode == READ_MODE) {
        while((line->currLine.len = getline(&(line->currLine.text), &lineLen, fp)) != -1) {

            /* Reset lineLen for next getline */
            lineLen = 0;

            /* Count tabs */
            int numTabs = 0;
            for(int i = 0; i < line->currLine.len; i++){
                if (line->currLine.text[i] == '\t') numTabs++;
            }

            /* Find correct length and allocate memory (add newline if absent, this is useful to simplify all other functionalities) */
            bool newLineTerminated = (line->currLine.text[line->currLine.len-1] == '\n') ? true : false;

            int oldLen = line->currLine.len;
            line->currLine.len = line->currLine.len + (TAB_LEN-1)*numTabs + 1;      /* +1 to account for missing \0 */
            if (!newLineTerminated){
                line->currLine.len++;                                               /* +1 to account for missing \n */
            }
            line->currLine.chunks = 1 + line->currLine.len / CHUNK_LEN;

            char* lineNoTabs = (char*) malloc(line->currLine.chunks * CHUNK_LEN * sizeof(char));
            if (!lineNoTabs) {
                endwin();
                fprintf(stderr, "Error: could not initialize variable lineNoTabs in function readFileContent().");
                exit(ERR_MALLOC);
            }

            /* Replace tabs with spaces */
            int pos = 0;
            for (int i = 0; i < oldLen; i++){
                if (line->currLine.text[i] != '\t'){
                    lineNoTabs[pos] = line->currLine.text[i];
                    pos++;
                } else {
                    for(int j = 0; j < TAB_LEN; j++){
                        lineNoTabs[pos+j] = ' ';
                    }
                    pos += TAB_LEN;
                }
            }

            char* lineWithTabs = line->currLine.text;
            line->currLine.text = lineNoTabs;
            free(lineWithTabs);

            /* Add \0 to terminate line (not included in getline() return value) */
            if (!newLineTerminated) line->currLine.text[line->currLine.len - 2] = '\n';
            line->currLine.text[line->currLine.len - 1] = '\0';

            /* Assign colors */
            line->currLine.colPairText = (uint8_t*) malloc(line->currLine.chunks * CHUNK_LEN * sizeof(uint8_t));
            if (!(line->currLine.colPairText)) {
                endwin();
                fprintf(stderr, "Error: could not allocate memory correctly in readFileContent() function, color section.\n");
                exit(ERR_MALLOC);
            }
            for(int i = 0; i < line->currLine.len; i++) {
                line->currLine.colPairText[i] = DEFAULT_COLOR_PAIR;
            }

            /* Go to next line */
            line = line->next;
        }
    }

    bool isFileEmpty = (fc->numLines > 1) ? false : true;

    /* If file imported is not empty, remove last line (because while is called also in case of getline returns -1, text is allocated but that line is invalid) */
    if (!isFileEmpty) {
        Line* nodeToRemove = line;
        line = line->prev;
        line->next = NULL;
        free(nodeToRemove->currLine.text);
        free(nodeToRemove);
        fc->numLines--;
    }

    /* If document exists but is empty, a first iteration of the while() happens, hence we have to reset the quantities changed by getline() */
    if (accessMode == READ_MODE && isFileEmpty) {
        line->currLine.len = 0;
        free(line->currLine.text);
    }

    if (accessMode == WRITE_MODE || isFileEmpty) {

        fc->head->currLine.text = (char*) malloc(fc->head->currLine.chunks * CHUNK_LEN * sizeof(char));
        fc->head->currLine.colPairText = (uint8_t*) malloc(fc->head->currLine.chunks * CHUNK_LEN * sizeof(uint8_t));
        if (!(fc->head->currLine.text) || !(fc->head->currLine.colPairText)){
            endwin();
            fprintf(stderr, "Error: could not allocate text or colPairText pointer with malloc() in readFileContent() function, WRITE_MODE scenario.\n");
            exit(ERR_MALLOC);
        }
        line->currLine.text[line->currLine.len] = '\n';
        line->currLine.colPairText[line->currLine.len++] = DEFAULT_COLOR_PAIR;
        line->currLine.text[line->currLine.len] = '\0';
        line->currLine.colPairText[line->currLine.len++] = DEFAULT_COLOR_PAIR;
    }

    return;
}
