#include "extract.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static int corrupt(FILE *f, char *records) {
    fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
    if (f) fclose(f);
    free(records);
    return 1;
}

int extract_archive(const char *archive_path, const char *output_dir) {
    /* 1) Uzantı kontrolü */
    if (!has_sau_extension(archive_path)) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    /* 2) Aç ve başlığı oku */
    FILE *in = fopen(archive_path, "rb");
    if (!in) {
        fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
        return 1;
    }

    char header[HEADER_SIZE_BYTES + 1] = {0};
    if (fread(header, 1, HEADER_SIZE_BYTES, in) != HEADER_SIZE_BYTES)
        return corrupt(in, NULL);

    /* Başlık tamamen rakam/boşluk olmalı */
    for (int i = 0; i < HEADER_SIZE_BYTES; i++) {
        if (header[i] != ' ' && (header[i] < '0' || header[i] > '9'))
            return corrupt(in, NULL);
    }

    long org_total = strtol(header, NULL, 10);
    if (org_total <= HEADER_SIZE_BYTES) return corrupt(in, NULL);

    long records_len = org_total - HEADER_SIZE_BYTES;
    if (records_len <= 0 || records_len > (long)(MAX_FILES * MAX_RECORD_LEN + 16))
        return corrupt(in, NULL);

    char *records = malloc((size_t)records_len + 1);
    if (!records) {
        fprintf(stderr, "Bellek yetersiz!\n");
        fclose(in);
        return 1;
    }

    if ((long)fread(records, 1, (size_t)records_len, in) != records_len)
        return corrupt(in, records);
    records[records_len] = '\0';

    /* 3) Hedef dizini hazırla */
    if (output_dir && *output_dir != '\0') {
        if (ensure_directory(output_dir) != 0) {
            fprintf(stderr, "Hata: Dizin oluşturulamadı: %s\n", output_dir);
            free(records);
            fclose(in);
            return 1;
        }
    }

    /* 4) Kayıtları ayrıştır:  |ad,izin,boyut|ad,izin,boyut|... */
    char *p = records;
    if (*p != '|') return corrupt(in, records);
    p++;  /* baştaki | */

    int file_count = 0;
    while (*p && file_count < MAX_FILES) {
        char *end = strchr(p, '|');
        if (!end) break;          /* daha fazla kayıt yok */
        *end = '\0';

        char *comma1 = strchr(p, ',');
        if (!comma1) return corrupt(in, records);
        *comma1 = '\0';
        char *fname = p;

        char *perms_str = comma1 + 1;
        char *comma2 = strchr(perms_str, ',');
        if (!comma2) return corrupt(in, records);
        *comma2 = '\0';

        char *size_str = comma2 + 1;

        char *endp = NULL;
        long perms = strtol(perms_str, &endp, 8);
        if (!endp || *endp != '\0' || perms < 0 || perms > 0777)
            return corrupt(in, records);

        long fsize = strtol(size_str, &endp, 10);
        if (!endp || *endp != '\0' || fsize < 0)
            return corrupt(in, records);

        /* Çıkış yolunu oluştur */
        char outpath[MAX_PATH_LEN];
        const char *base = path_basename(fname);   /* güvenlik: yol enjeksiyonunu engelle */
        if (output_dir && *output_dir != '\0')
            snprintf(outpath, sizeof(outpath), "%s/%s", output_dir, base);
        else
            snprintf(outpath, sizeof(outpath), "%s", base);

        FILE *out = fopen(outpath, "wb");
        if (!out) {
            fprintf(stderr, "Hata: %s oluşturulamadı.\n", outpath);
            free(records);
            fclose(in);
            return 1;
        }

        /* Arşivden tam fsize bayt kopyala */
        long remaining = fsize;
        char buf[65536];
        while (remaining > 0) {
            size_t want = remaining > (long)sizeof(buf) ? sizeof(buf) : (size_t)remaining;
            size_t n = fread(buf, 1, want, in);
            if (n == 0) {
                fclose(out);
                return corrupt(in, records);
            }
            if (fwrite(buf, 1, n, out) != n) {
                fprintf(stderr, "Hata: Yazma başarısız: %s\n", outpath);
                fclose(out); free(records); fclose(in);
                return 1;
            }
            remaining -= (long)n;
        }
        fclose(out);

        /* Orijinal izinleri uygula */
        chmod(outpath, (mode_t)perms);

        file_count++;
        p = end + 1;
    }

    free(records);
    fclose(in);

    printf("Çıkarma tamamlandı: %d dosya\n", file_count);
    return 0;
}
