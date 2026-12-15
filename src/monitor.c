/* monitor.c -- parsers for Linux /proc system statistics. */
#include "monitor.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ CPU */

int cpu_parse_ticks(FILE *fp, cpu_ticks_t *out)
{
    char line[256];

    if (!fp || !out)
        return -1;

    while (fgets(line, sizeof line, fp)) {
        if (strncmp(line, "cpu ", 4) != 0)
            continue;

        unsigned long long v[8] = { 0 };
        int n = sscanf(line + 4,
                       "%llu %llu %llu %llu %llu %llu %llu %llu",
                       &v[0], &v[1], &v[2], &v[3],
                       &v[4], &v[5], &v[6], &v[7]);
        if (n < 4)
            return -1;

        out->user    = v[0];
        out->nice    = v[1];
        out->system  = v[2];
        out->idle    = v[3];
        out->iowait  = (n > 4) ? v[4] : 0;
        out->irq     = (n > 5) ? v[5] : 0;
        out->softirq = (n > 6) ? v[6] : 0;
        out->steal   = (n > 7) ? v[7] : 0;
        return 0;
    }
    return -1;
}

static unsigned long long sum_ticks(const cpu_ticks_t *t)
{
    return t->user + t->nice + t->system + t->idle +
           t->iowait + t->irq + t->softirq + t->steal;
}

static double clamp_pct(unsigned long long part, unsigned long long whole)
{
    if (whole == 0)
        return 0.0;
    double p = 100.0 * (double)part / (double)whole;
    if (p < 0.0)
        p = 0.0;
    if (p > 100.0)
        p = 100.0;
    return p;
}

cpu_usage_t cpu_usage_between(const cpu_ticks_t *prev, const cpu_ticks_t *cur)
{
    cpu_usage_t u = { 0.0, 0.0, 0.0 };

    if (!prev || !cur)
        return u;

    unsigned long long d_total = sum_ticks(cur) - sum_ticks(prev);
    if (d_total == 0)
        return u;

    unsigned long long d_idle = (cur->idle + cur->iowait) -
                                (prev->idle + prev->iowait);
    unsigned long long d_user = (cur->user + cur->nice) -
                                (prev->user + prev->nice);
    unsigned long long d_sys  = (cur->system + cur->irq + cur->softirq + cur->steal) -
                                (prev->system + prev->irq + prev->softirq + prev->steal);

    u.idle_pct   = clamp_pct(d_idle, d_total);
    u.user_pct   = clamp_pct(d_user, d_total);
    u.system_pct = clamp_pct(d_sys, d_total);
    return u;
}

/* ------------------------------------------------------------------- MEM */

static int meminfo_scan(const char *line, const char *key, unsigned long *out)
{
    size_t klen = strlen(key);

    if (strncmp(line, key, klen) != 0)
        return -1;

    char *end = NULL;
    unsigned long v = strtoul(line + klen, &end, 10);
    if (end == line + klen)
        return -1;

    *out = v;
    return 0;
}

int mem_parse_meminfo(FILE *fp, mem_info_t *out)
{
    char line[128];

    if (!fp || !out)
        return -1;

    memset(out, 0, sizeof *out);

    int found = 0;
    unsigned long v;
    while (fgets(line, sizeof line, fp)) {
        if      (meminfo_scan(line, "MemTotal:", &v) == 0)     { out->total_kb   = v; found++; }
        else if (meminfo_scan(line, "MemFree:", &v) == 0)      { out->free_kb    = v; found++; }
        else if (meminfo_scan(line, "MemAvailable:", &v) == 0) { out->avail_kb   = v; found++; }
        else if (meminfo_scan(line, "Buffers:", &v) == 0)       { out->buffers_kb = v; found++; }
        else if (meminfo_scan(line, "Cached:", &v) == 0)        { out->cached_kb  = v; found++; }
    }
    return found > 0 ? 0 : -1;
}

/* ------------------------------------------------------------------- LOAD */

int loadavg_parse(FILE *fp, loadavg_info_t *out)
{
    double l1, l5, l15;
    unsigned long running, total;

    if (!fp || !out)
        return -1;

    int n = fscanf(fp, "%lf %lf %lf %lu/%lu",
                   &l1, &l5, &l15, &running, &total);
    if (n < 5)
        return -1;

    out->load1 = l1;
    out->load5 = l5;
    out->load15 = l15;
    out->procs_running = running;
    out->procs_total = total;
    return 0;
}

/* ----------------------------------------------------------------- UPTIME */

int uptime_parse(FILE *fp, double *out_sec)
{
    double up;

    if (!fp || !out_sec)
        return -1;

    if (fscanf(fp, "%lf", &up) != 1)
        return -1;

    *out_sec = up;
    return 0;
}

/* -------------------------------------------------------------------- TCP */

int tcp_parse_states(FILE *fp, tcp_state_counts_t *out)
{
    char line[512];

    if (!fp || !out)
        return -1;

    int first = 1;
    while (fgets(line, sizeof line, fp)) {
        /* Skip the header line ("  sl  local_address ..."). */
        if (first) {
            first = 0;
            const char *p = line;
            while (*p == ' ' || *p == '\t')
                p++;
            if (strncmp(p, "sl", 2) == 0)
                continue;
        }

        /* Fields: sl local_address rem_address st ...  (whitespace separated) */
        char *save = NULL;
        char *tok = strtok_r(line, " \t\r\n", &save);
        int field = 0;
        unsigned long state = 0;

        while (tok) {
            if (++field == 4) {          /* 'st' column, hex encoded */
                state = strtoul(tok, NULL, 16);
                break;
            }
            tok = strtok_r(NULL, " \t\r\n", &save);
        }

        if (state == 0x0A)                 /* TCP_LISTEN */
            out->listen++;
        else if (state == 0x01)             /* TCP_ESTABLISHED */
            out->established++;
        else
            out->other++;
    }
    return 0;
}

/* ------------------------------------------------------- high-level API */

int cpu_read_ticks(cpu_ticks_t *out)
{
    FILE *fp = fopen(PROC_STAT, "r");
    if (!fp)
        return -1;
    int rc = cpu_parse_ticks(fp, out);
    fclose(fp);
    return rc;
}

int mem_read(mem_info_t *out)
{
    FILE *fp = fopen(PROC_MEMINFO, "r");
    if (!fp)
        return -1;
    int rc = mem_parse_meminfo(fp, out);
    fclose(fp);
    return rc;
}

int loadavg_read(loadavg_info_t *out)
{
    FILE *fp = fopen(PROC_LOADAVG, "r");
    if (!fp)
        return -1;
    int rc = loadavg_parse(fp, out);
    fclose(fp);
    return rc;
}

int uptime_read(double *out_sec)
{
    FILE *fp = fopen(PROC_UPTIME, "r");
    if (!fp)
        return -1;
    int rc = uptime_parse(fp, out_sec);
    fclose(fp);
    return rc;
}

int tcp_read_counts(tcp_state_counts_t *out)
{
    if (!out)
        return -1;

    memset(out, 0, sizeof *out);

    int rc4 = 0, rc6 = 0;

    FILE *fp = fopen(PROC_NET_TCP, "r");
    if (fp) {
        rc4 = tcp_parse_states(fp, out);
        fclose(fp);
    }

    fp = fopen(PROC_NET_TCP6, "r");
    if (fp) {
        /* tcp6 uses the same state codes; accumulate on top of tcp counts. */
        tcp_state_counts_t extra = { 0 };
        rc6 = tcp_parse_states(fp, &extra);
        fclose(fp);
        if (rc6 == 0) {
            out->listen      += extra.listen;
            out->established += extra.established;
            out->other       += extra.other;
        }
    }

    return (rc4 == 0 || rc6 == 0) ? 0 : -1;
}