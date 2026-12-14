# tests/integration

Gerçek gcc + gcov ile uçtan uca senaryolar: `fixtures/` altındaki örneği
`--coverage` ile derle, çalıştır, `scopecov` ile hedefli rapor al, beklenen
sonuçla karşılaştır.

**Girer:** senaryo betikleri/testleri ve beklenen raporlar. MC/DC
senaryoları gcc ≥ 14 yoksa atlanır (CTest `SKIP_RETURN_CODE`).

**Girmez:** hedef donanım ya da QEMU gerektiren senaryolar.

**İlişki:** `scopecov` ikilisine, `fixtures/`'a ve sistemdeki gcc/gcov'a
bağımlı.

Durum: M1 — `report.cmake`: `classify.c` derlenir, koşar, iki hedefin raporu denetlenir.
