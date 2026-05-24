#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

int is_ascii_text_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;

    unsigned char buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        for (size_t i = 0; i < n; i++) {
            unsigned char c = buf[i];
            /* 7-bit ASCII dışında bir bayt varsa metin değildir */
            if (c > 127) { fclose(f); return 0; }
            /* Yazdırılamayan kontrol karakterleri (tab/LF/CR hariç) reddedilir */
            if (c < 32 && c != '\t' && c != '\n' && c != '\r') {
                fclose(f);
                return 0;
            }
        }
    }
    fclose(f);
    return 1;
}

long get_file_size(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return (long)st.st_size;
}

int get_file_permissions(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    return (int)(st.st_mode & 0777);
}

int has_sau_extension(const char *path) {
    if (!path) return 0;
    size_t len = strlen(path);
    if (len < 4) return 0;
    return strcmp(path + len - 4, ".sau") == 0;
}

int ensure_directory(const char *path) {
    if (!path || *path == '\0') return 0;

    char tmp[MAX_PATH_LEN];
    size_t len = strlen(path);
    if (len >= sizeof(tmp)) return -1;
    memcpy(tmp, path, len + 1);

    /* Sondaki '/' karakterini kaldır */
    if (len > 0 && tmp[len - 1] == '/') tmp[len - 1] = '\0';

    /* Yol üzerindeki her ara dizini oluştur */
    for (char *p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
            *p = '/';
        }
    }
    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) return -1;
    return 0;
}

const char *path_basename(const char *path) {
    const char *slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}
