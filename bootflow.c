/* SPDX-License-Identifier: BSD-2-Clause */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <err.h>
#include <errno.h>
#include <ifaddrs.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define W 400
#define H 104
static unsigned char panel[H][W][4];
struct glyph { unsigned char advance, alpha[26 * 30]; };
#include "atlas.h"

enum phase { DISKS, DRIVERS, NETWORK, SERVICES, DESKTOP, LOGIN };
static const char *const labels[] = {
    "Mounting storage", "Loading drivers", "Configuring network",
    "Starting services", "Preparing desktop", "Starting login screen"
};
struct state {
    enum phase phase;
    char service[48];
    unsigned count;
};

static void
event(struct state *s, const char *path, const char *action)
{
    const char *name = strrchr(path, '/');
    if (!name || (strncmp(path, "/etc/rc.d/", 10) &&
        strncmp(path, "/usr/local/etc/rc.d/", 20)))
        return;
    name++;
    if (!strcmp(action, "done")) {
        s->count++;
        if (!strcmp(s->service, name))
            s->service[0] = 0;
        return;
    }
    if (strcmp(action, "start"))
        return;
    strlcpy(s->service, name, sizeof(s->service));
    enum phase p = DISKS;
    if (!strcmp(name, "kld") || !strcmp(name, "devmatch")) p = DRIVERS;
    if (!strcmp(name, "netif") || !strcmp(name, "defaultroute")) p = NETWORK;
    if (!strcmp(name, "NETWORKING") || !strcmp(name, "DAEMON")) p = SERVICES;
    if (!strcmp(name, "bsddd") || !strcmp(name, "LOGIN")) p = DESKTOP;
    if (!strcmp(name, "gdm")) p = LOGIN;
    if (p > s->phase) s->phase = p;
}

/* Reconstruct from the current snapshot so missed polls cost no events. */
static struct state
parse(char *log)
{
    struct state s = {0};
    char path[64], action[12], *line;
    while ((line = strsep(&log, "\n")) != NULL)
        if (sscanf(line, "%*u %*llu %*llu %*s %63s %11s", path, action) == 2)
            event(&s, path, action);
    return s;
}

static int
addressed(void)
{
    struct ifaddrs *list;
    int found = 0;
    if (getifaddrs(&list) != 0) return 0;
    for (struct ifaddrs *i = list; i && !found; i = i->ifa_next) {
        if (!i->ifa_addr || !(i->ifa_flags & IFF_UP) ||
            (i->ifa_flags & IFF_LOOPBACK)) continue;
        if (i->ifa_addr->sa_family == AF_INET) {
            uint32_t a = ntohl(((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr);
            found = a && (a >> 16) != 0xa9fe;
        } else if (i->ifa_addr->sa_family == AF_INET6) {
            struct in6_addr *a = &((struct sockaddr_in6 *)i->ifa_addr)->sin6_addr;
            found = !IN6_IS_ADDR_LINKLOCAL(a) && !IN6_IS_ADDR_UNSPECIFIED(a);
        }
    }
    freeifaddrs(list);
    return found;
}

static void
pixel(int x, int y, unsigned rgb, int a)
{
    if ((unsigned)x >= W || (unsigned)y >= H) return;
    for (int k = 0; k < 3; k++) {
        unsigned char *c = &panel[y][x][k];
        *c = (*c * (255 - a) + ((rgb >> (16 - 8*k)) & 255) * a) / 255;
    }
    panel[y][x][3] = 255;
}

static void
text(const struct glyph *font, int y, const char *str, unsigned color)
{
    int width = 0;
    for (const unsigned char *p = (const unsigned char *)str; *p; p++)
        if (*p >= 32 && *p <= 126) width += font[*p - 32].advance;
    int x = (W - width) / 2;
    for (const unsigned char *p = (const unsigned char *)str; *p; p++) {
        if (*p < 32 || *p > 126) continue;
        const struct glyph *g = &font[*p - 32];
        for (int i = 0; i < 26 * 30; i++)
            if (g->alpha[i]) pixel(x+i%26, y+i/26, color, g->alpha[i]);
        x += g->advance;
    }
}

static void
draw(struct state s, int ip, unsigned tick)
{
    char line[96];
    memset(panel, 0, sizeof(panel));
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) panel[y][x][3] = 255;
    for (int i = 0; i < 6; i++) {
        int pulse = abs((int)(tick % 24) - 12);
        for (int x = 0; x < 48; x++)
            for (int y = 0; y < 4; y++) {
                if ((x == 0 || x == 47) && (y == 0 || y == 3)) continue;
                pixel(41+i*54+x, 7+y, 0x303037, 255);
                if (i <= (int)s.phase)
                    pixel(41+i*54+x, 7+y, 0xff483e + i*0x0803,
                        i == (int)s.phase ? 255 - pulse*11 : 255);
            }
    }
    text(title, 25, labels[s.phase], 0xf6f6fa);
    snprintf(line, sizeof(line), "%s   /   %u scripts   /   %s",
        s.service[0] ? s.service : "FreeBSD", s.count,
        ip ? "IP assigned" : "No IP yet");
    text(detail, 54, line, 0xa9acb8);
}

int
main(int argc, char **argv)
{
    static char log[1024*1024];
    if (argc == 2 && !strcmp(argv[1], "replay")) {
        char line[256], path[64], action[12];
        unsigned frames, ip, tick = 0;
        struct state s = {0};
        while (fgets(line, sizeof(line), stdin)) {
            if (sscanf(line, "%u %u %63s %11s", &frames, &ip, path, action) != 4)
                errx(1, "invalid replay");
            event(&s, path, action);
            for (unsigned i = 0; i < frames; i++) {
                draw(s, ip, tick++);
                if (fwrite(panel, sizeof(panel), 1, stdout) != 1) return 1;
            }
        }
        return 0;
    }
    if (argc == 2 && !strcmp(argv[1], "test")) {
        size_t n = fread(log, 1, sizeof(log)-1, stdin);
        log[n] = 0;
        struct state s = parse(log);
        printf("%s | %s | %u\n", labels[s.phase], s.service, s.count);
        return 0;
    }
    if (argc != 2 || strcmp(argv[1], "start"))
        errx(1, "usage: bootflow start|replay|test");
    if (daemon(0, 0)) err(1, "daemon");
    struct state s = {0};
    int ip = 0;
    for (unsigned tick = 0; tick < 600; tick++) {
        if (tick % 3 == 0) {
            size_t n = sizeof(log)-1;
            if (sysctlbyname("kern.boottrace.log", log, &n, NULL, 0) == 0 && n) {
                log[n] = 0;
                s = parse(log);
            }
            ip = addressed();
        }
        draw(s, ip, tick);
        if (sysctlbyname("kern.vt.bootflow_panel", NULL, NULL, panel, sizeof(panel)))
            return 0;
        usleep(100000);
    }
    return 0;
}
