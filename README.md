# MiniGit — CLI-Based Version Control in C

**Team:** Aura Penguins 3.0 (Group 61) | **Project #8**

A lightweight, Git-inspired version control system built in C (C99 standard). MiniGit supports repository initialization, file change tracking, staging, commits with messages, commit history traversal, line-by-line diffs, working tree status checks, and reverting to any past commit.

---

## Team & Contributions — Aura Penguins 3.0

| Member | Roll No. | Role & Contributions | Modules |
|--------|----------|----------------------|---------|
| **Karthik Nemani** *(Lead)* | `SE25UCSE055` | **Team Lead & Core Architect** — Designed overall `.minigit/` architecture, CLI argument parser & dispatcher, Commit/History engine (`commit_create`, `commit_log`, `HEAD` chain), Diff engine (`diff_commits`, `diff_working`), Revert system, and Build system | `main.c`, `commit.h/c`, `diff.h/c`, `revert.h/c`, `Makefile` |
| **M. Nihaal** | `SE25UARI153` | **Repository Initialization** — Implemented `.minigit/` and `commits/` folder creation, cross-platform directory handling, and repository checks | `repo.h/c` |
| **K. Srohith** | `SE25UARI115` | **Hashing & File Utilities** — Implemented 64-bit FNV-1a content hashing, binary file read/write, file copying, and timestamps | `utils.h/c` |
| **A. Parnika** | `SE25UARI106` | **Staging Area (Index)** — Implemented staging operations (`stage_add`, `stage_list`, `stage_clear`) and `.minigit/INDEX` tracking | `stage.h/c` |
| **Rutesh Chimakurti** | `SE25UARI104` | **Status Tracking & QA** — Implemented `status_show` (staged vs unstaged change detection), testing, and documentation | `status.h/c`, `README.md` |

---

## Architecture

| File | Role |
|------|------|
| `main.c` | Entry point — parses CLI args, dispatches commands |
| `repo.h/c` | Repository init, `.minigit/` directory management |
| `utils.h/c` | File I/O, FNV-1a hashing, timestamps, file copy |
| `stage.h/c` | Staging area (INDEX file) — add, list, clear |
| `commit.h/c` | Commit creation, manifest, HEAD tracking, history |
| `diff.h/c` | Line-by-line diff between commits or vs working file |
| `revert.h/c` | Restore working directory to any committed state |
| `status.h/c` | Show staged/unstaged changes |

### `.minigit/` Directory Layout

```
.minigit/
├── HEAD              ← current commit hash (or "none")
├── INDEX             ← staging area: "filepath\thash\n" per line
└── commits/
    └── <hash>/
        ├── message   ← commit message
        ├── timestamp ← "YYYY-MM-DD HH:MM:SS"
        ├── parent    ← parent commit hash (or "none")
        ├── manifest  ← "filepath\thash\n" per staged file
        └── files/    ← snapshots of committed files
            └── <basename>
```

---

## Build Instructions

### Prerequisites
- GCC (MinGW on Windows, or any C99-compatible compiler)
- GNU Make (optional, for `make`)

### Using Make
```sh
make
```

### Manual GCC (Windows)
```sh
gcc -Wall -Wextra -std=c99 -g -o minigit.exe main.c repo.c utils.c stage.c commit.c diff.c revert.c status.c
```

### Manual GCC (Linux/macOS)
```sh
gcc -Wall -Wextra -std=c99 -g -o minigit main.c repo.c utils.c stage.c commit.c diff.c revert.c status.c
```

---

## Usage

### Initialize a repository
```sh
minigit init
# Initialized empty minigit repository in .minigit/
```

### Stage a file
```sh
minigit add hello.c
# staged: hello.c
```

### Commit staged files
```sh
minigit commit -m "initial commit"
# commit a3f9c2d1...
#     initial commit
```

### Check status
```sh
minigit status
# On branch main
#
# Changes to be committed:
#         new file   hello.c
```

### View commit history
```sh
minigit log
# commit a3f9c2d1e5b7...
# Date:   2026-11-19 21:00:00
#
#     initial commit
```

### Diff two commits
```sh
minigit diff <hash1> <hash2>
```

### Diff working file vs last commit
```sh
minigit diff --working hello.c
# --- a/hello.c (committed)
# +++ b/hello.c (working)
#   #include <stdio.h>
# - int main() { return 0; }
# + int main() { printf("hi\n"); return 0; }
```

### Revert to a past commit
```sh
minigit revert <hash>
# restored: hello.c
# Reverted to commit <hash>
```

---

## End-to-End Workflow Example

```sh
minigit init
echo "v1" > notes.txt
minigit add notes.txt
minigit commit -m "version 1"

echo "v2" > notes.txt
minigit add notes.txt
minigit commit -m "version 2"

minigit log                        # see both commits
minigit diff <hash_v1> <hash_v2>   # see what changed
minigit revert <hash_v1>           # go back to v1
```

---

## Known Limitations

- No branching — only a single linear chain (HEAD)
- File snapshots are stored flat (by basename only — avoid same-named files in different dirs)
- No merge support
- Hash uses FNV-1a + time salt (not cryptographic SHA-1)
- Maximum 256 staged files per commit, 2048 lines per file for diff

---

## License

MIT
