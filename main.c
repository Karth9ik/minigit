#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "repo.h"
#include "stage.h"
#include "commit.h"
#include "diff.h"
#include "revert.h"
#include "status.h"

static void print_usage(void) {
    printf("Usage: minigit <command> [args]\n\n");
    printf("Commands:\n");
    printf("  init                        Initialize a new repository\n");
    printf("  add <file>                  Stage a file for commit\n");
    printf("  commit -m <message>         Create a commit\n");
    printf("  status                      Show working tree status\n");
    printf("  log                         Show commit history\n");
    printf("  diff <hash1> <hash2>        Diff between two commits\n");
    printf("  diff --working <file>       Diff working file vs last commit\n");
    printf("  revert <hash>               Revert working directory to a commit\n");
    printf("\nExamples:\n");
    printf("  minigit init\n");
    printf("  minigit add hello.c\n");
    printf("  minigit commit -m \"initial commit\"\n");
    printf("  minigit log\n");
    printf("  minigit diff abc123 def456\n");
    printf("  minigit diff --working hello.c\n");
    printf("  minigit revert abc123\n");
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage();
        return 0;
    }

    const char *cmd = argv[1];

    /* init */
    if (strcmp(cmd, "init") == 0) {
        return repo_init() == 0 ? 0 : 1;
    }

    /* add <file> */
    if (strcmp(cmd, "add") == 0) {
        if (argc < 3) {
            fprintf(stderr, "usage: minigit add <file>\n");
            return 1;
        }
        if (!repo_exists()) {
            fprintf(stderr, "error: not a minigit repository. Run 'minigit init' first.\n");
            return 1;
        }
        return stage_add(argv[2]) == 0 ? 0 : 1;
    }

    /* commit -m "message" */
    if (strcmp(cmd, "commit") == 0) {
        if (argc < 4 || strcmp(argv[2], "-m") != 0) {
            fprintf(stderr, "usage: minigit commit -m <message>\n");
            return 1;
        }
        return commit_create(argv[3]) == 0 ? 0 : 1;
    }

    /* status */
    if (strcmp(cmd, "status") == 0) {
        return status_show() == 0 ? 0 : 1;
    }

    /* log */
    if (strcmp(cmd, "log") == 0) {
        return commit_log() == 0 ? 0 : 1;
    }

    /* diff */
    if (strcmp(cmd, "diff") == 0) {
        if (argc < 3) {
            fprintf(stderr, "usage: minigit diff <hash1> <hash2>\n");
            fprintf(stderr, "       minigit diff --working <file>\n");
            return 1;
        }
        if (strcmp(argv[2], "--working") == 0) {
            if (argc < 4) {
                fprintf(stderr, "usage: minigit diff --working <file>\n");
                return 1;
            }
            if (!repo_exists()) {
                fprintf(stderr, "error: not a minigit repository.\n");
                return 1;
            }
            return diff_working(argv[3]) == 0 ? 0 : 1;
        }
        if (argc < 4) {
            fprintf(stderr, "usage: minigit diff <hash1> <hash2>\n");
            return 1;
        }
        if (!repo_exists()) {
            fprintf(stderr, "error: not a minigit repository.\n");
            return 1;
        }
        return diff_commits(argv[2], argv[3]) == 0 ? 0 : 1;
    }

    /* revert */
    if (strcmp(cmd, "revert") == 0) {
        if (argc < 3) {
            fprintf(stderr, "usage: minigit revert <commit-hash>\n");
            return 1;
        }
        return revert_to_commit(argv[2]) == 0 ? 0 : 1;
    }

    fprintf(stderr, "minigit: unknown command '%s'\n\n", cmd);
    print_usage();
    return 1;
}
