# 0008. Uzak ve gömülü hedefler
Durum: kabul edildi
Tarih: 2026-12-14

## Bağlam
Gömülü bir kartta ya da emülatörde dosya sistemi olmayabilir; `.gcda`
süreç sonunda diske yazılamaz. Veriyi hedeften alma yolu projeye özeldir
(seri port, ağ, hata ayıklayıcı, bellek dökümü).

## Seçenekler
- **Komut adaptörü:** sıfırla, koş, veriyi çek adımları yapılandırmadan
  okunan komutlardır (`{test}`, `{out}` gibi yer tutucularla). scopecov
  yalnızca komutu çalıştırır ve çıktı dizinini okur.
- **gcov akışı:** GCC ≥ 12 `-fprofile-info-section` ile `gcov_info`
  kayıtlarını bir bölüme koyar; hedef `__gcov_info_to_gcda()` ile bunları
  bir akışa yazar ve kendi kanalıyla yollar. Host tarafında akış
  `gcov-tool merge-stream` (GCC ≥ 13) ya da scopecov'un kendi okuyucusuyla
  `.gcda`'ya açılır.

## Karar
**ikisi birlikte.** Komut adaptörü taşımayı yapar; çekirdek
gelen veriyi `.gcda` dizini ya da gcov akışı olarak kabul eder. scopecov,
hedefe konacak küçük bir yardımcı C dosyası verir (akışı yazan ve sayaçları
sıfırlayan iki fonksiyon); kullanıcı onu kendi kanalına bağlar.

## Uygulama (M4)
Akış scopecov'un kendi okuyucusuyla açılır (`src/collect/stream.cpp`):
`gcov-tool merge-stream` GCC ≥ 13 ister ve `.gcda`'yı derleme ağacına yazar.
Akış, testin veri dizinine `GCOV_PREFIX` düzeninde açılır; sonrası yerel
testlerle aynıdır. Komut adaptörü: yapılandırmadaki `target` bölümü.

## Sonuçlar
- Hiçbir hedefe, protokole ya da araca özel kod çekirdeğe girmez.
- Test başına ayrım, kullanıcının "sıfırla" ve "çek" adımlarını test
  sınırlarında çalıştırmasına bağlıdır.
