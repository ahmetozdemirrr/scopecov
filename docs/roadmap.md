# Yol haritası

| Aşama | Kapsam | Bitti sayılması için |
|---|---|---|
| M1 ✓ | Yerel `gcov --json-format` okuma, dosya/satır aralığı/fonksiyon filtresi, terminal raporu | Yerel bir C örneğinde hedef bölgenin satır ve dal kapsamı doğru yazılır (`tests/integration/report.cmake`) |
| M2 | YAML hedef dosyası, test keşfi (CTest, komut listesi), test ve case başına kapsam (`GCOV_PREFIX`), birleştirme, fark | Her satır için onu kapsayan testler listelenir |
| M3 | Koşul/MC/DC (GCC ≥ 14, `-fcondition-coverage`) | Hedef bölgedeki eksik koşul çıktıları raporlanır |
| M4 | Uzak hedef: komut adaptörü, gcov akışı (`__gcov_info_to_gcda`) | Bir emülatör hedefinde test başına rapor çıkar |
| M5 | HTML raporu, VS Code eklentisi | Eklentiden test + kod bloğu seçilip koşturulur, sonuç editörde görünür |
