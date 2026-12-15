/* ui.c -- terminal rendering for the control station. */
#include "ui.h"

#include "ansi.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define BAR_WIDTH 20

static unsigned g_interval = 1;
static bool g_finished = false;

static const char *usage_color(double pct)
{
    if (pct < 50.0)
        return ANSI_GREEN;
    if (pct < 80.0)
        return ANSI_YELLOW;
    return ANSI_RED;
}

static void draw_edge(int row, const char *left, const char *right)
{
    ansi_move(row, 5);
    fputs(ANSI_CYAN, stdout);
    fputs(left, stdout);
    for (int i = 0; i < UI_BOX_WIDTH - 2; i++)
        fputs("\u2500", stdout);          /* horizontal line */
    fputs(right, stdout);
    fputs(ANSI_RESET, stdout);
    ansi_erase_to_eol();
}

static void draw_title(int row, const char *title)
{
    int width = UI_BOX_WIDTH - 2;
    int len = (int)strlen(title);
    int pad = width - len;
    int left = pad > 0 ? pad / 2 : 0;
    int right = pad - left;

    ansi_move(row, 5);
    fputs(ANSI_CYAN "\u2502", stdout);
    printf("%*s", left, "");
    fputs(ANSI_BOLD ANSI_WHITE, stdout);
    fputs(title, stdout);
    fputs(ANSI_RESET, stdout);
    printf("%*s", right, "");
    fputs(ANSI_CYAN "\u2502", stdout);
    ansi_erase_to_eol();
}

static void info_row(int row, const char *key, const char *fmt, ...)
{
    va_list ap;

    ansi_move(row, 5);
    fputs(ANSI_DIM, stdout);
    printf("%-10s", key);
    fputs(ANSI_RESET " : ", stdout);

    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);

    ansi_erase_to_eol();
}

static void meter_row(int row, const char *label, double pct, const char *detail)
{
    int filled = (int)(pct * BAR_WIDTH / 100.0);
    if (filled < 0)
        filled = 0;
    if (filled > BAR_WIDTH)
        filled = BAR_WIDTH;

    ansi_move(row, 5);
    fputs(ANSI_DIM, stdout);
    printf("%-5s", label);
    fputs(ANSI_RESET " [", stdout);

    fputs(usage_color(pct), stdout);
    for (int i = 0; i < filled; i++)
        fputs("\u2588", stdout);           /* full block */
    fputs(ANSI_DIM, stdout);
    for (int i = filled; i < BAR_WIDTH; i++)
        fputs("\u2591", stdout);           /* light shade */
    fputs(ANSI_RESET "] ", stdout);

    printf("%5.1f%%", pct);
    if (detail && *detail)
        printf("  %s", detail);

    ansi_erase_to_eol();
}

void ui_begin(unsigned interval_sec)
{
    if (interval_sec > 0)
        g_interval = interval_sec;
    ansi_clear();
    ansi_hide_cursor();
    fflush(stdout);
}

void ui_end(void)
{
    if (g_finished)
        return;
    g_finished = true;
    ansi_show_cursor();
    fflush(stdout);
}

void ui_format_uptime(double sec, char *buf, size_t len)
{
    unsigned long s = (sec > 0.0) ? (unsigned long)sec : 0;
    unsigned long days  = s / 86400UL;
    unsigned long hours = (s % 86400UL) / 3600UL;
    unsigned long mins  = (s % 3600UL) / 60UL;
    unsigned long secs  = s % 60UL;

    if (days > 0)
        snprintf(buf, len, "%lud %02lu:%02lu:%02lu", days, hours, mins, secs);
    else
        snprintf(buf, len, "%02lu:%02lu:%02lu", hours, mins, secs);
}

void ui_draw(const station_state_t *st)
{
    if (!st)
        return;

    char upbuf[32];
    char clockbuf[32];
    ui_format_uptime(st->uptime_sec, upbuf, sizeof upbuf);

    time_t now = time(NULL);
    struct tm lt;
    localtime_r(&now, &lt);
    strftime(clockbuf, sizeof clockbuf, "%Y-%m-%d %H:%M:%S", &lt);

    draw_edge(2, "\u250c", "\u2510");
    draw_title(3, "OUTPOST CONTROL STATION");
    draw_edge(4, "\u2514", "\u2518");

    if (!st->data_ok) {
        info_row(6, "STATUS", "no /proc data available");
        ansi_move(8, 5);
        fputs(ANSI_DIM "ctrl-c to exit" ANSI_RESET, stdout);
        ansi_erase_to_eol();
        fflush(stdout);
        return;
    }

    info_row(6,  "HOST",  "%s", st->hostname);
    info_row(7,  "UPTIME", "%s", upbuf);
    info_row(8,  "CLOCK", "%s", clockbuf);
    info_row(9,  "LOAD",  "%.2f %.2f %.2f",
             st->load.load1, st->load.load5, st->load.load15);
    info_row(10, "PROCS", "%lu running / %lu total",
             st->load.procs_running, st->load.procs_total);
    info_row(11, "TCP",   "%lu listening / %lu established",
             st->tcp.listen, st->tcp.established);

    double cpu_busy = 100.0 - st->cpu.idle_pct;
    if (cpu_busy < 0.0)
        cpu_busy = 0.0;
    char detail[64];
    snprintf(detail, sizeof detail, "user %.1f%% / sys %.1f%%",
             st->cpu.user_pct, st->cpu.system_pct);
    meter_row(13, "CPU", cpu_busy, detail);

    unsigned long used_kb = (st->mem.total_kb >= st->mem.avail_kb)
                          ? st->mem.total_kb - st->mem.avail_kb : 0;
    double mem_pct = (st->mem.total_kb > 0)
                   ? 100.0 * (double)used_kb / (double)st->mem.total_kb : 0.0;
    snprintf(detail, sizeof detail, "%.1f GiB / %.1f GiB",
             (double)used_kb / 1048576.0,
             (double)st->mem.total_kb / 1048576.0);
    meter_row(14, "MEM", mem_pct, detail);

    ansi_move(16, 5);
    fputs(ANSI_DIM, stdout);
    printf("refresh: %us | ctrl-c to exit", g_interval);
    fputs(ANSI_RESET, stdout);
    ansi_erase_to_eol();
    fflush(stdout);
}