#ifndef SYNTAX_HIGHLIGHTING_H
#define SYNTAX_HIGHLIGHTING_H


#include "data_structs.h"
#include "global_macros.h"


/* Buffer values */
#define BUFSIZE 1024
#define SMALL_BUFSIZE 128

/* Variables for syntax highlighting files */
#define SYNT_HIGH_TEMPLATE_NAME "/.syntax_highlighting_src/bed_synt_high_"
#define EXTERNAL_KW "EXTERNAL"
#define TYPES_KW "TYPES"
#define LANGUAGE_KEYWORDS_KW "KEYWORDS"
#define STD_FUNCTIONS_KW "STDFUNCS"
#define MATHSYM_KW "MATHSYM"
#define OTHERSYM_KW "OTHERSYM"
#define STRINGDELIMITERS_KW "STRINGDELIMITERS"
#define SLCOMMENT_KW "SLCOMMENT"
#define MLCOMMENT_KW "MLCOMMENT"

/* Values for colors */
#define COLOR_TAB 20
#define COLOR_EXTERNAL 21
#define COLOR_TYPES 22
#define COLOR_KEYWORDS 23
#define COLOR_STD_FUNCTIONS 24
#define COLOR_MATH_SYM 25
#define COLOR_OTHER_SYM 26
#define COLOR_STRING 27
#define COLOR_COMMENTS 28
#define COLOR_COPY_PASTE_BUFFER 29
#define COLOR_UPPER_WORDS 30
#define COLOR_RAM 31
#define COLOR_CPU 32


/* Functions headers */
void defineColorPairs();
bool selectSyntHighFile(char* filename, char* syntHighWordsFile);
bool readKeyword(FILE* fp, char* keyword);
bool importArrStrings(FILE* fp, char*** arrOfStrings);
bool importString(FILE* fp, char** string);
void initSyntaxHighlighting(char* filename, SyntaxHighlightingWords* syntHighWords, bool areColorsAvailable);
void assignColorsToPattern(Line* line, char* pattern, int colPairCode);
void assignColorsToListOfWords(Line* line, char** listOfWords, int colPairCode);
void assignColorsToListOfSymbols(Line* line, char* listOfSymbols, int colPairCode);
void assignColorsToUpperLetterWords(Line* line, int colPairCodeFirstUpper, int colPairCodeAllUpper);
void assignColorsToString(Line* line, char* stringDelimiters);
bool assignColorToMultilineComment(Line* line, char* multiLineComment, bool isMultiLineCommentActive);
bool assignColorsToLine(Line* line, bool isMultiLineCommentActive, SyntaxHighlightingWords* syntHighWords);
void assignColorsToText(FileContent* fc, SyntaxHighlightingWords* syntHighWords);
void colorSelectedLines(FileContent* fc, BufferSelection* bufSel, bool areColorsAvail);


#endif
