# src/aggregate

Test başına sonuçları birleştirir, test → satır eşlemesini ve iki koşum
arasındaki farkı çıkarır.

**Girer:** birleştirme (sayaç toplamı), test başına kapsam, fark,
satır/dal/MC/DC özet sayıları.

**Girmez:** veri toplama, biçimlendirme, dosyaya yazma.

**İlişki:** yalnızca core'a bağımlı. report ve cli buna bağımlı.

Durum: M1 — `merge.hpp` (aynı dosyanın girdilerini toplar), `summary.hpp`.
Test başına kapsam ve fark M2.
