/* station.h -- high-level collection of system state for the UI. */
#ifndef STATION_H
#define STATION_H

#include "monitor.h"

#include <stdbool.h>

#define HOSTNAME_MAX 64

/* One consistent snapshot of everything the UI displays. */
typedef struct {
    char hostname[HOSTNAME_MAX];
    double uptime_sec;
    cpu_usage_t cpu;
    mem_info_t mem;
    loadavg_info_t load;
    tcp_state_counts_t tcp;
    bool data_ok;           /* false when no data source could be read */
} station_state_t;

/* Collector context; carries the previous CPU sample between updates. */
typedef struct {
    cpu_ticks_t prev_ticks;
    bool have_prev_ticks;
} station_ctx_t;

void station_init(station_ctx_t *ctx);
void station_update(station_ctx_t *ctx, station_state_t *out);

#endif /* STATION_H */