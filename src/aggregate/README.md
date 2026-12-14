# src/aggregate

Test başına sonuçları birleştirir, test → satır eşlemesini ve iki koşum
arasındaki farkı çıkarır.

**Girer:** birleştirme (sayaç toplamı), test başına kapsam, fark,
satır/dal/MC/DC özet sayıları.

**Girmez:** veri toplama, biçimlendirme, dosyaya yazma.

**İlişki:** yalnızca core'a bağımlı. report ve cli buna bağımlı.

Durum: M2 — `merge.hpp` (aynı dosyanın girdilerini toplar), `summary.hpp`,
`runs.hpp` (test koşumlarını birleştirir, satır başına testleri tutar).
Koşul çıktıları birleşirken birleşim alınır (`add_counts`). M2.1:
`diff.hpp` (iki koşumun farkı: hedefler etiketle, satırlar numarayla eşleşir).
