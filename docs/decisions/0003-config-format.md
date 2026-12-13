# 0003: Yapılandırma formatı ve okuyucu

- Durum: Açık
- Tarih: 2026-12-13

## Bağlam
Kapsam hedefi (dosyalar, satır aralıkları) ve uzak hedef komutları
(sayaçları sıfırla, veriyi çek) bir dosyadan okunacak.
`examples/scope.example.yaml` yalnızca taslaktır.

## Seçenekler
- **YAML (ör. yaml-cpp, rapidyaml):** okunaklı, yorum destekler. Eksi:
  karmaşık spesifikasyon, bağımlılık boyutu.
- **TOML (ör. toml++):** basit, yorum destekler, tek başlık. Eksi: iç içe
  listelerde daha az okunaklı.
- **JSON:** 0002 ile aynı kütüphane kullanılabilir. Eksi: yorum yok, elle
  yazması zahmetli.

## Karar
Henüz verilmedi. M1 öncesinde kapatılmalı.
