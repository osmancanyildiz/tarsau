#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "archive.h"
#include "extract.h"
#include "utils.h"

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Kullanım:\n"
        "  %s -b dosya1 [dosya2 ...] [-o arsiv.sau]\n"
        "  %s -a arsiv.sau [dizin]\n",
        prog, prog);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        print_usage(argv[0]);
        return 1;
    }

    /* ---------- ARŞİVLEME ---------- */
    if (strcmp(argv[1], "-b") == 0) {
        char *input_files[MAX_FILES];
        int num_files = 0;
        const char *output_name = DEFAULT_ARCHIVE_NAME;

        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "-o") == 0) {
                if (i + 1 >= argc) {
                    fprintf(stderr, "Hata: -o parametresinden sonra dosya adı bekleniyor.\n");
                    return 1;
                }
                output_name = argv[i + 1];
                i++;
            } else {
                if (num_files >= MAX_FILES) {
                    fprintf(stderr, "Hata: En fazla %d dosya arşivlenebilir.\n", MAX_FILES);
                    return 1;
                }
                input_files[num_files++] = argv[i];
            }
        }
        return archive_files(input_files, num_files, output_name);
    }

    /* ---------- ÇIKARMA ---------- */
    if (strcmp(argv[1], "-a") == 0) {
        if (argc < 3) {
            fprintf(stderr, "Arşiv dosyası uygunsuz veya bozuk!\n");
            return 1;
        }
        if (argc > 4) {
            fprintf(stderr, "Hata: -a parametresinden sonra en fazla 2 parametre verilebilir.\n");
            return 1;
        }
        const char *archive_path = argv[2];
        const char *output_dir   = (argc == 4) ? argv[3] : "";
        return extract_archive(archive_path, output_dir);
    }

    print_usage(argv[0]);
    return 1;
}
