/* monitor.h -- parsing of Linux /proc system statistics.
 *
 * All parsers take a FILE* so they can be unit-tested with in-memory
 * streams; the *_read() helpers open the real /proc files.
 */
#ifndef MONITOR_H
#define MONITOR_H

#include <stdio.h>

#define PROC_STAT     "/proc/stat"
#define PROC_MEMINFO  "/proc/meminfo"
#define PROC_LOADAVG  "/proc/loadavg"
#define PROC_UPTIME   "/proc/uptime"
#define PROC_NET_TCP  "/proc/net/tcp"
#define PROC_NET_TCP6 "/proc/net/tcp6"

/* Aggregate CPU time, in jiffies, as found in /proc/stat. */
typedef struct {
    unsigned long long user, nice, system, idle;
    unsigned long long iowait, irq, softirq, steal;
} cpu_ticks_t;

/* CPU utilisation derived from two tick samples. */
typedef struct {
    double user_pct;
    double system_pct;
    double idle_pct;
} cpu_usage_t;

/* Memory statistics, in kB, as found in /proc/meminfo. */
typedef struct {
    unsigned long total_kb;
    unsigned long free_kb;
    unsigned long avail_kb;
    unsigned long buffers_kb;
    unsigned long cached_kb;
} mem_info_t;

/* Load average and process counts, as found in /proc/loadavg. */
typedef struct {
    double load1;
    double load5;
    double load15;
    unsigned long procs_running;
    unsigned long procs_total;
} loadavg_info_t;

/* Counts of TCP socket states. */
typedef struct {
    unsigned long listen;
    unsigned long established;
    unsigned long other;
} tcp_state_counts_t;

/* Parsers: each fully defines `out` from a single stream.
 * Return 0 on success, -1 on failure. */
int cpu_parse_ticks(FILE *fp, cpu_ticks_t *out);
int mem_parse_meminfo(FILE *fp, mem_info_t *out);
int loadavg_parse(FILE *fp, loadavg_info_t *out);
int uptime_parse(FILE *fp, double *out_sec);
int tcp_parse_states(FILE *fp, tcp_state_counts_t *out);

/* CPU utilisation between two tick samples (0% if no time elapsed). */
cpu_usage_t cpu_usage_between(const cpu_ticks_t *prev, const cpu_ticks_t *cur);

/* High-level readers backed by the real /proc filesystem.
 * Return 0 on success, -1 on failure. */
int cpu_read_ticks(cpu_ticks_t *out);
int mem_read(mem_info_t *out);
int loadavg_read(loadavg_info_t *out);
int uptime_read(double *out_sec);
int tcp_read_counts(tcp_state_counts_t *out);

#endif /* MONITOR_H */