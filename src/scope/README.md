# src/scope

Kapsam hedefinin tanımı ve modelin bu hedefe göre süzülmesi.

**Girer:** hedef tipi (dosya + satır aralıkları, ileride fonksiyon adı),
hedef dosyasının okunması, yol eşleştirme (göreli/mutlak, Windows/Linux
ayraçları), süzme.

**Girmez:** kapsam hesabı ve yüzde (aggregate), rapor biçimi (report).

**İlişki:** yalnızca core'a bağımlı. cli buna bağımlı.

Durum: M5 — `target.hpp`: `FILE[:ARALIKLAR][@FONKSİYONLAR]` hedefleri, süzme
ve `mark_stale` (gcov'un "kaynak .gcno'dan yeni" dediği dosyaların hedeflerini
işaretler; yol sonu `/` sınırında eşleşir). YAML hedef dosyası M2
(`docs/decisions/0002`).
