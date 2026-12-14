# src/report

Birleşik sonucu biçimlendirir: terminal, JSON (eklentinin okuyacağı) ve
HTML.

**Girer:** raporlayıcılar ve JSON rapor şeması.

**Girmez:** hesap (aggregate), süzme (scope), kaynak dosyayı vurgulama
(eklentinin işi).

**İlişki:** core ve aggregate'e bağımlı. cli buna bağımlı.

Durum: M1 — `terminal.hpp`; JSON M2, HTML M5.
