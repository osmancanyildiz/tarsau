#ifndef ARCHIVE_H
#define ARCHIVE_H

/* Verilen giriş dosyalarını tek bir .sau arşivine birleştirir.
   Geri dönüş: 0 başarılı, 0'dan farklı hata. */
int archive_files(char **input_files, int num_files, const char *output_name);

#endif /* ARCHIVE_H */
