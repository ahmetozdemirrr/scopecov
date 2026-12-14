# src/scope

Kapsam hedefinin tanımı ve modelin bu hedefe göre süzülmesi.

**Girer:** hedef tipi (dosya + satır aralıkları, ileride fonksiyon adı),
hedef dosyasının okunması, yol eşleştirme (göreli/mutlak, Windows/Linux
ayraçları), süzme.

**Girmez:** kapsam hesabı ve yüzde (aggregate), rapor biçimi (report).

**İlişki:** yalnızca core'a bağımlı. cli buna bağımlı.

Durum: planlandı. Hedef dosyası YAML alt kümesi (`docs/decisions/0002`).
