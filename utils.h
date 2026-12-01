#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

void compute_sha1(const char *data, size_t len, char out_hex[41]);
int  read_file(const char *path, char **out, size_t *out_len);
int  write_file(const char *path, const char *data, size_t len);
int  file_exists(const char *path);
void get_timestamp(char *buf, size_t len);
int  copy_file(const char *src, const char *dst);

#endif /* UTILS_H */
