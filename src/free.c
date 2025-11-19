#include <stdlib.h>
#include "free.h"


void freeArrOfStrings(char** arrOfStrings){
    /* Function to free an array of strings */

    /* Case 1: Uninitialized array (e.g. when a keyword like EXTERN is missing in syntax highlighting words file) */
    if (arrOfStrings == NULL) {
        return;
    }

    /* Case 2: Keyword is present but with no other words. Array is allocated but empty */
    int len;
    for(len = 0; arrOfStrings[len]; len++);
    if (len == 0) {
        free(arrOfStrings);
        return;
    }

    /* Case 3: Array allocated and strings allocated */
    for(int i = 0; i < len; i++) {
        free(arrOfStrings[i]);
    }
    free(arrOfStrings);

    return;
}



void freeSyntaxHighlightingWords(SyntaxHighlightingWords syntHighWords){
    /* Function to unload syntax highlighting words from memory */

    if (!syntHighWords.isAvailable){
        return;
    }

    freeArrOfStrings(syntHighWords.external);
    freeArrOfStrings(syntHighWords.types);
    freeArrOfStrings(syntHighWords.keywords);
    freeArrOfStrings(syntHighWords.stdFunctions);

    freeString(syntHighWords.mathSymbols);
    freeString(syntHighWords.otherSymbols);
    freeString(syntHighWords.stringDelimiters);
    freeString(syntHighWords.singleLineComment);
    freeString(syntHighWords.multiLineComment);

    return;
}



void freeFileContent(FileContent fc){
    /* Function to unload file content from memory. Linked list is freed like a queue: first node eliminated is head. */

    Line* tmp;

    while(fc.head->next != NULL) {
        tmp = fc.head;
        fc.head = fc.head->next;
        fc.head->prev = NULL;
        free(tmp->currLine.text);
        free(tmp->currLine.colPairText);
        free(tmp);
    }

    free(fc.head->currLine.text);
    free(fc.head->currLine.colPairText);
    free(fc.head);

}