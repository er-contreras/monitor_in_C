/* ansi.c -- terminal escape code helpers. */
#include "ansi.h"

#include <stdio.h>

void ansi_sgr(const char *code)
{
    printf("\033[%sm", code);
}

void ansi_reset(void)
{
    fputs(ANSI_RESET, stdout);
    fflush(stdout);
}

void ansi_clear(void)
{
    fputs("\033[2J\033[H", stdout);
}

void ansi_hide_cursor(void)
{
    fputs("\033[?25l", stdout);
}

void ansi_show_cursor(void)
{
    fputs("\033[?25h", stdout);
}

void ansi_move(int row, int col)
{
    printf("\033[%d;%dH", row, col);
}

void ansi_erase_to_eol(void)
{
    fputs("\033[K", stdout);
}