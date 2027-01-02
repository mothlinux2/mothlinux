#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include "common.h"

#define VERSION "0.0.1"
#define ROOT "/moth/root"
#define STAGE "/moth/stage"
#define CLEAN "/moth/repo/baselayout/files"

/* packs MothLinux into one archive, ready to install */

int main(void)
{
    char day[32], out[100], xz[110], sum[400];
    time_t now = time(NULL);

    strftime(day, sizeof day, "%Y-%m-%d", localtime(&now));
    snprintf(out, sizeof out, STAGE "/mothlinux-%s.tar", day);
    snprintf(xz, sizeof xz, "%s.xz", out);
    snprintf(sum, sizeof sum, "cd " STAGE " && sha256sum mothlinux-%s.tar.xz"
        " > mothlinux-%s.tar.xz.sha256", day, day);

    char *pack[] = { "tar", "-c", "-f", out, "-C", ROOT, "--anchored",
        "--exclude=./moth/*", "--exclude=./root/*",
        "--exclude=./dev/*", "--exclude=./proc/*",
        "--exclude=./sys/*", "--exclude=./run/*",
        "--exclude=./tmp/*", "--exclude=./var/tmp/*",
        "--exclude=./var/log/*",
        "--exclude=./etc/passwd", "--exclude=./etc/group",
        "--exclude=./etc/shadow", "--exclude=./etc/keymap",
        "--exclude=./etc/resolv.conf", ".", NULL };
    char *users[] = { "tar", "-r", "-f", out, "-C", CLEAN, "./etc/passwd", "./etc/group", NULL };
    char *shadow[] = { "tar", "-r", "-f", out, "-C", CLEAN, "--mode=0600", "./etc/shadow", NULL };
    char *emperor[] = { "tar", "-r", "-f", out, "-C", "/", "./moth/bin", "./moth/repo", "./moth/src", "./moth/Makefile", NULL };
    char *compress[] = { "xz", "-T0", out, NULL };
    char *show[] = { "ls", "-lh", xz, NULL };

    printf("cocoon " VERSION "\n");
    umask(022);
    mkdir(STAGE, 0755);
    unlink(out);
    unlink(xz);

    printf("packing " ROOT ", this could take a while\n");
    fflush(stdout);
    if (run(pack) || run(users) || run(shadow) || run(emperor) || run(compress) || system(sum) != 0) {
        fprintf(stderr, "error: packing failed\n");
        return 1;
    }
    return run(show);
} 
