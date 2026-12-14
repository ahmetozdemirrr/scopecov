# 0003. Test framework'ü
Durum: kabul edildi
Tarih: 2026-12-14

## Bağlam
Birim testleri, modülleri (gcov JSON okuyucu, YAML okuyucu, satır aralığı
süzme, birleştirme, fark) küçük girdilerle tek tek sınar. Framework yalnızca
bu testleri yazmayı kolaylaştırır: `CHECK(a == b)` başarısız olunca iki
değeri yazar, testleri adla seçtirir. CTest testleri yine koşar.

## Seçenekler
- **GoogleTest:** yaygın. Eksi: ayrı derlenen kütüphane, ağır.
- **Catch2 v3:** okunaklı. Eksi: derleme süresi uzun.
- **doctest:** tek başlık, çok hızlı derlenir, MIT.
- **Framework yok:** tekrar eden kendi assert makrolarımız.

## Karar
**doctest.** Başlık `tests/third_party/doctest/` altına konur (M1'de
eklenecek); ağdan indirme (FetchContent) yok, böylece ağsız makinelerde de
derlenir. Her modülün test dosyası tek bir test ikilisinde toplanır ve
CTest'e eklenir.

## Sonuçlar
- doctest yalnızca testlere bağlanır; `scopecov` ikilisine girmez.
