#ifndef GLOBAL_MACROS_H
#define GLOBAL_MACROS_H


#define BED_VERSION "0.1"                           /* BED version */


/* Values or macros used in almost all bed files (defined here since this header is included everywhere) */
#define max(A, B) (((A) > (B)) ? (A) : (B))
#define min(A, B) (((A) > (B)) ? (B) : (A))
#define swapInt(A, B) do { int tmp; tmp = *(A); *(A) = *(B); *(B) = tmp; } while(0)
#define swapChar(A, B) do { char tmp; tmp = *(A); *(A) = *(B); *(B) = tmp; } while(0)

#define CHUNK_LEN 20                                /* Length of a chunk for dynamic arrays */
#define PRINT_NUM_LINE_COLS 5                       /* Number of columns used on the display to print the line number in the editor */
#define NUM_HEADER_LINES 1                          /* Number of lines kept for header in the editor (info on editing mode, prompt for messages or other stuff) */
#define TAB_LEN 4                                   /* Size of a TAB in terms of spaces */
#define REFRESH_RAM_CPU_INTERVAL 1                  /* Refresh RAM and CPU info every 1 second */
#define SEC 1000                                    /* Conversion between seconds and milliseconds for ncurses functions */

/* Program exit values in case of error */
#define ERR_MISSING_ARGV 1
#define ERR_TOO_MANY_ARGV 2
#define ERR_REALLOC 3
#define ERR_MALLOC 4
#define ERR_SAVE_FILE 5
#define ERR_COLORS_TERM 6
#define ERR_RAM_FILE 7
#define ERR_CPU_FILE 8
#define ERR_OVERFLOW 9
#define ERR_FILE_NOT_FOUND 404

/* Color pairs definition for syntax highlighting */
#define DEFAULT_COLOR_PAIR 0
#define SAVE_COLOR_PAIR 1
#define HELP_COLOR_PAIR 2
#define NUM_LINE_COLOR_PAIR 3
#define GOTO_LINE_COLOR_PAIR 4
#define ERR_COLOR_PAIR 5
#define FIND_PATTERN_COLOR_PAIR 6
#define TAB_COLOR_PAIR 7
#define EXTERNAL_COLOR_PAIR 8
#define TYPES_COLOR_PAIR 9
#define KEYWORDS_COLOR_PAIR 10
#define STD_FUNCTIONS_COLOR_PAIR 11
#define MATH_SYM_COLOR_PAIR 12
#define OTHER_SYM_COLOR_PAIR 13
#define STRING_COLOR_PAIR 14
#define COMMENT_COLOR_PAIR 15
#define CP_PST_BUF_COL_PAIR 16
#define RED_BKG_COLOR_PAIR 17
#define GREEN_BKG_COLOR_PAIR 18
#define ALL_UPPER_WORDS_COLOR_PAIR 19
#define RAM_COLOR_PAIR 20
#define CPU_COLOR_PAIR 21


#endif