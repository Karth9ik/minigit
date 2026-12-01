#ifndef STAGE_H
#define STAGE_H

int stage_add(const char *filepath);
int stage_list(char entries[][512], int *count);
int stage_clear(void);
int stage_is_empty(void);

#endif /* STAGE_H */
