/* ansi.h -- thin wrappers around ANSI/VT100 terminal escape codes. */
#ifndef ANSI_H
#define ANSI_H

/* Select an SGR attribute (e.g. "1" bold, "36" cyan foreground). */
void ansi_sgr(const char *code);
void ansi_reset(void);

/* Screen and cursor control. */
void ansi_clear(void);
void ansi_hide_cursor(void);
void ansi_show_cursor(void);
void ansi_move(int row, int col);   /* 1-based coordinates */
void ansi_erase_to_eol(void);

/* Common SGR escape sequences. */
#define ANSI_RESET   "\033[0m"
#define ANSI_BOLD    "\033[1m"
#define ANSI_DIM     "\033[2m"
#define ANSI_RED     "\033[31m"
#define ANSI_GREEN   "\033[32m"
#define ANSI_YELLOW  "\033[33m"
#define ANSI_BLUE    "\033[34m"
#define ANSI_MAGENTA "\033[35m"
#define ANSI_CYAN    "\033[36m"
#define ANSI_WHITE   "\033[37m"

#endif /* ANSI_H */