# src/core

Kapsam veri modeli: dosya, satır, dal ve koşul kayıtları.

## Buraya neler girer
- Değer tipleri (ör. dosya kapsamı, satır sayacı, dal sonucu, koşul kaydı)
- Model üzerinde küçük, saf yardımcılar (ör. yüzde hesaplama)

## Buraya neler GİRMEZ
- Dosya/ağ G/Ç, süreç çalıştırma
- Belirli bir formatı (gcov JSON, YAML) bilen kod

## İlişkiler
- Neye bağımlı: hiçbir modül (yalnızca standart kütüphane).
- Kim bağımlı: `parse`, `scope`, `aggregate`, `report`, `cli`.

Durum: planlandı.
