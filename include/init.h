#ifndef INIT_H
#define INIT_H


#include <stdio.h>
#include "data_structs.h"
#include "global_macros.h"


/* Macros */
#define READ_MODE 0
#define WRITE_MODE 1


/* Functions headers */
bool initTermAndNcurses();
DisplayInfo initDisplayInfo(bool areColorsAvailable);
FILE* openFile(int argc, char** argv, int* accessMode);
FileContent initFileContent(FILE* fp, int accessMode);
void extendLineText(Line* line);
void readFileContent(FileContent* fc, FILE* fp, int accessMode);


#endif