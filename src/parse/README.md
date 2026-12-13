# src/parse

`gcov --json-format` çıktısını okuyup `core` modeline çevirir.

## Buraya neler girer
- gcov JSON şemasının okunması (satır, dal; GCC ≥ 14 ile koşul alanları)
- Şema sürümü kontrolü ve anlaşılır hata mesajları

## Buraya neler GİRMEZ
- gcov'u çalıştırmak veya `.gcda` toplamak (`collect`)
- Hedef filtreleme (`scope`)

## İlişkiler
- Neye bağımlı: yalnızca `core`.
- Kim bağımlı: `cli`.

Durum: planlandı (JSON kütüphanesi için bkz. ADR 0002).
