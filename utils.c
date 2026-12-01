#include "utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>
#include <inttypes.h>

/* FNV-1a 64-bit hash extended to 40 hex chars */
void compute_sha1(const char *data, size_t len, char out_hex[41]) {
    uint64_t h1 = 14695981039346656037ULL;
    uint64_t h2 = 2166136261ULL;
    const unsigned char *p = (const unsigned char *)data;
    for (size_t i = 0; i < len; i++) {
        h1 ^= p[i];
        h1 *= 1099511628211ULL;
        h2 ^= p[i];
        h2 *= 16777619ULL;
    }
    /* Mix time for uniqueness */
    h2 ^= (uint64_t)time(NULL);
    h2 *= 1099511628211ULL;
    /* Format as 40-char hex: two 64-bit values give 32 hex chars, pad rest */
    /* Format as 40 hex chars: 16 + 16 + 8 = 40 */
    snprintf(out_hex, 41, "%016" PRIx64 "%016" PRIx64 "%08x",
             h1, h2,
             (unsigned int)((h1 ^ h2) & 0xFFFFFFFFU));
    out_hex[40] = '\0';
}

int read_file(const char *path, char **out, size_t *out_len) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz < 0) { fclose(f); return -1; }
    *out = (char *)malloc((size_t)sz + 1);
    if (!*out) { fclose(f); return -1; }
    size_t rd = fread(*out, 1, (size_t)sz, f);
    fclose(f);
    (*out)[rd] = '\0';
    if (out_len) *out_len = rd;
    return 0;
}

int write_file(const char *path, const char *data, size_t len) {
    FILE *f = fopen(path, "wb");
    if (!f) return -1;
    fwrite(data, 1, len, f);
    fclose(f);
    return 0;
}

int file_exists(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    fclose(f);
    return 1;
}

void get_timestamp(char *buf, size_t len) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(buf, len, "%Y-%m-%d %H:%M:%S", tm_info);
}

int copy_file(const char *src, const char *dst) {
    char *data = NULL;
    size_t len = 0;
    if (read_file(src, &data, &len) != 0) return -1;
    int r = write_file(dst, data, len);
    free(data);
    return r;
}
