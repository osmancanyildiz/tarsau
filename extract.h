#ifndef EXTRACT_H
#define EXTRACT_H

/* .sau arşivini hedef dizine açar.
   output_dir NULL veya "" ise çalışma dizinine açılır.
   Geri dönüş: 0 başarılı, 0'dan farklı hata. */
int extract_archive(const char *archive_path, const char *output_dir);

#endif /* EXTRACT_H */
