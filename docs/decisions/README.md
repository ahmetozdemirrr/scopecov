# Karar kayıtları (ADR)

Mimari ve bağımlılık kararları burada, her biri ayrı bir dosyada tutulur.

## Format

Dosya adı: `NNNN-kisa-baslik.md` (sıra numarası artarak gider, geri kullanılmaz).

```markdown
# NNNN: Başlık

- Durum: Açık | Kabul edildi | Reddedildi | Yerini aldı: NNNN
- Tarih: YYYY-AA-GG

## Bağlam
Neden bir karar gerekiyor, hangi kısıtlar var.

## Seçenekler
Değerlendirilen alternatifler, artı ve eksileriyle.

## Karar
Seçilen seçenek ve gerekçesi (açık kararlarda boş kalır).

## Sonuçlar
Kararın getirdiği yükümlülükler ve takaslar.
```

## Kurallar
- Kabul edilmiş bir ADR değiştirilmez; yeni bir ADR ile yerine geçilir.
- Açık bir karar, onu gerektiren kilometre taşından önce kapatılmalıdır.

## Dizin

| No | Başlık | Durum |
|----|--------|-------|
| 0001 | Çekirdek dil ve derleme sistemi | Kabul edildi |
| 0002 | JSON okuma | Açık |
| 0003 | Yapılandırma formatı ve okuyucu | Açık |
| 0004 | Test framework | Açık |
| 0005 | Lisans | Açık |
