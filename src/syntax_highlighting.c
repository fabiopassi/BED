#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <ncurses.h>
#include "syntax_highlighting.h"


static inline void moveToLine(int targetLine, Line** headOfLineList){
    /* Function to traverse the list of nodes until targetLine is reached */
    for(int i = 0; i++ < targetLine; *headOfLineList = (*headOfLineList)->next );
}



void defineColorPairs(){
    /* Function to define color pairs.
       NOTE: -1 corresponds to default foreground/background when using ncurses use_default_colors() */

    init_color(COLOR_TAB, 300, 300, 10);                                                    /* Pale yellow color for tabs */
    init_color(COLOR_EXTERNAL, 900, 0, 0);                                                  /* Red color for external content words */
    init_color(COLOR_TYPES, 0, 0, 900);                                                     /* Blue color for types */
    init_color(COLOR_KEYWORDS, 50, 666, 50);                                                /* Green color for keywords */
    init_color(COLOR_STD_FUNCTIONS, 900, 300, 800);                                         /* Violet color for standard library functions */
    init_color(COLOR_MATH_SYM, 550, 550, 850);                                              /* Light blue color for math symbols */
    init_color(COLOR_OTHER_SYM, 900, 900, 0);                                               /* Yellow color for other symbols */
    init_color(COLOR_COMMENTS, 100, 400, 100);                                              /* Dark green color for comments */
    init_color(COLOR_STRING, 850, 500, 0);                                                  /* Orange color for strings */
    init_color(COLOR_COPY_PASTE_BUFFER, 700, 700, 700);                                     /* Whiteish color for copy paste buffer */
    init_color(COLOR_UPPER_WORDS, 600, 0, 600);                                             /* Violet color for all upper words */
    init_color(COLOR_RAM, 50, 666, 50);                                                     /* Green for RAM percentage */
    init_color(COLOR_CPU, 50, 50, 666);                                                     /* Blue for CPU percentage */

    init_pair(SAVE_COLOR_PAIR, COLOR_WHITE, COLOR_GREEN);                                   /* Print style for save document log message */
    init_pair(HELP_COLOR_PAIR, COLOR_BLACK, COLOR_WHITE);                                   /* Print style for showing keys in the help */
    init_pair(NUM_LINE_COLOR_PAIR, COLOR_BLACK, COLOR_WHITE);                               /* Print style for printing line numbers */
    init_pair(GOTO_LINE_COLOR_PAIR, COLOR_WHITE, COLOR_BLUE);                               /* Print style for going to a specific line option */
    init_pair(ERR_COLOR_PAIR, COLOR_WHITE, COLOR_RED);                                      /* Print style for errors */
    init_pair(FIND_PATTERN_COLOR_PAIR, COLOR_BLACK, COLOR_CYAN);                            /* Print style for find pattern option */
    init_pair(TAB_COLOR_PAIR, COLOR_BLACK, COLOR_TAB);                                      /* Print style for tabs or initial spaces */
    init_pair(EXTERNAL_COLOR_PAIR, COLOR_EXTERNAL, -1);                                     /* Print style for external content words */
    init_pair(TYPES_COLOR_PAIR, COLOR_TYPES, -1);                                           /* Print style for types */
    init_pair(KEYWORDS_COLOR_PAIR, COLOR_KEYWORDS, -1);                                     /* Print style for keywords */
    init_pair(STD_FUNCTIONS_COLOR_PAIR, COLOR_STD_FUNCTIONS, -1);                           /* Print style for standard library functions */
    init_pair(MATH_SYM_COLOR_PAIR, COLOR_MATH_SYM, -1);                                     /* Print style for math symbols */
    init_pair(OTHER_SYM_COLOR_PAIR, COLOR_OTHER_SYM, -1);                                   /* Print style for other symbols */
    init_pair(COMMENT_COLOR_PAIR, COLOR_COMMENTS, -1);                                      /* Print style for comments */
    init_pair(STRING_COLOR_PAIR, COLOR_STRING, -1);                                         /* Print style for strings */
    init_pair(CP_PST_BUF_COL_PAIR, COLOR_BLACK, COLOR_COPY_PASTE_BUFFER);                   /* Print style for copy paste buffer */
    init_pair(RED_BKG_COLOR_PAIR, COLOR_WHITE, COLOR_RED);                                  /* Red background */
    init_pair(GREEN_BKG_COLOR_PAIR, COLOR_WHITE, COLOR_GREEN);                              /* Green background */
    init_pair(ALL_UPPER_WORDS_COLOR_PAIR, COLOR_UPPER_WORDS, -1);                           /* Print style for all upper words */
    init_pair(RAM_COLOR_PAIR, COLOR_RAM, -1);                                               /* Print style for RAM percentage */
    init_pair(CPU_COLOR_PAIR, COLOR_CPU, -1);                                               /* Print style for CPU percentage */

    return;
}



bool selectSyntHighFile(char* filename, char* syntHighWordsFile){
    /* Function to select the proper file for syntax highlighting (syntHighWordsFile) based on the extension of the user input file (filename).
       If file extension is recognized (i.e. a compatible syntax highlighting file is available), this function returns true. Otherwise, false. */

    /* Define the default path to the files containing words for syntax highlighting (i.e. the folder SYNT_HIGH_TEMPLATE_NAME located in the user's home) */
    char* homePath = getenv("HOME");

    char* syntHighTemplatePathname = (char*) malloc(BUFSIZE * sizeof(char));
    if (!syntHighTemplatePathname) {
        endwin();
        fprintf(stderr, "Error: could not allocate via malloc() the variable syntHighTemplateFilename in function selectSyntHighFile()\n");
        exit(ERR_MALLOC);
    }

    int numCharsCopy = min(strlen(homePath)+1, BUFSIZE-1-strlen(SYNT_HIGH_TEMPLATE_NAME));
    strncpy(syntHighTemplatePathname, homePath, numCharsCopy);
    strncat(syntHighTemplatePathname, SYNT_HIGH_TEMPLATE_NAME, strlen(SYNT_HIGH_TEMPLATE_NAME)+1);

    /* Define file extensions for which there is a syntax highlighting words file */
    char* recognizedExtensions[] = {".c", ".h", ".cpp", ".py", ".sh", ".go", ".zig", ".rs", NULL};
    int numExtensions;
    for(numExtensions = 0; recognizedExtensions[numExtensions] != NULL; numExtensions++);

    int lenFilename = strlen(filename);

    /* Guess syntax highlighting words file from file extension */
    for(int i = 0; i < numExtensions; i++) {

        int lenExtension = strlen(recognizedExtensions[i]);
        if (strncmp(filename + lenFilename - lenExtension, recognizedExtensions[i], lenExtension) == 0) {
            i = (i == 1) ? i-1 : i;                                                                                 /* For .h files we use the syntax highlighting of .c */
            if (strlen(syntHighTemplatePathname) + lenExtension > BUFSIZE) {
                fprintf(stderr, "WARNING: syntax highlighting disactivated for problems with buffer size in file path definition in function selectSyntHighFile()");
                refresh();
                napms(2000);
                free(syntHighTemplatePathname);
                return false;
            }
            strncpy(syntHighWordsFile, syntHighTemplatePathname, strlen(syntHighTemplatePathname)+1);
            strncat(syntHighWordsFile, recognizedExtensions[i]+1, lenExtension-1);                                  /* +1 in the pointer to skip the point in the extension. We only need suffix */
            syntHighWordsFile[strlen(syntHighTemplatePathname) + lenExtension - 1] = '\0';

            free(syntHighTemplatePathname);
            return true;
        }
    }

    free(syntHighTemplatePathname);
    return false;
}



bool readKeyword(FILE* fp, char* keyword){
    /* Function to read the first word on each row of the file with syntax highlighting words. Returns true is EOF is read, false otherwise. */

    char c;
    int len = 0;
    while( isspace(c = fgetc(fp)) );

    do {
        if (c == EOF) {
            return true;
        }
        keyword[len++] = c;
    } while( !isspace(c = fgetc(fp)) && len < SMALL_BUFSIZE-1 );

    keyword[len] = '\0'; 
    return false;
}



bool importArrStrings(FILE* fp, char*** arrOfStrings){
    /* Function to store a sequence of strings taken from a row of syntax highlighting words file into the proper array of strings in syntaxHighlightingWords variable.
       Returns true is EOF is read, false otherwise */

    int numChunks = 1;
    int lenChunk = 10;
    int len = 0;

    *arrOfStrings = (char**) malloc(numChunks * lenChunk * sizeof(char*));
    if (!(*arrOfStrings)) {
        endwin();
        fprintf(stderr, "Error: could not allocate *arrOfStrings pointer with malloc() in importArrStrings() function.\n");
        exit(ERR_MALLOC);
    }

    char c;
    char word[SMALL_BUFSIZE];
    int lenWord = 0;

    bool stop = false;
    while (true) {

        c = fgetc(fp);

        if (isprint(c) && lenWord < SMALL_BUFSIZE - 1 && !isspace(c)) {
            word[lenWord++] = c;
        }

        if ( (isspace(c) || c == '\n' || c == EOF) && lenWord > 0) {
            /* Allocate string in arrOfStrings */
            (*arrOfStrings)[len] = (char*) malloc( (lenWord+1) * sizeof(char));
            if (!(*arrOfStrings)[len]){
                endwin();
                fprintf(stderr, "Error: could not allocate (*arrOfStrings)[len] pointer with malloc() in importArrStrings() function.\n");
                exit(ERR_MALLOC);
            }
            /* Copy word */
            strncpy((*arrOfStrings)[len], word, lenWord);
            (*arrOfStrings)[len][lenWord] = '\0';
            /* Update length of arr of strings and check for realloc of array of strings */
            len++;
            if (len < (numChunks*lenChunk - 1)) {
                numChunks++;
                char** tmp = (char**) realloc(*arrOfStrings, numChunks * lenChunk * sizeof(char*));
                if (!tmp) {
                    endwin();
                    fprintf(stderr, "Error: could not allocate arrOfStrings pointer with malloc() in importArrStrings() function.\n");
                    exit(ERR_REALLOC);
                }
                *arrOfStrings = tmp;
            }
            /* Reset word */
            lenWord = 0;
        }

        if (c == EOF) {
            stop = true;
            break;
        }

        if (c == '\n'){
            break;
        }

    }

    /* Terminate the array of strings with NULL */
    (*arrOfStrings)[len] = NULL;

    return stop;
}



bool importString(FILE* fp, char** string){
    /* Function to store a string taken from a row of syntax highlighting words file into the proper string field in syntaxHighlightingWords variable.
       Returns true is EOF is read, false otherwise */

    char symbolsString[SMALL_BUFSIZE];
    int len = 0;

    bool stop = false;
    char c;
    while((c = fgetc(fp)) != '\n'){

        if (c == EOF) {
            stop = true;
            break;
        }

        if (isprint(c) && len < SMALL_BUFSIZE - 1){
            symbolsString[len++] = c;
        }

    }

    if (len != 0) {
        *string = (char*) malloc((len+1) * sizeof(char));
        if (!(*string)) {
            endwin();
            fprintf(stderr, "Could not allocate *string variable with malloc() in importString() function.");
            exit(ERR_MALLOC);
        }
        strncpy(*string, symbolsString, len);
        (*string)[len] = '\0';
    } else {
        *string = NULL;
    }

    return stop;
}



void initSyntaxHighlighting(char* filename, SyntaxHighlightingWords* syntHighWords, bool areColorsAvailable){

    if (!areColorsAvailable){
        syntHighWords->isAvailable = false;
        return;
    }

    char* syntHighWordsFile = (char*) malloc(BUFSIZE * sizeof(char));

    /* Initially, syntax highlighting is not active (better when opening long files) but can be activated by user */
    syntHighWords->isAvailable = true;
    syntHighWords->isActive = false;

    /* Select proper syntax highlighting words/symbols file based on file extension */
    bool fileFound = selectSyntHighFile(filename, syntHighWordsFile);

    /* If the file extension cannot be recognized, block syntax highlighting activation */
    if (!fileFound) {
        syntHighWords->isAvailable = false;
        free(syntHighWordsFile);
        return;
    }

    /* Import words/symbols from the selected file */
    FILE* fp = fopen(syntHighWordsFile, "r");
    if (fp == NULL) {
        endwin();
        fprintf(stderr, "Syntax highlighting words file not found at path %s\n", syntHighWordsFile);
        exit(ERR_FILE_NOT_FOUND);
    }
    char keyword[SMALL_BUFSIZE];
    bool endOfFile = false;

    while(!endOfFile) {
        endOfFile = readKeyword(fp, keyword);

        clear();
        mvprintw(0, 0, "%s", keyword);

        if (endOfFile) {
            break;
        }

        if (strncmp(keyword, EXTERNAL_KW, strlen(EXTERNAL_KW)) == 0) { endOfFile = importArrStrings(fp, &(syntHighWords->external)); }
        if (strncmp(keyword, TYPES_KW, strlen(TYPES_KW)) == 0) { endOfFile = importArrStrings(fp, &(syntHighWords->types)); }
        if (strncmp(keyword, LANGUAGE_KEYWORDS_KW, strlen(LANGUAGE_KEYWORDS_KW)) == 0) { endOfFile = importArrStrings(fp, &(syntHighWords->keywords)); }
        if (strncmp(keyword, STD_FUNCTIONS_KW, strlen(STD_FUNCTIONS_KW)) == 0) { endOfFile = importArrStrings(fp, &(syntHighWords->stdFunctions)); }
        if (strncmp(keyword, MATHSYM_KW, strlen(MATHSYM_KW)) == 0) { endOfFile = importString(fp, &(syntHighWords->mathSymbols)); }
        if (strncmp(keyword, OTHERSYM_KW, strlen(OTHERSYM_KW)) == 0) { endOfFile = importString(fp, &(syntHighWords->otherSymbols)); }
        if (strncmp(keyword, STRINGDELIMITERS_KW, strlen(STRINGDELIMITERS_KW)) == 0) { endOfFile = importString(fp, &(syntHighWords->stringDelimiters)); }
        if (strncmp(keyword, SLCOMMENT_KW, strlen(SLCOMMENT_KW)) == 0) { endOfFile = importString(fp, &(syntHighWords->singleLineComment)); }
        if (strncmp(keyword, MLCOMMENT_KW, strlen(MLCOMMENT_KW)) == 0) { endOfFile = importString(fp, &(syntHighWords->multiLineComment)); }
    }

    fclose(fp);
    free(syntHighWordsFile);
    return;
}




void assignColorsToPattern(Line* line, char* pattern, int colPairCode){
    /* Function to color the occurrences of a given pattern in Line. */

    int patternLen = strlen(pattern);

    int symbol = isalpha(pattern[patternLen-1]) ? 0 : 1;        /* Check the last: some alphabetic keywords can start with symbols */
    int match = 0;

    for(int col = 0; col < line->currLine.len - patternLen - 1; col++) {

        match = memcmp(pattern, line->currLine.text + col, patternLen);

        /* If I have a symbol, then I just compare the whole pattern */
        if (symbol && match == 0) {
            for(int i = col; i < col + patternLen; i++){ line->currLine.colPairText[i] = colPairCode; }         /* SYMBOL DOES NOT REQUIRE A FOR! */
            continue;
        }

        /* If I have a word, I must be sure that it is not part of another word (e.g. for in 'for()' is a keyword, for in 'aforementioned' is not a keyword) */
        if (!symbol && match == 0 && col == 0 && !isalpha(line->currLine.text[patternLen]) && line->currLine.text[patternLen] != '_') {
            for(int i = 0; i < patternLen; i++) { line->currLine.colPairText[i] = colPairCode; }
            continue;
        }

        if (!symbol && match == 0 && col != 0 && !isalpha(line->currLine.text[col-1]) && line->currLine.text[col-1] != '_' && !isalpha(line->currLine.text[col + patternLen]) && line->currLine.text[col + patternLen] != '_') {
            for(int i = col; i < col + patternLen; i++){ line->currLine.colPairText[i] = colPairCode; }
        }

    }

    return;
}



void assignColorsToListOfWords(Line* line, char** listOfWords, int colPairCode){
    /* Function to color all words in listOfWords found in line with a given color */

    int lenList;
    for(lenList = 0; listOfWords[lenList]; lenList++);

    if (lenList == 0) {
        return;
    }

    for (int i = 0; i < lenList; i++) {
        assignColorsToPattern(line, listOfWords[i], colPairCode);
    }

    return;
}



void assignColorsToListOfSymbols(Line* line, char* listOfSymbols, int colPairCode){
    /* Function to color all symbols in listOfSymbols found in line with a given color */

    if (listOfSymbols == NULL) {
        return;
    }

    int lenList = strlen(listOfSymbols);
    char pattern[2];
    pattern[1] = '\0';

    for (int i = 0; i < lenList; i++) {
        pattern[0] = listOfSymbols[i];
        assignColorsToPattern(line, pattern, colPairCode);
    }

    return;
}



void assignColorsToUpperLetterWords(Line* line, int colPairCodeFirstUpper, int colPairCodeAllUpper){
    /* Function to color the words that have the first letter uppercase or all letters uppercase. Different color pairs are used */

    char* c = line->currLine.text;
    bool allUpper;
    int lenWord;

    while(*c != '\n') {

        allUpper = true;
        lenWord = 0;

        /* Skip spaces until a word is found */
        for (; isspace(*c); c++);
        if (*c == '\0') break;

        /* Skip eventual symbols or numbers */
        for (; !isalpha(*c) && *c != '\0'; c++);
        if (*c == '\0') break;

        /* Check first letter (if not upper, continue until the end of the word) */
        if (!isupper(*c) && *c != '_'){
            for (; !isspace(*c); c++);
            continue;
        }

        /* Found a word, check if all letters are upper */
        while (isalnum(*c) || *c == '_') {
            if (!isupper(*c) && *c != '_' && !isdigit(*c)){
                allUpper = false;
            }
            lenWord++;
            c++;
        }

        /* Process word colors */
        int refPos = c - 1 - line->currLine.text;
        for (int i = 0; i < lenWord; i++){
            line->currLine.colPairText[refPos-i] = allUpper ? colPairCodeAllUpper : colPairCodeFirstUpper;
        }

        /* Skip numbers or symbols post word until a space is found */
        for (; !isspace(*c); c++);

    }

    return;
}



void assignColorsToString(Line* line, char* stringDelimiters){
    /* Function to color all strings found in line. Strings are defined as whatever is within chars contained in stringDelimiters.
       NOTE: more string delimiters could be available, e.g. both ' or ". A string is defined as text within two IDENTICAL delimiters:
       - 'hello" is not recognized as string.
       - 'hello' or "hello" are recognized as strings. */

    if (stringDelimiters == NULL) {
        return;
    }

    int lenDelim = strlen(stringDelimiters);
    bool isStringActive = false;
    int delimiterPos;

    for(int col = 0; col < line->currLine.len - 2; col++) {

        if (isStringActive) {
            line->currLine.colPairText[col] = STRING_COLOR_PAIR;
            isStringActive = (line->currLine.text[col] == stringDelimiters[delimiterPos]) ? false : true;
            continue;
        }

        for (int i = 0; i < lenDelim; i++) {
            if (line->currLine.text[col] == stringDelimiters[i]) {
                isStringActive = true;
                delimiterPos = i;
                line->currLine.colPairText[col] = STRING_COLOR_PAIR;
            }
        }

    }

    return;
}



bool assignColorToMultilineComment(Line* line, char* multiLineComment, bool isMultiLineCommentActive){
    /* Function to color multi-line comments. Only 1 line is colored here. Info on previous multiline comment activation is carried by the variable isMultiLineCommentActive
       The string multiLineComment decides the pattern that starts a comment. Its reverse ends the comment*/

    if (multiLineComment == NULL) {
        return false;
    }

    int len = strlen(multiLineComment);
    char multiLineCommentReverse[len+1];

    multiLineCommentReverse[len] = '\0';
    for(int i = 0; i < len; i++) {
        multiLineCommentReverse[i] = multiLineComment[len-1-i];
    }

    for(int col = 0; col < line->currLine.len - len; col++) {

        if (!isMultiLineCommentActive && (memcmp(multiLineComment, line->currLine.text + col, len) == 0)) {
            isMultiLineCommentActive = true;
        }

        line->currLine.colPairText[col] = (isMultiLineCommentActive) ? COMMENT_COLOR_PAIR : line->currLine.colPairText[col];

        if (isMultiLineCommentActive && (memcmp(multiLineCommentReverse, line->currLine.text + col, len) == 0)) {
            line->currLine.colPairText[col+1] = COMMENT_COLOR_PAIR;
            isMultiLineCommentActive = false;
        }

    }

    return isMultiLineCommentActive;
}




bool assignColorsToLine(Line* line, bool isMultiLineCommentActive, SyntaxHighlightingWords* syntHighWords){
    /* Function to color words in a line. */

    /* Reset colors */
    for (int i = 0; i < line->currLine.len; i++) {
        line->currLine.colPairText[i] = DEFAULT_COLOR_PAIR;
    }

    /* If syntax highlighting is disabled, quit */
    if (!syntHighWords->isActive || !syntHighWords->isAvailable) {
        return isMultiLineCommentActive;
    }

    /* Color initial tabs */
    int countSpaces;
    for(countSpaces = 0; line->currLine.text[countSpaces] == ' '; countSpaces++);

    if (countSpaces % TAB_LEN == 0) {
        for(int i = 0; i < countSpaces; line->currLine.colPairText[i++] = TAB_COLOR_PAIR);
    }

    /* Check if it is a single line comment */
    if (syntHighWords->singleLineComment == NULL) {
        goto afterSingleLineComment;
    }

    int maxCol = line->currLine.len - strlen(syntHighWords->singleLineComment);
    for (int col = 0; col < maxCol; col++){
        if ( strncmp(line->currLine.text+col, syntHighWords->singleLineComment, strlen(syntHighWords->singleLineComment)) == 0) {
            for(int i = col; i < line->currLine.len-2; line->currLine.colPairText[i++] = COMMENT_COLOR_PAIR);
            return isMultiLineCommentActive;
        }
    }

afterSingleLineComment:

    assignColorsToListOfWords(line, syntHighWords->external, EXTERNAL_COLOR_PAIR);
    assignColorsToListOfWords(line, syntHighWords->types, TYPES_COLOR_PAIR);
    assignColorsToListOfWords(line, syntHighWords->keywords, KEYWORDS_COLOR_PAIR);
    assignColorsToListOfWords(line, syntHighWords->stdFunctions, STD_FUNCTIONS_COLOR_PAIR);

    assignColorsToListOfSymbols(line, syntHighWords->mathSymbols, MATH_SYM_COLOR_PAIR);
    assignColorsToListOfSymbols(line, syntHighWords->otherSymbols, OTHER_SYM_COLOR_PAIR);

    assignColorsToUpperLetterWords(line, TYPES_COLOR_PAIR, ALL_UPPER_WORDS_COLOR_PAIR);

    /* Check for strings */
    assignColorsToString(line, syntHighWords->stringDelimiters);

    /* Check if there is some multi line comment */
    isMultiLineCommentActive = assignColorToMultilineComment(line, syntHighWords->multiLineComment, isMultiLineCommentActive);

    return isMultiLineCommentActive;
}




/* Think about parallel implementation for long files */
void assignColorsToText(FileContent* fc, SyntaxHighlightingWords* syntHighWords){
    /* Function to assign colors to the whole text. */

    bool isMultiLineCommentActive = false;
    Line* line = fc->head;

    for(int i = 0; i < fc->numLines; i++){
        isMultiLineCommentActive = assignColorsToLine(line, isMultiLineCommentActive, syntHighWords);
        line = line->next;
    }

    return;
}



void colorSelectedLines(FileContent* fc, BufferSelection* bufSel, bool areColorsAvail){
    /* Function to color line selection in the text */

    if (!areColorsAvail) {
        return;
    }

    int startRow = bufSel->startLine;
    int startCol = bufSel->startPos;
    int endRow = bufSel->endLine;
    int endCol = bufSel->endPos;

    if (startRow > endRow) {
        swapInt(&startRow, &endRow);
        swapInt(&startCol, &endCol);
    }

    if (startRow == endRow && startCol > endCol) {
        swapInt(&startCol, &endCol);
    }

    Line* line = fc->head;
    moveToLine(startRow, &line);

    /* Case 1: we are highlighting only 1 line */
    if (startRow == endRow) {
        for (int c = startCol; c < endCol; line->currLine.colPairText[c++] = CP_PST_BUF_COL_PAIR);
        return;
    }

    /* Case 2: we are highlighting more lines */

    /* Color initial row */
    for (int c = startCol; c < line->currLine.len; line->currLine.colPairText[c++] = CP_PST_BUF_COL_PAIR);
    line = line->next;

    /* Color rows in the middle */
    int middleRows = endRow - startRow - 1;
    for (int r = 0; r < middleRows; r++) {
        for (int c = 0; c < line->currLine.len; line->currLine.colPairText[c++] = CP_PST_BUF_COL_PAIR);
        line = line->next;
    }

    /* Color last row  */
    for (int c = 0; c < endCol; line->currLine.colPairText[c++] = CP_PST_BUF_COL_PAIR);

    return;
}