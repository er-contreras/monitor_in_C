/* test_monitor.c -- unit tests for the /proc parsers.
 *
 * All tests are hermetic: fixture data is fed through fmemopen(),
 * no reliance on the host's actual /proc contents.
 */
#include "monitor.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static FILE *memfile(const char *content)
{
    FILE *fp = fmemopen((void *)content, strlen(content), "r");
    assert(fp != NULL);
    return fp;
}

#define RUN(fn) do { \
    printf("%-40s", #fn "..."); \
    fn(); \
    printf(" ok\n"); \
} while (0)

static void test_cpu_parse_ticks(void)
{
    FILE *fp = memfile(
        "cpu  100 0 50 800 10 5 5 0 0 0\n"
        "cpu0 50 0 25 400 5 2 2 0 0 0\n"
        "intr 12345\n");

    cpu_ticks_t t;
    assert(cpu_parse_ticks(fp, &t) == 0);
    fclose(fp);

    assert(t.user == 100);
    assert(t.nice == 0);
    assert(t.system == 50);
    assert(t.idle == 800);
    assert(t.iowait == 10);
}

static void test_cpu_parse_ticks_missing(void)
{
    FILE *fp = memfile("intr 12345\n");
    cpu_ticks_t t;
    assert(cpu_parse_ticks(fp, &t) == -1);
    fclose(fp);
}

static void test_cpu_usage_between(void)
{
    cpu_ticks_t a = { 0 };
    cpu_ticks_t b = { 0 };
    a.user = 100; a.idle = 900;              /* 1000 total ticks */
    b.user = 200; b.idle = 900;              /* 100 new ticks, all busy */

    cpu_usage_t u = cpu_usage_between(&a, &b);
    assert(u.user_pct > 99.9);
    assert(u.idle_pct < 0.1);

    /* No elapsed time -> all zeros, no division by zero. */
    cpu_usage_t z = cpu_usage_between(&b, &b);
    assert(z.user_pct == 0.0 && z.idle_pct == 0.0);
}

static void test_mem_parse_meminfo(void)
{
    FILE *fp = memfile(
        "MemTotal:       16317584 kB\n"
        "MemFree:          512345 kB\n"
        "MemAvailable:   12345678 kB\n"
        "Buffers:           234567 kB\n"
        "Cached:           1234567 kB\n"
        "SwapTotal:       2097148 kB\n");

    mem_info_t m;
    assert(mem_parse_meminfo(fp, &m) == 0);
    fclose(fp);

    assert(m.total_kb == 16317584);
    assert(m.free_kb == 512345);
    assert(m.avail_kb == 12345678);
    assert(m.buffers_kb == 234567);
    assert(m.cached_kb == 1234567);
}

static void test_loadavg_parse(void)
{
    FILE *fp = memfile("0.52 0.58 0.59 3/1234 5678\n");

    loadavg_info_t l;
    assert(loadavg_parse(fp, &l) == 0);
    fclose(fp);

    assert(l.load1 == 0.52);
    assert(l.load5 == 0.58);
    assert(l.load15 == 0.59);
    assert(l.procs_running == 3);
    assert(l.procs_total == 1234);
}

static void test_uptime_parse(void)
{
    FILE *fp = memfile("12345.67 23456.78\n");

    double up = 0.0;
    assert(uptime_parse(fp, &up) == 0);
    fclose(fp);

    assert(up == 12345.67);
}

static void test_tcp_parse_states(void)
{
    FILE *fp = memfile(
        "  sl  local_address rem_address   st tx_queue rx_queue tr "
        "tm->when retrnsmt   uid  timeout inode\n"
        "   0: 0100007F:0035 00000000:0000 0A 00000000:00000000 00:00000000 "
        "00000000     0        0 12345 1 0000000000000000:00000000 00:00000000 "
        "00000000 00000000 10 0 0 10 0\n"
        "   1: 0200012A:1F90 0300012A:0050 01 00000000:00000000 00:00000000 "
        "00000000   1000        0 23456 1 0000000000000000:00000000 00:00000000 "
        "00000000 00000000 10 0 0 10 0\n"
        "   2: 00000000:0016 00000000:0000 06 00000000:00000000 03:000000E8 "
        "00000000     0        0 34567 1 0000000000000000:00000000 00:00000000 "
        "00000000 00000000 10 0 0 10 0\n");

    tcp_state_counts_t c = { 0 };
    assert(tcp_parse_states(fp, &c) == 0);
    fclose(fp);

    assert(c.listen == 1);         /* 0A */
    assert(c.established == 1);    /* 01 */
    assert(c.other == 1);          /* 06 (TIME_WAIT) */
}

int main(void)
{
    RUN(test_cpu_parse_ticks);
    RUN(test_cpu_parse_ticks_missing);
    RUN(test_cpu_usage_between);
    RUN(test_mem_parse_meminfo);
    RUN(test_loadavg_parse);
    RUN(test_uptime_parse);
    RUN(test_tcp_parse_states);

    printf("all tests passed\n");
    return 0;
}