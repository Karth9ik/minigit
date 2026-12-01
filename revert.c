#include "revert.h"
#include "commit.h"
#include "utils.h"
#include "repo.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int revert_to_commit(const char *hash) {
    if (!repo_exists()) {
        fprintf(stderr, "error: not a minigit repository.\n");
        return -1;
    }
    if (!commit_exists(hash)) {
        fprintf(stderr, "error: commit not found: %s\n", hash);
        return -1;
    }

    static char manifest[256][512];
    int count = 0;
    if (commit_read_manifest(hash, manifest, &count) != 0) {
        fprintf(stderr, "error: cannot read commit manifest.\n");
        return -1;
    }

    for (int i = 0; i < count; i++) {
        char filepath[512] = {0};
        sscanf(manifest[i], "%511[^\t]", filepath);

        const char *base = strrchr(filepath, '/');
        if (!base) base = strrchr(filepath, '\\');
        if (!base) base = filepath; else base++;

        char src[512];
        snprintf(src, sizeof(src), ".minigit/commits/%s/files/%s", hash, base);

        if (copy_file(src, filepath) == 0) {
            printf("restored: %s\n", filepath);
        } else {
            fprintf(stderr, "warning: could not restore %s\n", filepath);
        }
    }

    commit_set_head(hash);
    printf("\nReverted to commit %s\n", hash);
    return 0;
}
