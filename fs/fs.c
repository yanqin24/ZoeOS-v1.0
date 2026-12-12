#include "fs.h"
#include "../lib/string.h"
#include "../drivers/screen.h"

static fs_node_t nodes[FS_MAX_NODES];
static int root_idx = 0;

static int alloc_node(void) {
    int i;
    for (i = 0; i < FS_MAX_NODES; i++) {
        if (!nodes[i].used) {
            memset(&nodes[i], 0, sizeof(fs_node_t));
            nodes[i].used = 1;
            nodes[i].parent = -1;
            return i;
        }
    }
    return FS_ERR_FULL;
}

static int find_child(int parent, const char* name) {
    int i;
    for (i = 0; i < FS_MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent == parent &&
            strcmp(nodes[i].name, name) == 0) {
            return i;
        }
    }
    return FS_ERR_NOT_FOUND;
}

static int dir_is_empty(int dir_idx) {
    int i;
    for (i = 0; i < FS_MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent == dir_idx)
            return 0;
    }
    return 1;
}

/* Split path into parent directory index and final name component.
 * path may be "name" or "dir/name" or "a/b/name".
 * On success: *parent_out = parent index, name copied into name_out.
 */
static int split_path(const char* path, int* parent_out, char* name_out) {
    char tmp[FS_PATH_MAX];
    char* slash;
    int parent;

    if (!path || path[0] == '\0')
        return FS_ERR_INVALID;

    if (strlen(path) >= FS_PATH_MAX)
        return FS_ERR_INVALID;

    strcpy(tmp, path);

    /* strip trailing slash (except bare "/") */
    {
        size_t len = strlen(tmp);
        while (len > 1 && tmp[len - 1] == '/') {
            tmp[len - 1] = '\0';
            len--;
        }
    }

    slash = NULL;
    {
        char* p = tmp;
        while (*p) {
            if (*p == '/') slash = p;
            p++;
        }
    }

    if (!slash) {
        /* bare name under root */
        if (strlen(tmp) == 0 || strlen(tmp) >= FS_NAME_MAX)
            return FS_ERR_INVALID;
        strcpy(name_out, tmp);
        *parent_out = root_idx;
        return FS_OK;
    }

    *slash = '\0';
    if (slash[1] == '\0')
        return FS_ERR_INVALID;

    if (strlen(slash + 1) >= FS_NAME_MAX)
        return FS_ERR_INVALID;

    strcpy(name_out, slash + 1);

    if (tmp[0] == '\0') {
        /* path like "/name" — treat as root */
        parent = root_idx;
    } else {
        parent = fs_resolve(tmp);
        if (parent < 0) return parent;
        if (nodes[parent].type != FS_TYPE_DIR)
            return FS_ERR_NOT_DIR;
    }

    *parent_out = parent;
    return FS_OK;
}

int fs_resolve(const char* path) {
    char tmp[FS_PATH_MAX];
    char* token;
    char* save;
    int cur;

    if (!path || path[0] == '\0' || strcmp(path, "/") == 0 ||
        strcmp(path, ".") == 0) {
        return root_idx;
    }

    if (strlen(path) >= FS_PATH_MAX)
        return FS_ERR_INVALID;

    strcpy(tmp, path);

    /* strip leading/trailing slashes for tokenization */
    {
        size_t len = strlen(tmp);
        while (len > 1 && tmp[len - 1] == '/') {
            tmp[len - 1] = '\0';
            len--;
        }
    }

    cur = root_idx;
    token = tmp;
    if (*token == '/') token++;

    while (*token) {
        save = token;
        while (*token && *token != '/') token++;
        if (*token == '/') {
            *token = '\0';
            token++;
        }

        if (save[0] == '\0' || strcmp(save, ".") == 0)
            continue;

        if (strcmp(save, "..") == 0) {
            if (nodes[cur].parent >= 0)
                cur = nodes[cur].parent;
            continue;
        }

        {
            int child = find_child(cur, save);
            if (child < 0) return FS_ERR_NOT_FOUND;
            cur = child;
        }
    }

    return cur;
}

void fs_init(void) {
    int i;
    int readme, docs, hello;

    for (i = 0; i < FS_MAX_NODES; i++) {
        memset(&nodes[i], 0, sizeof(fs_node_t));
        nodes[i].used = 0;
        nodes[i].parent = -1;
    }

    root_idx = alloc_node();
    nodes[root_idx].type = FS_TYPE_DIR;
    strcpy(nodes[root_idx].name, "/");
    nodes[root_idx].parent = -1;

    /* Demo tree:
     *   /
     *   ├── welcome.txt
     *   ├── notes.txt
     *   └── docs/
     */
    readme = alloc_node();
    nodes[readme].type = FS_TYPE_FILE;
    strcpy(nodes[readme].name, "welcome.txt");
    nodes[readme].parent = root_idx;
    strcpy(nodes[readme].content, "Welcome to ZoeOS!");
    nodes[readme].content_len = (int)strlen(nodes[readme].content);

    hello = alloc_node();
    nodes[hello].type = FS_TYPE_FILE;
    strcpy(nodes[hello].name, "notes.txt");
    nodes[hello].parent = root_idx;
    strcpy(nodes[hello].content, "Hello from ZoeOS filesystem.");
    nodes[hello].content_len = (int)strlen(nodes[hello].content);

    docs = alloc_node();
    nodes[docs].type = FS_TYPE_DIR;
    strcpy(nodes[docs].name, "docs");
    nodes[docs].parent = root_idx;
}

int fs_list(const char* path) {
    int dir;
    int i;
    int count = 0;

    dir = fs_resolve(path ? path : "");
    if (dir < 0) return dir;
    if (nodes[dir].type != FS_TYPE_DIR) return FS_ERR_NOT_DIR;

    for (i = 0; i < FS_MAX_NODES; i++) {
        if (nodes[i].used && nodes[i].parent == dir) {
            if (nodes[i].type == FS_TYPE_DIR) {
                kprint_colored("[DIR]  ", CYAN_ON_BLACK);
            } else {
                kprint_colored("[FILE] ", GREEN_ON_BLACK);
            }
            kprint(nodes[i].name);
            kprint("\n");
            count++;
        }
    }

    if (count == 0)
        kprint("(empty)\n");

    return FS_OK;
}

int fs_create(const char* path) {
    int parent;
    char name[FS_NAME_MAX];
    int idx;
    int err;

    err = split_path(path, &parent, name);
    if (err < 0) return err;

    if (find_child(parent, name) >= 0)
        return FS_ERR_EXISTS;

    idx = alloc_node();
    if (idx < 0) return idx;

    nodes[idx].type = FS_TYPE_FILE;
    strcpy(nodes[idx].name, name);
    nodes[idx].parent = parent;
    nodes[idx].content[0] = '\0';
    nodes[idx].content_len = 0;
    return FS_OK;
}

int fs_mkdir(const char* path) {
    int parent;
    char name[FS_NAME_MAX];
    int idx;
    int err;

    err = split_path(path, &parent, name);
    if (err < 0) return err;

    if (find_child(parent, name) >= 0)
        return FS_ERR_EXISTS;

    idx = alloc_node();
    if (idx < 0) return idx;

    nodes[idx].type = FS_TYPE_DIR;
    strcpy(nodes[idx].name, name);
    nodes[idx].parent = parent;
    return FS_OK;
}

int fs_rename(const char* path, const char* new_name) {
    int idx;
    int parent;

    if (!new_name || new_name[0] == '\0')
        return FS_ERR_INVALID;
    if (strchr(new_name, '/') != NULL)
        return FS_ERR_INVALID;
    if (strlen(new_name) >= FS_NAME_MAX)
        return FS_ERR_INVALID;

    idx = fs_resolve(path);
    if (idx < 0) return idx;
    if (idx == root_idx) return FS_ERR_IS_ROOT;

    parent = nodes[idx].parent;
    if (find_child(parent, new_name) >= 0)
        return FS_ERR_EXISTS;

    strcpy(nodes[idx].name, new_name);
    return FS_OK;
}

int fs_move(const char* path, const char* dest_dir) {
    int idx;
    int dest;

    idx = fs_resolve(path);
    if (idx < 0) return idx;
    if (idx == root_idx) return FS_ERR_IS_ROOT;

    dest = fs_resolve(dest_dir);
    if (dest < 0) return dest;
    if (nodes[dest].type != FS_TYPE_DIR)
        return FS_ERR_NOT_DIR;

    /* Prevent moving a directory into itself or a descendant */
    if (nodes[idx].type == FS_TYPE_DIR) {
        int walk = dest;
        while (walk >= 0) {
            if (walk == idx) return FS_ERR_INVALID;
            walk = nodes[walk].parent;
        }
    }

    if (find_child(dest, nodes[idx].name) >= 0)
        return FS_ERR_EXISTS;

    nodes[idx].parent = dest;
    return FS_OK;
}

int fs_delete(const char* path) {
    int idx;

    idx = fs_resolve(path);
    if (idx < 0) return idx;
    if (idx == root_idx) return FS_ERR_IS_ROOT;

    if (nodes[idx].type == FS_TYPE_DIR && !dir_is_empty(idx))
        return FS_ERR_NOT_EMPTY;

    nodes[idx].used = 0;
    return FS_OK;
}

int fs_read(const char* path, char* out, size_t out_size) {
    int idx;

    if (!out || out_size == 0) return FS_ERR_INVALID;

    idx = fs_resolve(path);
    if (idx < 0) return idx;
    if (nodes[idx].type != FS_TYPE_FILE) return FS_ERR_NOT_FILE;

    if ((size_t)nodes[idx].content_len + 1 > out_size)
        return FS_ERR_CONTENT;

    memcpy(out, nodes[idx].content, (size_t)nodes[idx].content_len);
    out[nodes[idx].content_len] = '\0';
    return FS_OK;
}

int fs_write(const char* path, const char* text) {
    int idx;
    size_t len;

    if (!text) return FS_ERR_INVALID;

    idx = fs_resolve(path);
    if (idx < 0) return idx;
    if (nodes[idx].type != FS_TYPE_FILE) return FS_ERR_NOT_FILE;

    len = strlen(text);
    if (len >= FS_CONTENT_MAX) return FS_ERR_CONTENT;

    memcpy(nodes[idx].content, text, len);
    nodes[idx].content[len] = '\0';
    nodes[idx].content_len = (int)len;
    return FS_OK;
}

const char* fs_strerror(int err) {
    switch (err) {
        case FS_OK:            return "OK";
        case FS_ERR_NOT_FOUND: return "File or directory not found";
        case FS_ERR_EXISTS:    return "Name already exists";
        case FS_ERR_FULL:      return "File system capacity exceeded";
        case FS_ERR_CONTENT:   return "File content exceeds storage capacity";
        case FS_ERR_NOT_EMPTY: return "Directory is not empty";
        case FS_ERR_INVALID:   return "Invalid path or argument";
        case FS_ERR_NOT_DIR:   return "Not a directory";
        case FS_ERR_NOT_FILE:  return "Not a file";
        case FS_ERR_IS_ROOT:   return "Cannot modify root directory";
        default:               return "Unknown error";
    }
}
