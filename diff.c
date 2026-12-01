#include "diff.h"
#include "commit.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINES 2048
#define MAX_LINE_LEN 1024

static int split_lines(char *text, char lines[][MAX_LINE_LEN], int max) {
    int count = 0;
    char *p = text;
    while (*p && count < max) {
        char *nl = strchr(p, '\n');
        size_t len = nl ? (size_t)(nl - p) : strlen(p);
        if (len >= MAX_LINE_LEN) len = MAX_LINE_LEN - 1;
        strncpy(lines[count], p, len);
        lines[count][len] = '\0';
        count++;
        if (!nl) break;
        p = nl + 1;
    }
    return count;
}

static void show_diff_lines(char lines1[][MAX_LINE_LEN], int n1,
                             char lines2[][MAX_LINE_LEN], int n2) {
    int i = 0, j = 0;
    while (i < n1 || j < n2) {
        if (i < n1 && j < n2) {
            if (strcmp(lines1[i], lines2[j]) == 0) {
                printf("  %s\n", lines1[i]);
                i++; j++;
            } else {
                printf("- %s\n", lines1[i++]);
                printf("+ %s\n", lines2[j++]);
            }
        } else if (i < n1) {
            printf("- %s\n", lines1[i++]);
        } else {
            printf("+ %s\n", lines2[j++]);
        }
    }
}

int diff_commits(const char *hash1, const char *hash2) {
    if (!commit_exists(hash1)) {
        fprintf(stderr, "error: commit not found: %s\n", hash1);
        return -1;
    }
    if (!commit_exists(hash2)) {
        fprintf(stderr, "error: commit not found: %s\n", hash2);
        return -1;
    }

    static char m1[256][512], m2[256][512];
    int c1 = 0, c2 = 0;
    commit_read_manifest(hash1, m1, &c1);
    commit_read_manifest(hash2, m2, &c2);

    printf("diff %s..%s\n", hash1, hash2);

    for (int i = 0; i < c1; i++) {
        char fp1[512] = {0}, fh1[128] = {0};
        sscanf(m1[i], "%511[^\t]\t%127s", fp1, fh1);

        const char *base1 = strrchr(fp1, '/');
        if (!base1) base1 = strrchr(fp1, '\\');
        if (!base1) base1 = fp1; else base1++;

        /* Find in m2 */
        int found = 0;
        for (int j = 0; j < c2; j++) {
            char fp2[512] = {0}, fh2[128] = {0};
            sscanf(m2[j], "%511[^\t]\t%127s", fp2, fh2);

            const char *base2 = strrchr(fp2, '/');
            if (!base2) base2 = strrchr(fp2, '\\');
            if (!base2) base2 = fp2; else base2++;

            if (strcmp(base1, base2) == 0) {
                found = 1;
                if (strcmp(fh1, fh2) == 0) {
                    printf("--- %s: unchanged\n", fp1);
                } else {
                    printf("--- a/%s\n+++ b/%s\n", fp1, fp2);

                    char path_a[512], path_b[512];
                    snprintf(path_a, sizeof(path_a), ".minigit/commits/%s/files/%s", hash1, base1);
                    snprintf(path_b, sizeof(path_b), ".minigit/commits/%s/files/%s", hash2, base2);

                    char *data_a = NULL, *data_b = NULL;
                    size_t la, lb;
                    read_file(path_a, &data_a, &la);
                    read_file(path_b, &data_b, &lb);

                    static char lines_a[MAX_LINES][MAX_LINE_LEN];
                    static char lines_b[MAX_LINES][MAX_LINE_LEN];
                    int na = data_a ? split_lines(data_a, lines_a, MAX_LINES) : 0;
                    int nb = data_b ? split_lines(data_b, lines_b, MAX_LINES) : 0;

                    show_diff_lines(lines_a, na, lines_b, nb);
                    free(data_a); free(data_b);
                }
                break;
            }
        }
        if (!found) {
            printf("--- %s (removed in %s)\n", fp1, hash2);
        }
    }

    /* Files only in m2 */
    for (int j = 0; j < c2; j++) {
        char fp2[512] = {0};
        sscanf(m2[j], "%511[^\t]", fp2);
        const char *base2 = strrchr(fp2, '/');
        if (!base2) base2 = strrchr(fp2, '\\');
        if (!base2) base2 = fp2; else base2++;

        int found = 0;
        for (int i = 0; i < c1; i++) {
            char fp1[512] = {0};
            sscanf(m1[i], "%511[^\t]", fp1);
            const char *base1 = strrchr(fp1, '/');
            if (!base1) base1 = strrchr(fp1, '\\');
            if (!base1) base1 = fp1; else base1++;
            if (strcmp(base1, base2) == 0) { found = 1; break; }
        }
        if (!found) printf("+++ %s (added in %s)\n", fp2, hash2);
    }

    return 0;
}

int diff_working(const char *filepath) {
    char head[64];
    commit_get_head(head);
    if (strcmp(head, "none") == 0) {
        fprintf(stderr, "error: no commits yet.\n");
        return -1;
    }

    static char manifest[256][512];
    int count = 0;
    commit_read_manifest(head, manifest, &count);

    const char *base = strrchr(filepath, '/');
    if (!base) base = strrchr(filepath, '\\');
    if (!base) base = filepath; else base++;

    int found = 0;
    for (int i = 0; i < count; i++) {
        char fp[512] = {0};
        sscanf(manifest[i], "%511[^\t]", fp);
        const char *b = strrchr(fp, '/');
        if (!b) b = strrchr(fp, '\\');
        if (!b) b = fp; else b++;
        if (strcmp(b, base) == 0) { found = 1; break; }
    }

    if (!found) {
        fprintf(stderr, "error: file not in last commit: %s\n", filepath);
        return -1;
    }

    char committed_path[512];
    snprintf(committed_path, sizeof(committed_path),
             ".minigit/commits/%s/files/%s", head, base);

    char *committed = NULL, *working = NULL;
    size_t lc, lw;

    if (read_file(committed_path, &committed, &lc) != 0) {
        fprintf(stderr, "error: cannot read committed version of %s\n", filepath);
        return -1;
    }
    if (read_file(filepath, &working, &lw) != 0) {
        fprintf(stderr, "error: cannot read working file: %s\n", filepath);
        free(committed);
        return -1;
    }

    printf("--- a/%s (committed)\n+++ b/%s (working)\n", filepath, filepath);

    static char lc_arr[MAX_LINES][MAX_LINE_LEN];
    static char lw_arr[MAX_LINES][MAX_LINE_LEN];
    int nc = split_lines(committed, lc_arr, MAX_LINES);
    int nw = split_lines(working, lw_arr, MAX_LINES);

    show_diff_lines(lc_arr, nc, lw_arr, nw);

    free(committed);
    free(working);
    return 0;
}
