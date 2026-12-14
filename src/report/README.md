# src/report

Birleşik sonucu biçimlendirir: terminal, JSON (eklentinin okuyacağı) ve
HTML.

**Girer:** raporlayıcılar ve JSON rapor şeması.

**Girmez:** hesap (aggregate), süzme (scope), kaynak dosyayı vurgulama
(eklentinin işi).

**İlişki:** core ve aggregate'e bağımlı. cli buna bağımlı.

Durum: M5 — `terminal.hpp` (testler, `--lines` dökümü, eksik koşul çıktıları,
eski derleme uyarısı), `json.hpp` (`docs/json-report.md`), `html.hpp` (tek
sayfa, betiksiz; kaynak `SourceReader` ile okunur), `format.hpp` (ortak yüzde
ve eksik çıktı biçimi), `diff.hpp` (iki koşumun farkı, M2.1).
