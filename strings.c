#include "chibicc.h"

#ifdef _WIN32
#include <windows.h>

static FILE *open_memstream(char **bufp, size_t *sizep) {
  char temp_path[MAX_PATH];
  GetTempPathA(MAX_PATH, temp_path);
  char temp_file[MAX_PATH];
  GetTempFileNameA(temp_path, "chibicc", 0, temp_file);
  FILE *fp = fopen(temp_file, "w+");
  if (!fp) return NULL;
  *bufp = strdup(temp_file);
  *sizep = 0;
  return fp;
}

static void close_memstream(FILE *fp, char **bufp, size_t *sizep) {
  if (!fp) return;
  char *temp_file = *bufp;
  fflush(fp);
  fseek(fp, 0, SEEK_END);
  long size = ftell(fp);
  fseek(fp, 0, SEEK_SET);
  *sizep = size;
  *bufp = malloc(size + 1);
  if (*bufp) {
    fread(*bufp, 1, size, fp);
    (*bufp)[size] = '\0';
  }
  fclose(fp);
  if (temp_file) {
    DeleteFileA(temp_file);
    free(temp_file);
  }
}
#endif

void strarray_push(StringArray *arr, char *s) {
  if (!arr->data) {
    arr->data = calloc(8, sizeof(char *));
    arr->capacity = 8;
  }

  if (arr->capacity == arr->len) {
    arr->data = realloc(arr->data, sizeof(char *) * arr->capacity * 2);
    arr->capacity *= 2;
    for (int i = arr->len; i < arr->capacity; i++)
      arr->data[i] = NULL;
  }

  arr->data[arr->len++] = s;
}

// Takes a printf-style format string and returns a formatted string.
char *format(char *fmt, ...) {
  char *buf;
  size_t buflen;
  FILE *out = open_memstream(&buf, &buflen);

  va_list ap;
  va_start(ap, fmt);
  vfprintf(out, fmt, ap);
  va_end(ap);

#ifdef _WIN32
  close_memstream(out, &buf, &buflen);
#else
  fclose(out);
#endif
  return buf;
}
