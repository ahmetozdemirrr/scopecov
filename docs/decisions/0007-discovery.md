# 0007. Proje ve test keşfi
Durum: önerildi
Tarih: 2026-12-14

## Bağlam
Her kullanıcının derleme sistemi ve test düzeni farklıdır; kaynak kod da
sürekli değişir. scopecov bunların hiçbirini sabit varsaymamalı.

## Karar
Önerilen:
- **Derleme:** scopecov derlemez. Proje kapsam bayraklarıyla
  (`--coverage`, MC/DC için `-fcondition-coverage -O0`) derlenmiş olmalıdır.
  `.gcno` yerleri `compile_commands.json`'dan, yoksa derleme dizini
  taranarak bulunur. CMake için hazır bayrak önerisi belgelenir.
- **Testler**, sırayla denenen adaptörlerle bulunur:
  1. yapılandırmadaki açık komut listesi (her zaman kazanır);
  2. CTest (`ctest --show-only=json-v1`): ad, komut, çalışma dizini,
     ortam;
  3. framework adaptörü: bir test ikilisinin case'lerini listeler
     (GoogleTest, Catch2, doctest).
- **gcov:** derleyicinin yanındaki gcov (`compile_commands.json`'daki
  derleyiciden türetilir) ya da yapılandırmada açıkça verilen.

## Sonuçlar
- Bilinmeyen bir framework, komut listesiyle her zaman çalıştırılabilir.
- Adaptörler `discover` modülündedir; analiz modüllerine bağımlı değildir.
