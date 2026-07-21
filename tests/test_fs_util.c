// Unit test for openswe1r_fopen_ci.
// Build: gcc -o test_fs_util test_fs_util.c ../fs_util.c
// Run:   ./test_fs_util

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../fs_util.h"

#define ASSERT(cond, msg) do { \
  if (!(cond)) { \
    fprintf(stderr, "FAIL: %s (line %d)\n", msg, __LINE__); \
    failures++; \
  } else { \
    printf("  OK  %s\n", msg); \
  } \
} while(0)

static int failures = 0;

// Create a directory (like mkdir -p)
static int mkdir_p(const char* path) {
  char tmp[256];
  snprintf(tmp, sizeof(tmp), "%s", path);
  for (char* p = tmp + 1; *p; p++) {
    if (*p == '/') {
      *p = '\0';
      mkdir(tmp, 0755);
      *p = '/';
    }
  }
  return mkdir(path, 0755);
}

// Write a tiny sentinel file at `path`.
static void touch(const char* path, const char* content) {
  FILE* f = fopen(path, "w");
  if (f) { fprintf(f, "%s", content); fclose(f); }
}

int main(void) {
  const char* tmpdir = "/tmp/openswe1r_fopen_ci_test_XXXXXX";
  char dir[256];
  strcpy(dir, "/tmp/openswe1r_fopen_ci_test_XXXXXX");
  if (!mkdtemp(dir)) {
    perror("mkdtemp");
    return 1;
  }
  printf("Test dir: %s\n", dir);

  // Create a mixed-case test tree.
  mkdir_p(dir);
  char path[512];

  snprintf(path, sizeof(path), "%s/Data", dir);
  mkdir_p(path);
  snprintf(path, sizeof(path), "%s/Data/Foo.Bar", dir);
  touch(path, "hello foo");

  snprintf(path, sizeof(path), "%s/Data/SubDir", dir);
  mkdir_p(path);
  snprintf(path, sizeof(path), "%s/Data/SubDir/Deeper.txt", dir);
  touch(path, "deep");

  snprintf(path, sizeof(path), "%s/SIMPLE.TXT", dir);
  touch(path, "simple");

  // ----------------------------------------------------------------
  // Exact-case match
  {
    snprintf(path, sizeof(path), "%s/Data/Foo.Bar", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "exact case match");
    if (f) fclose(f);
  }

  // Dir lowercase, file lowercase
  {
    snprintf(path, sizeof(path), "%s/data/foo.bar", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "all lowercase finds mixed-case file");
    if (f) fclose(f);
  }

  // Dir uppercase, file uppercase
  {
    snprintf(path, sizeof(path), "%s/DATA/FOO.BAR", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "all uppercase finds mixed-case file");
    if (f) fclose(f);
  }

  // Mixed case
  {
    snprintf(path, sizeof(path), "%s/DaTa/FoO.BaR", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "arbitrary mixed case finds file");
    if (f) fclose(f);
  }

  // Nested directory, case mismatch
  {
    snprintf(path, sizeof(path), "%s/data/subdir/deeper.txt", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "nested dir case-insensitive lookup");
    if (f) fclose(f);
  }

  // File in root, all caps path
  {
    snprintf(path, sizeof(path), "%s/simple.txt", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f != NULL, "root file case-insensitive");
    if (f) fclose(f);
  }

  // Nonexistent file
  {
    snprintf(path, sizeof(path), "%s/data/nonexistent.txt", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f == NULL, "nonexistent file returns NULL");
  }

  // Nonexistent directory
  {
    snprintf(path, sizeof(path), "%s/ghost/file.txt", dir);
    FILE* f = openswe1r_fopen_ci(path, "rb");
    ASSERT(f == NULL, "nonexistent directory returns NULL");
  }

  // ----------------------------------------------------------------
  // Cleanup
  snprintf(path, sizeof(path), "rm -rf %s", dir);
  system(path);

  printf("\n");
  if (failures == 0) {
    printf("All tests passed.\n");
    return 0;
  } else {
    printf("%d test(s) FAILED.\n", failures);
    return 1;
  }
}