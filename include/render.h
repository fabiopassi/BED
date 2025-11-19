#ifndef RENDER_H
#define RENDER_H


#include "data_structs.h"
#include "global_macros.h"


#define BUFSIZE_TEXT 128


void renderHeader(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail);
void displayFileOnScreen(FileContent* fc, DisplayInfo* displayInfo, SyntaxHighlightingWords* syntHighWords, bool areMachineSpecsAvail);


#endif