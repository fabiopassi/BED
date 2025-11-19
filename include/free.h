#ifndef FREE_H
#define FREE_H


#include "data_structs.h"
#include "global_macros.h"


#define freeString(string) do { if (string != NULL) { free(string); } } while(false)


void freeArrOfStrings(char** arrOfStrings);
void freeSyntaxHighlightingWords(SyntaxHighlightingWords syntHighWords);
void freeFileContent(FileContent fc);


#endif