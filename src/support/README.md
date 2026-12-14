# src/support

Alana özgü olmayan yardımcılar: JSON okuyucu, YAML alt kümesi okuyucu, süreç
çalıştırma.

**Girer:** `json.hpp` (ADR 0002), `yaml.hpp` (ADR 0002'deki alt küme),
`process.hpp` (kabuk komutu, çalışma dizini, ortam değişkenleri; çıktıyı ve
çıkış kodunu döner).

**Girmez:** kapsam modeli ya da gcov bilgisi gerektiren her şey.

**İlişki:** hiçbir modüle bağımlı değil. parse, discover, collect ve cli buna
bağımlı.

Durum: M2.
