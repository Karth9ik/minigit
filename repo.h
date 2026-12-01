#ifndef REPO_H
#define REPO_H

#define MINIGIT_DIR     ".minigit"
#define COMMITS_DIR     ".minigit/commits"
#define STAGE_FILE      ".minigit/STAGE"
#define HEAD_FILE       ".minigit/HEAD"
#define INDEX_FILE      ".minigit/INDEX"

int  repo_init(void);
int  repo_exists(void);
void repo_get_path(char *out, const char *rel);

#endif /* REPO_H */
