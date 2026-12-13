# src/cli

Komut satırı girişi: argümanları okur ve modülleri birbirine bağlar.

## Buraya neler girer
- `main.cpp` (şu an yalnızca `--version` ve `--help`)
- Argüman ayrıştırma, alt komutlar, çıkış kodları

## Buraya neler GİRMEZ
- Analiz mantığı: CLI yalnızca modülleri çağırır, karar vermez
- Rapor biçimlendirme (`report`)

## İlişkiler
- Neye bağımlı: tüm modüller.
- Kim bağımlı: hiçbir modül.

Durum: minimal iskelet mevcut; alt komutlar planlandı.
