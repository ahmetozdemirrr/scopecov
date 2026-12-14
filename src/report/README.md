# src/report

Birleşik sonucu biçimlendirir: terminal, JSON (eklentinin okuyacağı) ve
HTML.

**Girer:** raporlayıcılar ve JSON rapor şeması.

**Girmez:** hesap (aggregate), süzme (scope), kaynak dosyayı vurgulama
(eklentinin işi).

**İlişki:** core ve aggregate'e bağımlı. cli buna bağımlı.

Durum: M2 — `terminal.hpp` (testler ve `--lines` dökümü dahil), `json.hpp`
(`docs/json-report.md`); HTML M5.
