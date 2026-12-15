/* main.c -- entry point: option parsing, signal handling, main loop. */
#include "station.h"
#include "ui.h"

#include <errno.h>
#include <getopt.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef PROJECT_VERSION
#define PROJECT_VERSION "0.1.0-dev"
#endif

#define MAX_INTERVAL_SEC 86400

static volatile sig_atomic_t g_stop = 0;

static void handle_signal(int sig)
{
    (void)sig;
    g_stop = 1;
}

static void usage(const char *prog)
{
    printf("Usage: %s [OPTIONS]\n"
           "  -i, --interval SEC   refresh interval in seconds "
           "(1-%d, default: 1)\n"
           "  -h, --help           show this help and exit\n"
           "  -v, --version        show version and exit\n",
           prog, MAX_INTERVAL_SEC);
}

static void install_signal_handlers(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;               /* no SA_RESTART: let sleep() be interrupted */

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

static int parse_interval(const char *arg, const char *prog)
{
    char *end = NULL;
    errno = 0;
    unsigned long v = strtoul(arg, &end, 10);

    if (errno != 0 || end == arg || *end != '\0' ||
        v == 0 || v > (unsigned long)MAX_INTERVAL_SEC) {
        fprintf(stderr, "%s: invalid interval: %s\n", prog, arg);
        return -1;
    }
    return (int)v;
}

int main(int argc, char **argv)
{
    int interval = 1;

    static const struct option long_opts[] = {
        { "interval", required_argument, NULL, 'i' },
        { "help",     no_argument,       NULL, 'h' },
        { "version",  no_argument,       NULL, 'v' },
        { NULL, 0, NULL, 0 }
    };

    int opt;
    while ((opt = getopt_long(argc, argv, "i:hv", long_opts, NULL)) != -1) {
        switch (opt) {
        case 'i':
            interval = parse_interval(optarg, argv[0]);
            if (interval < 0)
                return 2;
            break;
        case 'v':
            printf("%s %s\n", argv[0], PROJECT_VERSION);
            return 0;
        case 'h':
            usage(argv[0]);
            return 0;
        default:
            usage(argv[0]);
            return 2;
        }
    }

    atexit(ui_end);
    install_signal_handlers();
    ui_begin((unsigned)interval);

    station_ctx_t ctx;
    station_init(&ctx);

    while (!g_stop) {
        station_state_t st;
        station_update(&ctx, &st);
        ui_draw(&st);
        fflush(stdout);
        sleep((unsigned int)interval);
    }

    ui_end();
    return 0;
}