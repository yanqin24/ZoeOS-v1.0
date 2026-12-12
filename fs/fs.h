#ifndef ZOEOS_FS_H
#define ZOEOS_FS_H

#include "../lib/types.h"

#define FS_MAX_NODES      64
#define FS_NAME_MAX       28
#define FS_CONTENT_MAX    256
#define FS_PATH_MAX       128

#define FS_TYPE_FILE      1
#define FS_TYPE_DIR       2

#define FS_OK             0
#define FS_ERR_NOT_FOUND  (-1)
#define FS_ERR_EXISTS     (-2)
#define FS_ERR_FULL       (-3)
#define FS_ERR_CONTENT    (-4)
#define FS_ERR_NOT_EMPTY  (-5)
#define FS_ERR_INVALID    (-6)
#define FS_ERR_NOT_DIR    (-7)
#define FS_ERR_NOT_FILE   (-8)
#define FS_ERR_IS_ROOT    (-9)

typedef struct fs_node {
    int      used;
    int      type;              /* FS_TYPE_FILE or FS_TYPE_DIR */
    char     name[FS_NAME_MAX];
    int      parent;            /* index of parent dir, -1 for root */
    char     content[FS_CONTENT_MAX];
    int      content_len;
} fs_node_t;

void fs_init(void);

/* Resolve a path relative to root. Returns node index or error. */
int  fs_resolve(const char* path);

/* List children of a directory (path empty or "." => root). */
int  fs_list(const char* path);

/* Create a regular file at path (name only under parent, or parent/name). */
int  fs_create(const char* path);

/* Create a directory. */
int  fs_mkdir(const char* path);

/* Rename a node (new name must be a bare name in the same directory). */
int  fs_rename(const char* path, const char* new_name);

/* Move a node into a destination directory. */
int  fs_move(const char* path, const char* dest_dir);

/* Delete a file or empty directory. */
int  fs_delete(const char* path);

/* Read file contents into out buffer (null-terminated). */
int  fs_read(const char* path, char* out, size_t out_size);

/* Write text into a file (overwrites). */
int  fs_write(const char* path, const char* text);

const char* fs_strerror(int err);

#endif
