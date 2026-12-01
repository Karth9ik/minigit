#include "repo.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif

static int make_dir(const char *path) {
    if (MKDIR(path) != 0 && errno != EEXIST) {
        perror(path);
        return -1;
    }
    return 0;
}

int repo_init(void) {
    if (repo_exists()) {
        printf("minigit repository already exists in .minigit/\n");
        return 0;
    }
    if (make_dir(MINIGIT_DIR) != 0) return -1;
    if (make_dir(COMMITS_DIR) != 0) return -1;

    /* Create empty INDEX and HEAD */
    FILE *f = fopen(INDEX_FILE, "w");
    if (f) fclose(f);
    f = fopen(HEAD_FILE, "w");
    if (f) { fprintf(f, "none\n"); fclose(f); }

    printf("Initialized empty minigit repository in .minigit/\n");
    return 0;
}

int repo_exists(void) {
    struct stat st;
    return (stat(MINIGIT_DIR, &st) == 0 && (st.st_mode & S_IFDIR));
}

void repo_get_path(char *out, const char *rel) {
    snprintf(out, 512, "%s/%s", MINIGIT_DIR, rel);
}
