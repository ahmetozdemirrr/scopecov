# src/aggregate

Birden çok çalıştırmanın sonuçlarını birleştirir ve karşılaştırır.

## Buraya neler girer
- Test başına sonuçların birleştirilmesi
- Satır → onu kapsayan testler eşlemesi
- İki çalıştırma arasında fark (yeni kapsanan / kapsamı kaybolan)

## Buraya neler GİRMEZ
- Ham veri okuma (`parse`) veya hedef filtreleme (`scope`)
- Çıktı biçimlendirme (`report`)

## İlişkiler
- Neye bağımlı: yalnızca `core`.
- Kim bağımlı: `report`, `cli`.

Durum: planlandı (M2).
