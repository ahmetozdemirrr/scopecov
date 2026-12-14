# tests/integration

Gerçek gcc + gcov ile uçtan uca senaryolar: `fixtures/` altındaki örneği
`--coverage` ile derle, çalıştır, `scopecov` ile hedefli rapor al, beklenen
sonuçla karşılaştır.

**Girer:** senaryo betikleri/testleri ve beklenen raporlar. MC/DC
senaryoları gcc ≥ 14 yoksa atlanır (CTest `SKIP_RETURN_CODE`).

**Girmez:** hedef donanım ya da QEMU gerektiren senaryolar.

**İlişki:** `scopecov` ikilisine, `fixtures/`'a ve sistemdeki gcc/gcov'a
bağımlı.

Durum: M2 — `report.cmake`: `classify.c` derlenir, koşar, iki hedefin raporu
denetlenir. `run.cmake`: `sign.c` doctest ile derlenir; `list` ve `run`
(bütün koşum + case başına, `--lines`, `--json`, `--test`) denetlenir.
`conditions.cmake` (GCC ≥ 14): `classify.c` ve `both.c` koşul kapsamı, test
başına ve birleşik. `remote.cmake`: `target/` yardımcısıyla gcov akışı
(konsol, çekilen dosya, doğrudan `{out}`), hedef komutları ve sıfırlama.
