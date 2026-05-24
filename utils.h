#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

#define MAX_FILES            32
#define MAX_TOTAL_SIZE       (200L * 1024L * 1024L)   /* 200 MB */
#define HEADER_SIZE_BYTES    10
#define DEFAULT_ARCHIVE_NAME "a.sau"
#define MAX_PATH_LEN         1024
#define MAX_RECORD_LEN       512

/* Dosyanın saf ASCII metin olup olmadığını kontrol eder.
   Geri dönüş: 1 = ASCII, 0 = değil veya hata. */
int is_ascii_text_file(const char *path);

/* Dosya boyutunu döndürür, hata durumunda -1. */
long get_file_size(const char *path);

/* Dosyanın izin bitlerini (mode & 0777) döndürür, hata durumunda -1. */
int get_file_permissions(const char *path);

/* Dosya yolunun ".sau" uzantısı ile bitip bitmediğini kontrol eder. */
int has_sau_extension(const char *path);

/* mkdir -p benzeri: yol üzerindeki tüm dizinleri oluşturur. */
int ensure_directory(const char *path);

/* Yoldan dosya adını (basename) çıkarır. */
const char *path_basename(const char *path);

#endif /* UTILS_H */
