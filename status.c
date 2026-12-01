#include "status.h"
#include "stage.h"
#include "commit.h"
#include "utils.h"
#include "repo.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

int status_show(void) {
    if (!repo_exists()) {
        fprintf(stderr, "error: not a minigit repository.\n");
        return -1;
    }

    printf("On branch main\n\n");

    static char staged[256][512];
    int staged_count = 0;
    stage_list(staged, &staged_count);

    char head[64];
    commit_get_head(head);

    static char committed[256][512];
    int comm_count = 0;
    int has_head = (strcmp(head, "none") != 0);
    if (has_head) {
        commit_read_manifest(head, committed, &comm_count);
    }

    /* Show staged files */
    if (staged_count > 0) {
        printf("Changes to be committed:\n");
        printf("  (use \"minigit commit -m <msg>\" to commit)\n\n");
        for (int i = 0; i < staged_count; i++) {
            char fp[512] = {0};
            sscanf(staged[i], "%511[^\t]", fp);

            /* Is it new or modified? */
            int in_head = 0;
            for (int j = 0; j < comm_count; j++) {
                char cfp[512] = {0};
                sscanf(committed[j], "%511[^\t]", cfp);
                if (strcmp(fp, cfp) == 0) { in_head = 1; break; }
            }
            printf("\t%s:   %s\n", in_head ? "modified " : "new file ", fp);
        }
        printf("\n");
    }

    /* Show unstaged changes (files in HEAD but not staged, with differing hash) */
    if (has_head) {
        int unstaged_count = 0;
        char unstaged_files[256][512];

        for (int j = 0; j < comm_count; j++) {
            char cfp[512] = {0}, chash[128] = {0};
            sscanf(committed[j], "%511[^\t]\t%127s", cfp, chash);

            /* Skip if already staged */
            int in_stage = 0;
            for (int k = 0; k < staged_count; k++) {
                char sfp[512] = {0};
                sscanf(staged[k], "%511[^\t]", sfp);
                if (strcmp(sfp, cfp) == 0) { in_stage = 1; break; }
            }
            if (in_stage) continue;

            if (!file_exists(cfp)) {
                strncpy(unstaged_files[unstaged_count++], cfp, 511);
                continue;
            }

            char *content = NULL;
            size_t clen = 0;
            read_file(cfp, &content, &clen);
            char cur_hash[41];
            compute_sha1(content, clen, cur_hash);
            free(content);

            if (strcmp(cur_hash, chash) != 0) {
                strncpy(unstaged_files[unstaged_count++], cfp, 511);
            }
        }

        if (unstaged_count > 0) {
            printf("Changes not staged for commit:\n");
            printf("  (use \"minigit add <file>\" to stage)\n\n");
            for (int i = 0; i < unstaged_count; i++) {
                printf("\tmodified:   %s\n", unstaged_files[i]);
            }
            printf("\n");
        }
    }

    if (staged_count == 0) {
        printf("nothing to commit, working tree clean\n");
    }

    return 0;
}
