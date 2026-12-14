# 0002. JSON ve yapılandırma okuma
Durum: kabul edildi
Tarih: 2026-12-14

## Bağlam
`gcov --json-format` çıktısı ve kapsam hedefi dosyası okunmalı. Çekirdek
tek, statik bir ikili olarak `.vsix` içinde dağıtılacak (0001, 0005); kullanıcı
hiçbir şey kurmamalı.

## Seçenekler
- **nlohmann/json, simdjson:** hazır, sağlam. Eksi: ek kod tabanı, derleme süresi.
- **Kendi küçük JSON okuyucumuz:** gcov JSON şeması küçük ve belgeli.
- **Hedef dosyası:** YAML (insan için okunaklı) ya da JSON.
- **YAML kütüphanesi (rapidyaml, yaml-cpp)** ya da **YAML'ın küçük bir alt kümesi için kendi okuyucumuz.**

## Karar
- Hedef dosyası **YAML**.
- YAML'ın belgelenmiş bir **alt kümesi** kendi okuyucumuzla okunur: blok
  map ve liste, `[a, b]` biçiminde düz listeler, tırnaklı/tırnaksız skaler,
  `#` yorumu. Anchor, tag, çok belgeli dosya, çok satırlı skaler yok.
  Desteklenmeyen bir yapı satır numarasıyla hata verir, sessizce yanlış
  okunmaz.
- gcov JSON da kendi okuyucumuzla okunur. `gcov --stdout --json-format`
  kullanılır; böylece gzip (zlib) gerekmez.

## Sonuçlar
- Harici bağımlılık yok; ikili statik kalır.
- Alt küme yetmezse (ör. kullanıcılar anchor isterse) okuyucu yerine
  rapidyaml (MIT, tek başlık) konur; bu, yeni bir ADR ile yapılır.
- Eklenti hedef dosyasını yazarken aynı alt kümede kalmalıdır.
