# src/scope

Kapsam hedefini tanımlar ve modeli yalnızca bu bölgeye indirger.

## Buraya neler girer
- Hedef tanımı: dosya yolları + satır aralıkları
- Yol normalleştirme ve eşleştirme, aralık kesişimi
- Filtre: `core` modeli → yalnızca hedef bölgeyi içeren model

## Buraya neler GİRMEZ
- Yapılandırma dosyası formatının ayrıştırılması (format kararı: ADR 0003)
- Kapsam yüzdesi hesaplama ve raporlama

## İlişkiler
- Neye bağımlı: yalnızca `core`.
- Kim bağımlı: `cli`.

Durum: planlandı.
