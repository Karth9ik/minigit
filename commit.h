#ifndef COMMIT_H
#define COMMIT_H

int commit_create(const char *message);
int commit_log(void);
int commit_exists(const char *hash);
int commit_read_manifest(const char *hash, char entries[][512], int *count);
int commit_get_head(char *hash_out);
int commit_set_head(const char *hash);

#endif /* COMMIT_H */
