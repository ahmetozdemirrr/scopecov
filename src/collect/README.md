# src/collect

Seçilen testleri koşturup her test ya da case için ayrı ham kapsam verisi
(`.gcda` ağacı) toplar.

**Girer:**
- Adaptör arayüzü: sıfırla, koş, veriyi çek.
- `local`: her test/case'i ayrı süreçte, kendi `GCOV_PREFIX` dizinine
  yazdırarak koşar; paralel koşum (ADR 0006).
- `command`: uzak hedef; sıfırla/koş/çek komutları yapılandırmadan okunur
  (ADR 0008).
- gcov akışını (`__gcov_info_to_gcda` çıktısı) `.gcda`'ya açma.
- gcov'u çalıştırıp JSON çıktısını almak.
- Hedefe konacak yardımcı C dosyası (`target/`).

**Girmez:** gcov JSON'unu yorumlamak (parse), herhangi bir analiz, test
keşfi (discover).

**İlişki:** yalnızca support'a bağımlı. cli buna bağımlı.

Durum: M4 — `target.hpp` (komut adaptörü: setup/reset/fetch/teardown,
`{out}`/`{test}`; test başına koşum), `stream.hpp` (gcov akışını `.gcda`'ya açar: ikili, konsol
metni, çekilmiş dosyalar), `gcov.hpp` (gcov'u çalıştırır; sürümü ≥ 14 ise `--conditions`), `run.hpp` (`GCOV_PREFIX` ile
koşum, `.gcno` kopyalarını `.gcda`'ların yanına koyma); `command` M4.
