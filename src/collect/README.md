# src/collect

Testleri koşturur ve ham kapsam verisini yerel bir dizine getirir.

## Buraya neler girer
- Adaptör arayüzü: sayaçları sıfırla → testi çalıştır → veriyi çek
- Yerel adaptör: `.gcda` temizleme, `gcov --json-format` çalıştırma
- Uzak adaptörler (M4): TFTP ile çekme, özel komut adaptörü.
  Uzak hedefte sayaçları sıfırlama ve veriyi çekme komutları
  **yapılandırma dosyasından okunur**; koda hedefe özgü komut yazılmaz.

## Buraya neler GİRMEZ
- Verinin yorumlanması: adaptör yalnızca dosya yolları döndürür
- Belirli bir kart, ürün veya ortama sabit kodlanmış davranış

## İlişkiler
- Neye bağımlı: hiçbir analiz modülü.
- Kim bağımlı: `cli`.

Durum: planlandı.
