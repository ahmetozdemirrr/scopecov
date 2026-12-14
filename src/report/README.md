# src/report

Birleşik sonucu biçimlendirir: terminal, JSON (eklentinin okuyacağı) ve
HTML.

**Girer:** raporlayıcılar ve JSON rapor şeması.

**Girmez:** hesap (aggregate), süzme (scope), kaynak dosyayı vurgulama
(eklentinin işi).

**İlişki:** core ve aggregate'e bağımlı. cli buna bağımlı.

Durum: M3 — `terminal.hpp` (testler, `--lines` dökümü, eksik koşul çıktıları), `json.hpp`
(`docs/json-report.md`); HTML M5.
