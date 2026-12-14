# Yol haritası

| Aşama | Kapsam | Bitti sayılması için |
|---|---|---|
| M1 ✓ | Yerel `gcov --json-format` okuma, dosya/satır aralığı/fonksiyon filtresi, terminal raporu | Yerel bir C örneğinde hedef bölgenin satır ve dal kapsamı doğru yazılır (`tests/integration/report.cmake`) |
| M2 ✓ | YAML yapılandırma, test keşfi (CTest, komut, doctest/gtest/catch2 case listesi), test ve case başına kapsam (`GCOV_PREFIX`), birleştirme, JSON raporu | Her satır için onu kapsayan testler listelenir (`tests/integration/run.cmake`) |
| M2.1 ✓ | İki koşum arasındaki fark (yeni kapsanan / kapsamı düşen satırlar) | İki JSON raporu karşılaştırılıp fark yazılır (`scopecov diff`, `tests/integration/conditions.cmake`) |
| M3 ✓ | Koşul/MC/DC (GCC ≥ 14, `-fcondition-coverage`) | Hedef bölgedeki eksik koşul çıktıları raporlanır (`tests/integration/conditions.cmake`) |
| M4 ✓ | Uzak hedef: komut adaptörü, gcov akışı (`__gcov_info_to_gcda`) | Bir emülatör hedefinde test başına rapor çıkar (`tests/integration/remote.cmake`, hedef yerel süreçle taklit edilir) |
| M5 ✓ | HTML raporu, VS Code eklentisi, eski derleme uyarısı | Eklentiden test + kod bloğu seçilip koşturulur, sonuç editörde görünür (`extensions/vscode`, `npm run e2e`) |
| M5.1 ✓ | Eklentide satır aralıklarının düzenlemelerle kaydırılması (ADR 0009), çok köklü çalışma alanı | Kod eklenip silindikçe hedef dosyasındaki aralıklar aynı kodu gösterir; her klasör kendi yapılandırmasıyla koşar (`npm run e2e`) |
