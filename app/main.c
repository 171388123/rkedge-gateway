#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>

#define STARTUP_GRACE_SEC 60.0

static void print_help(void);
static int read_uptime(double *uptime_sec, double *idle_sec);
static int read_meminfo(long *mem_total_kb, long *mem_available_kb);
static void show_status(void);
static void write_status_log(void);

static void print_help(void)
{
    printf("Usage: rkedge <command>\n");
    printf("\n");
    printf("Commands:\n");
    printf("  help      Show help information\n");
    printf("  status    Show system status\n");
    printf("  log       Write a test log record\n");
}

static int read_meminfo(long *mem_total_kb, long *mem_available_kb)
{
    int fd;
    ssize_t ret;
    char buf[4096];
    char *p;

    fd = open("/proc/meminfo", O_RDONLY);
    if (fd < 0)
    {
        perror("open /proc/meminfo failed");
        return -1;
    }

    ret = read(fd, buf, sizeof(buf) - 1);
    if (ret < 0)
    {
        perror("read /proc/meminfo failed");
        close(fd);
        return -1;
    }

    close(fd);

    if (ret == 0)
    {
        printf("Error: /proc/meminfo is empty\n");
        return -1;
    }

    buf[ret] = '\0';

    p = strstr(buf, "MemTotal:");
    if (p == NULL || sscanf(p, "MemTotal: %ld kB", mem_total_kb) != 1)
    {
        printf("Error: failed to parse MemTotal\n");
        return -1;
    }

    p = strstr(buf, "MemAvailable:");
    if (p == NULL || sscanf(p, "MemAvailable: %ld kB", mem_available_kb) != 1)
    {
        printf("Error: failed to parse MemAvailable\n");
        return -1;
    }

    return 0;
}

static int read_uptime(double *uptime_sec, double *idle_sec)
{
    int fd;
    ssize_t ret;
    char buf[128];

    fd = open("/proc/uptime", O_RDONLY);
    if (fd < 0)
    {
        perror("open /proc/uptime failed");
        return -1;
    }

    ret = read(fd, buf, sizeof(buf) - 1);
    if (ret < 0)
    {
        perror("read /proc/uptime failed");
        close(fd);
        return -1;
    }

    close(fd);

    if (ret == 0)
    {
        printf("Error: /proc/uptime is empty\n");
        return -1;
    }

    buf[ret] = '\0';

    if (sscanf(buf, "%lf %lf", uptime_sec, idle_sec) != 2)
    {
        printf("Error: failed to parse /proc/uptime: %s\n", buf);
        return -1;
    }

    return 0;
}

static void show_status(void)
{
    double uptime_sec = 0.0;
    double idle_sec = 0.0;
    long mem_total_kb = 0;
    long mem_available_kb = 0;

    printf("RKEDGE STATUS\n");

    if (read_uptime(&uptime_sec, &idle_sec) == 0)
    {
        printf("uptime_sec: %.2f\n", uptime_sec);

        if (uptime_sec < STARTUP_GRACE_SEC)
        {
            printf("boot_state: just_booted\n");
        }
        else
        {
            printf("boot_state: running\n");
        }
    }

    if (read_meminfo(&mem_total_kb, &mem_available_kb) == 0)
    {
        double mem_available_percent = 0.0;

        printf("mem_total_kb: %ld\n", mem_total_kb);
        printf("mem_available_kb: %ld\n", mem_available_kb);

        if (mem_total_kb > 0)
        {
            mem_available_percent =
                (double)mem_available_kb * 100.0 / (double)mem_total_kb;

            printf("mem_available_percent: %.2f%%\n", mem_available_percent);
        }
    }
}

static void write_status_log(void)
{
    int fd;
    ssize_t wr;
    char line[256];
    int len;
    const char *log_path = "data/rkedge.log";

    double uptime_sec = 0.0;
    double idle_sec = 0.0;
    long mem_total_kb = 0;
    long mem_available_kb = 0;
    double mem_available_percent = 0.0;

    if (mkdir("data", 0755) < 0 && errno != EEXIST)
    {
        perror("mkdir data failed");
        return;
    }

    if (read_uptime(&uptime_sec, &idle_sec) != 0)
    {
        return;
    }

    if (read_meminfo(&mem_total_kb, &mem_available_kb) != 0)
    {
        return;
    }

    if (mem_total_kb > 0)
    {
        mem_available_percent =
            (double)mem_available_kb * 100.0 / (double)mem_total_kb;
    }

    len = snprintf(line, sizeof(line),
                   "[INFO] uptime_sec=%.2f mem_total_kb=%ld "
                   "mem_available_kb=%ld mem_available_percent=%.2f%%\n",
                   uptime_sec,
                   mem_total_kb,
                   mem_available_kb,
                   mem_available_percent);

    if (len < 0 || len >= (int)sizeof(line))
    {
        printf("Error: log line too long\n");
        return;
    }

    fd = open(log_path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (fd < 0)
    {
        perror("open log file failed");
        return;
    }

    wr = write(fd, line, len);
    if (wr != len)
    {
        perror("write log file failed");
        close(fd);
        return;
    }

    close(fd);

    printf("log written: %s\n", log_path);
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Error: missing command\n\n");
        print_help();
        return 1;
    }

    if (strcmp(argv[1], "help") == 0)
    {
        print_help();
        return 0;
    }

    if (strcmp(argv[1], "status") == 0)
    {
        show_status();
        return 0;
    }

    if (strcmp(argv[1], "log") == 0)
    {
        write_status_log();
        return 0;
    }

    printf("Error: unknown command: %s\n\n", argv[1]);
    print_help();

    return 1;
}