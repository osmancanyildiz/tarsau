#include "archive.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int archive_files(char **input_files, int num_files, const char *output_name) {
    if (num_files <= 0) {
        fprintf(stderr, "Hata: Giriş dosyası belirtilmedi.\n");
        return 1;
    }
    if (num_files > MAX_FILES) {
        fprintf(stderr, "Hata: En fazla %d dosya arşivlenebilir.\n", MAX_FILES);
        return 1;
    }

    long *sizes = calloc((size_t)num_files, sizeof(long));
    int  *perms = calloc((size_t)num_files, sizeof(int));
    if (!sizes || !perms) {
        fprintf(stderr, "Bellek yetersiz!\n");
        free(sizes); free(perms);
        return 1;
    }

    /* 1) Tüm girdiler önceden doğrulanır — herhangi bir hata varsa hiç yazmayız */
    long total = 0;
    for (int i = 0; i < num_files; i++) {
        FILE *f = fopen(input_files[i], "rb");
        if (!f) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            free(sizes); free(perms);
            return 1;
        }
        fclose(f);

        if (!is_ascii_text_file(input_files[i])) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            free(sizes); free(perms);
            return 1;
        }

        sizes[i] = get_file_size(input_files[i]);
        perms[i] = get_file_permissions(input_files[i]);
        if (sizes[i] < 0 || perms[i] < 0) {
            fprintf(stderr, "%s giriş dosyasının formatı uyumsuzdur!\n", input_files[i]);
            free(sizes); free(perms);
            return 1;
        }

        total += sizes[i];
        if (total > MAX_TOTAL_SIZE) {
            fprintf(stderr, "Hata: Toplam giriş boyutu 200 MB'ı aşıyor.\n");
            free(sizes); free(perms);
            return 1;
        }
    }

    /* 2) Organizasyon bölümü kayıtlarını hazırla:
          |ad,izin,boyut|ad,izin,boyut|...|                                   */
    size_t records_cap = (size_t)num_files * MAX_RECORD_LEN + 16;
    char *records = malloc(records_cap);
    if (!records) {
        fprintf(stderr, "Bellek yetersiz!\n");
        free(sizes); free(perms);
        return 1;
    }
    size_t rlen = 0;

    for (int i = 0; i < num_files; i++) {
        const char *fname = path_basename(input_files[i]);
        char rec[MAX_RECORD_LEN];
        int n = snprintf(rec, sizeof(rec), "|%s,%o,%ld",
                         fname, (unsigned)perms[i], sizes[i]);
        if (n <= 0 || (size_t)n >= sizeof(rec) || rlen + (size_t)n >= records_cap) {
            fprintf(stderr, "Hata: Kayıt çok uzun (%s).\n", fname);
            free(sizes); free(perms); free(records);
            return 1;
        }
        memcpy(records + rlen, rec, (size_t)n);
        rlen += (size_t)n;
    }
    /* Son kaydı kapatan '|' */
    if (rlen + 1 >= records_cap) {
        fprintf(stderr, "Hata: Kayıt tamponu yetersiz.\n");
        free(sizes); free(perms); free(records);
        return 1;
    }
    records[rlen++] = '|';

    /* 3) Çıkış dosyasını aç ve başlığı yaz */
    FILE *out = fopen(output_name, "wb");
    if (!out) {
        fprintf(stderr, "Hata: Çıkış dosyası açılamadı: %s\n", output_name);
        free(sizes); free(perms); free(records);
        return 1;
    }

    /* İlk 10 bayt: organizasyon bölümünün TOPLAM boyutu (10 + records) */
    long org_total = HEADER_SIZE_BYTES + (long)rlen;
    char header[HEADER_SIZE_BYTES + 1];
    snprintf(header, sizeof(header), "%10ld", org_total);
    if (fwrite(header, 1, HEADER_SIZE_BYTES, out) != HEADER_SIZE_BYTES) {
        fprintf(stderr, "Hata: Başlık yazılamadı.\n");
        fclose(out); free(sizes); free(perms); free(records);
        return 1;
    }
    if (fwrite(records, 1, rlen, out) != rlen) {
        fprintf(stderr, "Hata: Kayıtlar yazılamadı.\n");
        fclose(out); free(sizes); free(perms); free(records);
        return 1;
    }

    /* 4) Dosya içeriklerini arka arkaya yaz */
    char buf[65536];
    for (int i = 0; i < num_files; i++) {
        FILE *in = fopen(input_files[i], "rb");
        if (!in) {
            fprintf(stderr, "Hata: %s açılamadı.\n", input_files[i]);
            fclose(out); free(sizes); free(perms); free(records);
            return 1;
        }
        size_t n;
        while ((n = fread(buf, 1, sizeof(buf), in)) > 0) {
            if (fwrite(buf, 1, n, out) != n) {
                fprintf(stderr, "Hata: Yazma başarısız.\n");
                fclose(in); fclose(out);
                free(sizes); free(perms); free(records);
                return 1;
            }
        }
        fclose(in);
    }

    fclose(out);
    free(sizes); free(perms); free(records);

    printf("Arşivleme tamamlandı: %s (%d dosya, %ld bayt)\n",
           output_name, num_files, total);
    return 0;
}
