# 0002: JSON okuma

- Durum: Açık
- Tarih: 2026-12-13

## Bağlam
`gcov --json-format` çıktısı (gzip'li JSON) okunmalı; M2'de JSON raporu da
yazılacak. Standart kütüphanede JSON desteği yok.

## Seçenekler
- **nlohmann/json:** yaygın, tek başlık, rahat API. Eksi: derleme süresi,
  büyük dosyalarda bellek kullanımı.
- **simdjson:** çok hızlı okuma. Eksi: yalnızca okuma; yazma için ikinci çözüm.
- **Kendi küçük ayrıştırıcımız:** bağımlılık yok. Eksi: bakım ve hata riski.

Ayrıca gzip açma için zlib bağımlılığı ya da `gcov --stdout` kullanımı
değerlendirilmeli.

## Karar
Henüz verilmedi. M1 öncesinde kapatılmalı.
