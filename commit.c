#include "commit.h"
#include "repo.h"
#include "utils.h"
#include "stage.h"
#include <stdio.h>
#include <stdlib.h>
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

int commit_get_head(char *hash_out) {
    char *data = NULL;
    size_t len = 0;
    if (read_file(HEAD_FILE, &data, &len) != 0) {
        strcpy(hash_out, "none");
        return -1;
    }
    /* Strip newline */
    strncpy(hash_out, data, 64);
    hash_out[63] = '\0';
    for (int i = (int)strlen(hash_out) - 1; i >= 0; i--) {
        if (hash_out[i] == '\n' || hash_out[i] == '\r' || hash_out[i] == ' ')
            hash_out[i] = '\0';
        else break;
    }
    free(data);
    return 0;
}

int commit_set_head(const char *hash) {
    char buf[70];
    snprintf(buf, sizeof(buf), "%s\n", hash);
    return write_file(HEAD_FILE, buf, strlen(buf));
}

int commit_exists(const char *hash) {
    char path[600];
    snprintf(path, sizeof(path), "%s/%s/message", COMMITS_DIR, hash);
    return file_exists(path);
}

int commit_create(const char *message) {
    if (!repo_exists()) {
        fprintf(stderr, "error: not a minigit repository. Run 'minigit init' first.\n");
        return -1;
    }

    static char staged[256][512];
    int count = 0;
    stage_list(staged, &count);
    if (count == 0) {
        printf("nothing to commit, working tree clean\n");
        return -1;
    }

    char parent[64];
    commit_get_head(parent);

    char timestamp[32];
    get_timestamp(timestamp, sizeof(timestamp));

    /* Build hash input: message + timestamp + parent + all entries */
    char hash_input[8192] = {0};
    strncat(hash_input, message, sizeof(hash_input) - strlen(hash_input) - 1);
    strncat(hash_input, timestamp, sizeof(hash_input) - strlen(hash_input) - 1);
    strncat(hash_input, parent, sizeof(hash_input) - strlen(hash_input) - 1);
    for (int i = 0; i < count; i++) {
        strncat(hash_input, staged[i], sizeof(hash_input) - strlen(hash_input) - 1);
    }

    char hash[41];
    compute_sha1(hash_input, strlen(hash_input), hash);

    /* Create commit directory */
    char commit_dir[256], files_dir[300];
    snprintf(commit_dir, sizeof(commit_dir), "%s/%s", COMMITS_DIR, hash);
    snprintf(files_dir, sizeof(files_dir), "%s/files", commit_dir);

    if (make_dir(commit_dir) != 0) return -1;
    if (make_dir(files_dir) != 0) return -1;

    /* Write metadata */
    char path[512];
    snprintf(path, sizeof(path), "%s/message", commit_dir);
    write_file(path, message, strlen(message));

    snprintf(path, sizeof(path), "%s/timestamp", commit_dir);
    write_file(path, timestamp, strlen(timestamp));

    snprintf(path, sizeof(path), "%s/parent", commit_dir);
    write_file(path, parent, strlen(parent));

    /* Copy staged files and build manifest */
    char manifest[16384] = {0};
    for (int i = 0; i < count; i++) {
        char filepath[512] = {0}, fhash[128] = {0};
        sscanf(staged[i], "%511[^\t]\t%127s", filepath, fhash);

        /* Get basename */
        const char *base = strrchr(filepath, '/');
        if (!base) base = strrchr(filepath, '\\');
        if (!base) base = filepath; else base++;

        char dst[512];
        snprintf(dst, sizeof(dst), "%s/%s", files_dir, base);
        copy_file(filepath, dst);

        strncat(manifest, staged[i], sizeof(manifest) - strlen(manifest) - 1);
        strncat(manifest, "\n", sizeof(manifest) - strlen(manifest) - 1);
    }

    snprintf(path, sizeof(path), "%s/manifest", commit_dir);
    write_file(path, manifest, strlen(manifest));

    commit_set_head(hash);
    stage_clear();

    printf("commit %s\n    %s\n", hash, message);
    return 0;
}

int commit_log(void) {
    if (!repo_exists()) {
        fprintf(stderr, "error: not a minigit repository.\n");
        return -1;
    }

    char hash[64];
    commit_get_head(hash);

    if (strcmp(hash, "none") == 0) {
        printf("No commits yet.\n");
        return 0;
    }

    while (strcmp(hash, "none") != 0) {
        char path[512];
        char *msg = NULL, *ts = NULL, *parent = NULL;
        size_t l;

        snprintf(path, sizeof(path), "%s/%s/message", COMMITS_DIR, hash);
        read_file(path, &msg, &l);

        snprintf(path, sizeof(path), "%s/%s/timestamp", COMMITS_DIR, hash);
        read_file(path, &ts, &l);

        snprintf(path, sizeof(path), "%s/%s/parent", COMMITS_DIR, hash);
        read_file(path, &parent, &l);

        /* Strip trailing whitespace */
        if (msg) for (int i = (int)strlen(msg)-1; i >= 0 && (msg[i]=='\n'||msg[i]=='\r'); i--) msg[i]='\0';
        if (ts)  for (int i = (int)strlen(ts)-1;  i >= 0 && (ts[i]=='\n'||ts[i]=='\r');   i--) ts[i]='\0';
        if (parent) for (int i = (int)strlen(parent)-1; i >= 0 && (parent[i]=='\n'||parent[i]=='\r'); i--) parent[i]='\0';

        printf("commit %s\nDate:   %s\n\n    %s\n\n", hash, ts ? ts : "?", msg ? msg : "?");

        strncpy(hash, parent ? parent : "none", 63);
        hash[63] = '\0';

        free(msg); free(ts); free(parent);
    }
    return 0;
}

int commit_read_manifest(const char *hash, char entries[][512], int *count) {
    *count = 0;
    char path[512];
    snprintf(path, sizeof(path), "%s/%s/manifest", COMMITS_DIR, hash);
    char *data = NULL;
    size_t len = 0;
    if (read_file(path, &data, &len) != 0) return -1;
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
