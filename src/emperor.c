#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "common.h"
#define VERSION "0.0.8"

static char *plan[500];
static int count;

/* fetches, checks, builds and installs one package. */

int install(char *pkg)
{
    char path[4096], url[2048], sum[256];

    snprintf(path, sizeof path, REPO "/%s/sources", pkg);
    if (read_line(path, url, sizeof url)) {
        char *slash = strrchr(url, '/');
        char *file = slash ? slash + 1 : url;
        char *fetch[] = { "emperor-fetch", url, NULL };
        char *verify[] = { "emperor-verify", file, sum, NULL };

        snprintf(path, sizeof path, REPO "/%s/checksums", pkg);
        if (!read_line(path, sum, sizeof sum)) {
            fprintf(stderr, "error: no checksums for %s\n", pkg);
            return 1;
        }
        snprintf(path, sizeof path, SOURCES "/%s", file);
        if (access(path, F_OK) != 0 && run(fetch) != 0)
            return 1;
        if (run(verify) != 0)
            return 1;
    }

    char *build[] = { "emperor-build", pkg, NULL };
    char *copy[] = { "emperor-install", pkg, NULL };

    return run(build) != 0 || run(copy) != 0;
}

/* checks if a name is in a list */
int has(char *name[], char *pkg)
{
    for (int i = 0; name[i] != NULL; i++)
        if (strcmp(name[i], pkg) == 0)
            return 1;
    return 0;
}

/* puts a package on the plan, after everything it needs */

int add(char *pkg, char *asked[], int depth)
{
    char path[4096], dep[256];
    int failed = 0;

    if (has(plan, pkg))
        return 0;
    if (depth > 50 || count > 498) {
        fprintf(stderr, "error: %s needs itself, check the depends files\n", pkg);
        return 1;
    }
    snprintf(path, sizeof path, REPO "/%s/version", pkg);
    if (access(path, F_OK) != 0) {
        fprintf(stderr, "error: no recipe for %s\n", pkg);
        return 1;
    }

    snprintf(path, sizeof path, REPO "/%s/depends", pkg);
    FILE *f = fopen(path, "r");

    while (f != NULL && !failed && fgets(dep, sizeof dep, f) != NULL) {
        dep[strcspn(dep, " \t\n")] = '\0';
        if (dep[0] == '\0')
            continue;
        snprintf(path, sizeof path, "%s" DB "/%s/version", get_root(), dep);
        if (access(path, F_OK) != 0 || has(asked, dep))
            failed = add(dep, asked, depth + 1);
    }
    if (f != NULL)
        fclose(f);
    if (!failed)
        plan[count++] = strdup(pkg);
    return failed;
}

int main(int argc, char *argv[])
{
    char *simple[] = { "list", "outdated", "search", "info", "files", "owns", "upgrade", "build", "fetch", "verify" };
    char path[4096];

    if (argc > 2 && strcmp(argv[1], "install") == 0) {
        for (int i = 2; i < argc; i++)
            if (add(argv[i], argv + 2, 0) != 0)
                return 1;
        printf("plan:");
        for (int i = 0; i < count; i++)
            printf(" %s", plan[i]);
        printf("\n");
        fflush(stdout);

        for (int i = 0; i < count; i++)
            if (install(plan[i]) != 0)
                return 1;
        return 0;
    }

    if (argc > 2 && strcmp(argv[1], "lamp-remove") == 0) {
        setenv("EMPEROR_FORCE", "1", 1);
        argv[1] = "remove";
    }

    if (argc > 2 && strcmp(argv[1], "remove") == 0) {
        for (int i = 2; i < argc; i++) {
            char *delete[] = { "emperor-remove", argv[i], NULL };

            if (run(delete) != 0)
                return 1;
        }
        return 0;
    }

    if (argc == 2 && strcmp(argv[1], "version") == 0) {
        puts("emperor " VERSION);
        return 0;
    }

    for (int i = 0; argc > 1 && i < 10; i++) {
        if (strcmp(argv[1], simple[i]) == 0) {
            snprintf(path, sizeof path, "emperor-%s", argv[1]);
            argv[1] = path;
            return run(argv + 1);
        }
    }

    fprintf(stderr, "usage: emperor install|remove|lamp-remove|info|files|search|owns NAME...\n");
    fprintf(stderr, "       emperor list|outdated|upgrade|version\n");
    fprintf(stderr, "       emperor build PKG | fetch URL | verify FILE SHA256\n");
    return 1;
}
