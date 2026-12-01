#include "stage.h"
#include "repo.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int stage_add(const char *filepath) {
    if (!file_exists(filepath)) {
        fprintf(stderr, "error: file not found: %s\n", filepath);
        return -1;
    }

    char *content = NULL;
    size_t len = 0;
    if (read_file(filepath, &content, &len) != 0) {
        fprintf(stderr, "error: cannot read file: %s\n", filepath);
        return -1;
    }

    char hash[41];
    compute_sha1(content, len, hash);
    free(content);

    /* Read existing INDEX */
    char *index_data = NULL;
    size_t index_len = 0;
    read_file(INDEX_FILE, &index_data, &index_len); /* ok if missing */

    /* Build updated index, replacing or appending the entry */
    char new_index[65536] = {0};
    int found = 0;

    if (index_data) {
        char *line = strtok(index_data, "\n");
        while (line) {
            if (strlen(line) == 0) { line = strtok(NULL, "\n"); continue; }
            /* Extract filepath from line (before \t) */
            char lpath[512] = {0};
            sscanf(line, "%511[^\t]", lpath);
            if (strcmp(lpath, filepath) == 0) {
                /* Update this line */
                char updated[600];
                snprintf(updated, sizeof(updated), "%s\t%s\n", filepath, hash);
                strncat(new_index, updated, sizeof(new_index) - strlen(new_index) - 1);
                found = 1;
            } else {
                strncat(new_index, line, sizeof(new_index) - strlen(new_index) - 1);
                strncat(new_index, "\n", sizeof(new_index) - strlen(new_index) - 1);
            }
            line = strtok(NULL, "\n");
        }
        free(index_data);
    }

    if (!found) {
        char entry[600];
        snprintf(entry, sizeof(entry), "%s\t%s\n", filepath, hash);
        strncat(new_index, entry, sizeof(new_index) - strlen(new_index) - 1);
    }

    if (write_file(INDEX_FILE, new_index, strlen(new_index)) != 0) {
        fprintf(stderr, "error: cannot write INDEX\n");
        return -1;
    }

    printf("staged: %s\n", filepath);
    return 0;
}

int stage_list(char entries[][512], int *count) {
    *count = 0;
    char *data = NULL;
    size_t len = 0;
    if (read_file(INDEX_FILE, &data, &len) != 0) return 0;

    char *line = strtok(data, "\n");
    while (line && *count < 256) {
        if (strlen(line) > 0) {
            strncpy(entries[*count], line, 511);
            entries[*count][511] = '\0';
            (*count)++;
        }
        line = strtok(NULL, "\n");
    }
    free(data);
    return 0;
}

int stage_clear(void) {
    return write_file(INDEX_FILE, "", 0);
}

int stage_is_empty(void) {
    if (!file_exists(INDEX_FILE)) return 1;
    char *data = NULL;
    size_t len = 0;
    if (read_file(INDEX_FILE, &data, &len) != 0) return 1;
    int empty = 1;
    for (size_t i = 0; i < len; i++) {
        if (data[i] != '\n' && data[i] != '\r' && data[i] != ' ') {
            empty = 0;
            break;
        }
    }
    free(data);
    return empty;
}
