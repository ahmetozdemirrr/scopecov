# Karar kayıtları (ADR)

Her önemli karar bir dosyada durur: `NNNN-kisa-ad.md`, numara artarak
verilir, kayıt silinmez. Karar değişirse yeni bir ADR yazılır, eskisinin
durumu "yerini aldı: NNNN" olur.

Şablon:

```
# NNNN. Başlık
Durum: açık | önerildi | kabul edildi | reddedildi | yerini aldı: NNNN
Tarih: YYYY-AA-GG

## Bağlam      Neden karar gerekiyor, kısıtlar
## Seçenekler  Her biri için artı / eksi
## Karar       Açıksa: karar için ne bekleniyor
## Sonuçlar    Bu kararla neyi kabul ediyoruz
```

| No | Konu | Durum |
|---|---|---|
| 0001 | Çekirdek dili: C++20 | kabul edildi |
| 0002 | YAML alt kümesi + kendi JSON okuyucumuz | kabul edildi |
| 0003 | Test framework'ü: doctest | kabul edildi |
| 0004 | Lisans: MIT | kabul edildi |
| 0005 | VS Code Testing + Test Coverage API | kabul edildi |
| 0006 | Test/case başına ayrı süreç ve `GCOV_PREFIX` | kabul edildi |
| 0007 | Proje ve test keşfi (adaptörler) | kabul edildi |
| 0008 | Uzak hedefler: komut adaptörü + gcov akışı | kabul edildi |
| 0009 | Değişen kaynak kod | kabul edildi |
