# Mimari

> Durum: planlandı. Bu doküman hedeflenen tasarımı anlatır; henüz kod yok.

## Veri akışı

```
collect ──► parse ──► scope filter ──► aggregate ──► report
 (ham        (gcov      (yalnızca        (test başına    (terminal,
 .gcda /     JSON →     hedef dosya      birleştirme,    JSON, HTML)
 JSON)       core       ve satır         fark alma)
             modeli)    aralıkları)
```

1. **collect**: Testleri koşturur ve ham kapsam verisini toplar. Yerelde bu,
   `.gcda` dosyalarını üretip `gcov --json-format` çalıştırmaktır. Uzak
   hedeflerde (gömülü kart, QEMU) sayaçları sıfırlama ve veriyi çekme
   komutları yapılandırma dosyasından okunur; adaptör yalnızca bu komutları
   çalıştırır ve dosyaları yerel bir dizine getirir.
2. **parse**: gcov JSON çıktısını okuyup `core` veri modeline çevirir.
3. **scope**: Kapsam hedefini (dosya + satır aralıkları) okur ve modeli
   yalnızca bu bölgeye indirger.
4. **aggregate**: Test başına sonuçları birleştirir, testler veya çalıştırmalar
   arasında fark alır.
5. **report**: Sonucu terminale, JSON'a veya HTML'e yazar.

## Katmanlar

| Katman | Modül | Rol |
|--------|-------|-----|
| Model | `core` | Dosya, satır, dal, koşul; saf veri ve küçük yardımcılar |
| Analiz | `parse`, `scope`, `aggregate` | Modeli üretir, süzer, birleştirir |
| Çıktı | `report` | Modeli kullanıcıya sunar |
| G/Ç | `collect` | Süreç çalıştırma, dosya taşıma; analizden habersiz |
| Giriş | `cli` | Argümanları okur, modülleri birbirine bağlar |

Bağımlılık kuralları: [src/README.md](../src/README.md).

## Tasarım ilkeleri

- **Analiz saf, G/Ç kenarda.** `parse`, `scope`, `aggregate` ve `report`
  süreç başlatmaz, ağ kullanmaz; böylece fixture verisiyle birim testi kolaydır.
- **Hedef dışı veri erken atılır.** Filtre, birleştirmeden önce uygulanır.
- **Adaptörler geneldir.** Uzak hedefe özgü bilgi koda değil, yapılandırmaya
  girer.

## Test başına kapsam

Her test ayrı bir çalıştırma olarak koşturulur; çalıştırmadan önce sayaçlar
sıfırlanır (yerelde `.gcda` silinir, uzakta yapılandırılmış sıfırlama komutu
çalışır), sonrasında veri toplanır. Tek süreçte birden çok test varsa
`__gcov_reset()` / `__gcov_dump()` kancaları seçenek olarak değerlendirilecek.
