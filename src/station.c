/* station.c -- collects a full system snapshot from /proc. */
#include "station.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>

void station_init(station_ctx_t *ctx)
{
    if (!ctx)
        return;
    memset(ctx, 0, sizeof *ctx);
}

void station_update(station_ctx_t *ctx, station_state_t *out)
{
    if (!ctx || !out)
        return;

    memset(out, 0, sizeof *out);

    if (gethostname(out->hostname, sizeof out->hostname - 1) == 0)
        out->hostname[sizeof out->hostname - 1] = '\0';
    else
        snprintf(out->hostname, sizeof out->hostname, "unknown");

    /* CPU utilisation needs two samples; the first tick only seeds the
     * baseline, so usage reads 0% until the second update. */
    cpu_ticks_t cur;
    if (cpu_read_ticks(&cur) == 0) {
        if (ctx->have_prev_ticks)
            out->cpu = cpu_usage_between(&ctx->prev_ticks, &cur);
        else
            out->cpu.idle_pct = 100.0;    /* first frame: no history yet */
        ctx->prev_ticks = cur;
        ctx->have_prev_ticks = true;
        out->data_ok = true;
    }

    mem_info_t mem;
    if (mem_read(&mem) == 0) {
        out->mem = mem;
        out->data_ok = true;
    }

    loadavg_info_t load;
    if (loadavg_read(&load) == 0) {
        out->load = load;
        out->data_ok = true;
    }

    double up;
    if (uptime_read(&up) == 0) {
        out->uptime_sec = up;
        out->data_ok = true;
    }

    tcp_state_counts_t tcp;
    if (tcp_read_counts(&tcp) == 0) {
        out->tcp = tcp;
        out->data_ok = true;
    }
}