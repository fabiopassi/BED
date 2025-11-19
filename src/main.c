#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <ncurses.h>
#include "data_structs.h"
#include "global_macros.h"
#include "init.h"
#include "syntax_highlighting.h"
#include "render.h"
#include "editor_cmd.h"
#include "resources.h"
#include "free.h"
#include "undo.h"



/**********************************************************************************************
***                                                                                         ***
***                         Welcome to the BED text editor source code :D                   ***
***                                                                                         ***
***********************************************************************************************/



/* To do list:

    # Detected bugs
    -> When cutting many lines, including the last, segfault
    -> Undo for tab insertion should happen in 1 command, not 4
    -> Undo for insert should happen in 1 command, not 2
    -> Add check for color availabilty also in functions that print stuff (gotoLine, help, find, ...)

    # Seemingly solved bugs (but still in monitoring stage)
    -> Screen flickering
    -> Bug in copy option within line (realloc invalid size)
    -> Bug in cut option when moving fast horizontally and with final cursor placement (creates segfault)
    -> Bug in moving cursor after cut/paste
    -> Memory bug in assignColorsToUpperLetterWords
    -> During selection, colors are not reset

    # Tests
    -> Test on pentium Arch
    -> Test thoroughly all the options with valgrind on (done superficially: all smooth and nothing detected with valgrind)
    -> Test edge cases: last/first line with all options

    # Aesthetics
    -> Fix naming in some functions (too verbose)

    # Functionalities
    -> Add minesweeper
    -> "Replace" option with "find" option
    -> Multi-line simultaneous editing (Ambitious)

    # Additional notes
    -> Add Line* currPtr to fc to keep track of the current line to avoid going through the line many times (maybe useless? Think about it)

*/


int main(int argc, char* argv[]){

    /* ncurses settings */
    initscr();
    bool areColorsAvailable = initTermAndNcurses();

    /* Display settings */
    DisplayInfo displayInfo = initDisplayInfo(areColorsAvailable);

    /* Open/create file and initialize FileContent structure */
    int accessMode;
    FILE* fileToEdit = openFile(argc, argv, &accessMode);
    FileContent fc = initFileContent(fileToEdit, accessMode);
    fclose(fileToEdit);

    /* NOTE 1: fileToEdit is closed and reopened because initFileContent() counts the lines in the file via getline() function */
    /* NOTE 2: the second call to openFile() must not overwrite the accessMode variable: after the first call, the file is created if it did not exists; hence the tmp variable below will always have value WRITE_MODE */

    /* Load text content into FileContent structure */
    int tmp;
    fileToEdit = openFile(argc, argv, &tmp);
    readFileContent(&fc, fileToEdit, accessMode);
    fclose(fileToEdit);

    /* Buffer structures for cut-copy-paste */
    BufferSelection bufSel = {0};
    BufferCopyPaste bufCpPst = {0};
    bufCpPst.buf = (char*) malloc(CHUNK_LEN * sizeof(char));

    /* Syntax highlighting */
    SyntaxHighlightingWords syntHighWords = {0};
    if (areColorsAvailable) {
        defineColorPairs();
    }
    initSyntaxHighlighting(argv[1], &syntHighWords, areColorsAvailable);
    assignColorsToText(&fc, &syntHighWords);

    /* RAM and CPU info (for laptop, not for HPC) */
    CpuCycleInfo cpuCyleInfo;
    bool areMachineSpecsAvail = checkSpecsAvailability(&cpuCyleInfo);
    struct timeval displayTime;
    gettimeofday(&displayTime, 0);

    /* Undo stack */
    ActionNode* undoStack = NULL;

    /* Editor */
    int inputKey;
    int quit = 0;

    while (!quit) {

        /* Update CPU and RAM info */
        updateRamCpuInfo(&displayInfo, areMachineSpecsAvail, &displayTime, &cpuCyleInfo);

        /* Display file content */
        displayFileOnScreen(&fc, &displayInfo, &syntHighWords, areMachineSpecsAvail);

        /* Refresh screen */
        refresh();

        /* Register input key */
        inputKey = getch();
    
        /* If input key is supplied within timeout, process it; else, continue the cycle to allow for RAM and CPU update */
        if (inputKey != ERR) {
            displayInfo.updateMode = processInputKey(inputKey, &quit, &fc, &displayInfo, argv[1], &bufSel, &bufCpPst, &syntHighWords, areMachineSpecsAvail, &undoStack);
        } else {
            displayInfo.updateMode = FULL_SCREEN;
        }

    }

    /* Free memory */
    freeStack(undoStack);
    freeSyntaxHighlightingWords(syntHighWords);
    free(bufCpPst.buf);
    freeFileContent(fc);
    endwin();

    return EXIT_SUCCESS;
}
