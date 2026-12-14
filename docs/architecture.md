# Mimari

## Veri akışı

```
discover ──► collect ──► parse ──► scope filter ──► aggregate ──► report
(proje,      (test başına  (model)   (hedef bölge)    (birleştirme,   (terminal,
 testler)     ham veri)                                 test→satır,     JSON, HTML)
                                                        fark)
```

| Katman | Girdi | Çıktı |
|---|---|---|
| discover | Çalışma alanı, yapılandırma | `.gcno` dizinleri, test listesi (test ve case) |
| collect | Seçilen testler | Test/case başına ayrı `.gcda` ağacı |
| parse | `gcov --json-format` çıktısı | core veri modeli (dosya, fonksiyon, satır, dal, koşul) |
| scope | Model + kapsam hedefi | Yalnızca hedef bölge |
| aggregate | Test başına modeller | Birleşik sonuç, test → satır eşlemesi, fark |
| report | Birleşik sonuç | Terminal / JSON / HTML |

`cli` bu katmanları sırayla çağırır. Bağımlılık kuralları: `src/README.md`.

## Neyin kullanıcıya özel olduğu

Her proje farklıdır; scopecov hiçbirini varsaymaz, adaptörle karşılar:

| Değişen | Nasıl karşılanır | Karar |
|---|---|---|
| Derleme sistemi | scopecov derlemez. `.gcno` yerleri `compile_commands.json`'dan ya da dizin taramasından bulunur | 0007 |
| Testler | CTest listesi, framework adaptörü (GoogleTest, Catch2, doctest) ya da yapılandırmadaki komut listesi | 0007 |
| Hedef | Yerel süreç; uzak hedef için komut adaptörü | 0008 |
| Kaynağın değişmesi | Hedef, satır aralığı ya da fonksiyon adıyla tanımlanır; eski derleme algılanır | 0009 |

## Test başına veri (yerel)

Her test (ya da case) ayrı bir süreçte, kendi `GCOV_PREFIX` dizinine yazarak
koşar; böylece `.gcda`'lar karışmaz ve testler paralel koşabilir. Ayrıntı:
`decisions/0006-per-test-data.md`.

## Çekirdek ve eklenti

Çekirdek (`scopecov` ikilisi) analiz yapar, arayüz bilmez; komut satırından
ve CI'da tek başına çalışır. VS Code eklentisi testleri ve kod bloklarını
seçtirir, çekirdeği çağırır, sonucu VS Code'un kendi kapsam görünümünde
gösterir (ADR 0005).
