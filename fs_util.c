#include "fs_util.h"

#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <strings.h>
#include <unistd.h>

// Recursively resolve a directory path to its actual-casing form.
// Returns malloc'd string or NULL if not found.
static char* resolve_dir_ci(const char* path) {
  // Directories "." and "" resolve trivially.
  if (!path[0] || (path[0] == '.' && path[1] == '\0'))
    return strdup(".");

  // Try exact stat first (fast path for already-correct paths).
  if (access(path, F_OK) == 0)
    return strdup(path);

  // Split at LAST slash.
  const char* slash = strrchr(path, '/');
  if (!slash) {
    // Single component: resolve inside ".".
    DIR* d = opendir(".");
    if (!d) return NULL;
    char* result = NULL;
    struct dirent* ent;
    while ((ent = readdir(d)) != NULL) {
      if (strcasecmp(ent->d_name, path) == 0) {
        result = strdup(ent->d_name);
        break;
      }
    }
    closedir(d);
    return result;
  }

  // Has a slash: resolve the parent dir first, then look up the component.
  size_t plen = (size_t)(slash - path);
  const char* comp = slash + 1;

  // Build parent path string.
  char* parent = (char*)malloc(plen + 1);
  if (!parent) return NULL;
  memcpy(parent, path, plen);
  parent[plen] = '\0';

  char* resolved_parent = resolve_dir_ci(parent);
  free(parent);
  if (!resolved_parent) return NULL;

  // Now scan the resolved parent for a case-insensitive match of comp.
  DIR* d = opendir(resolved_parent);
  if (!d) { free(resolved_parent); return NULL; }

  char* result = NULL;
  struct dirent* ent;
  while ((ent = readdir(d)) != NULL) {
    if (strcasecmp(ent->d_name, comp) == 0) {
      size_t rplen = strlen(resolved_parent);
      size_t blen = strlen(ent->d_name);
      // Treat "." as empty string for concatenation.
      if (rplen == 1 && resolved_parent[0] == '.') rplen = 0;
      result = (char*)malloc(rplen + 1 + blen + 1);
      if (result) {
        if (rplen) memcpy(result, resolved_parent, rplen);
        result[rplen] = '/';
        memcpy(result + rplen + 1, ent->d_name, blen + 1);
      }
      break;
    }
  }
  closedir(d);
  free(resolved_parent);
  return result;
}

FILE* openswe1r_fopen_ci(const char* path, const char* mode) {
  // Fast path: try the exact file.
  FILE* f = fopen(path, mode);
  if (f) return f;

  // Split at LAST slash to separate directory and filename.
  const char* slash = strrchr(path, '/');
  const char* base;
  if (slash) {
    // Build dir part as a null-terminated string.
    size_t dirlen = (size_t)(slash - path);
    char* dir = (char*)malloc(dirlen + 1);
    if (!dir) return NULL;
    memcpy(dir, path, dirlen);
    dir[dirlen] = '\0';

    char* real_dir = resolve_dir_ci(dir);
    free(dir);

    if (!real_dir) return NULL;

    // We have the real directory path; now find the right-cased filename inside it.
    DIR* d = opendir(real_dir);
    if (!d) { free(real_dir); return NULL; }

    base = slash + 1;
    struct dirent* ent;
    while ((ent = readdir(d)) != NULL) {
      if (strcasecmp(ent->d_name, base) == 0) {
        size_t dlen = strlen(real_dir);
        size_t blen = strlen(ent->d_name);
        // Omit the "." when real_dir is "." to avoid "./file".
        if (dlen == 1 && real_dir[0] == '.') dlen = 0;
        char* full = (char*)malloc((dlen ? dlen + 1 : 0) + blen + 1);
        if (full) {
          size_t pos = 0;
          if (dlen) { memcpy(full + pos, real_dir, dlen); pos += dlen; full[pos] = '/'; pos++; }
          memcpy(full + pos, ent->d_name, blen + 1);
          f = fopen(full, mode);
          free(full);
        }
        break;
      }
    }
    closedir(d);
    free(real_dir);
    return f;
  } else {
    // No slash: file in current directory.
    char* real_path = resolve_dir_ci(path);
    if (!real_path) return NULL;
    f = fopen(real_path, mode);
    free(real_path);
    return f;
  }
}