<img src="extensions/vscode/images/icon.png" alt="" width="96" align="right">

# scopecov

scopecov, gcov verisiyle **hedefli** kapsam analizi yapar. Kaynak
dosyalardan, satır aralıklarından ya da fonksiyonlardan bir *kapsam hedefi*
tanımlarsınız, koşulacak testleri seçersiniz. scopecov testleri koşturur,
gcov verisini toplar ve sonucu yalnızca o hedef bölge için raporlar: satır,
dal ve GCC ≥ 14 ile koşul/MC/DC kapsamı. Hangi testin hangi satırları
kapsadığını da gösterir.

Herhangi bir C/C++ projesinde çalışmak üzere tasarlanır: derleme sistemine,
test framework'üne ya da hedefe (yerel süreç, gömülü kart, emülatör) bağlı
değildir. Bunları adaptörler ve yapılandırma dosyası karşılar.

Bu bir sertifikasyon aracı değildir; geliştirme sırasında hızlı geri bildirim
veren bir ön izleme aracıdır (`docs/limitations.md`).

## Durum

Erken aşama. M5 tamam: testleri tek tek (ya da case case) koşturup her
satırı hangi testin kapsadığını gösterir; GCC ≥ 14 ile koşul (MC/DC)
kapsamını ve eksik koşul çıktılarını da raporlar. Dosya sistemi olmayan
hedeflerde (kart, emülatör) veri konsol ya da başka bir kanal üzerinden gcov
akışı olarak alınır (`target/README.md`). Rapor tek sayfalık HTML olarak da
yazılabilir; VS Code eklentisi testleri Test Explorer'da gösterir ve kapsamı
editörde test başına işaretler; kaynak kaydedildikçe hedefteki satır
aralıklarını kodla birlikte kaydırır (`extensions/vscode`).

```yaml
# scopecov.yaml (ayrıntı: docs/config.md)
build:
  dir: build
tests:
  - ctest: unit_tests
    framework: doctest
scope:
  - src/sign.c@sign
```

```sh
scopecov list --config scopecov.yaml            # koşulacak testler
scopecov run --config scopecov.yaml --lines --json report.json
```

```
src/sign.c@sign
  lines              5/6   83.3%
  branches           3/4   75.0%
  functions          1/1  100.0%
  uncovered  7
  tests
    unit_tests/positive                  3/6 lines
    unit_tests/negative                  4/6 lines
  line     count  tests
     1         2  unit_tests/positive, unit_tests/negative
     3         2  unit_tests/positive, unit_tests/negative
     4         1  unit_tests/positive
     5         1  unit_tests/negative
     6         1  unit_tests/negative
     7         0
```

JSON raporu: `docs/json-report.md`. Testleri kendiniz koştuysanız, derleme
dizinindeki veriden yalnızca rapor da alınabilir:

```sh
# Proje --coverage ile derlenip testler koşulduktan sonra:
scopecov report --build-dir build \
    --target src/parser.c:120-188 --target src/lexer.c@next_token --target src/util.c
```

```
src/parser.c:120-188
  lines             45/60   75.0%
  branches          10/16   62.5%
  functions           3/4   75.0%
  uncovered  130-134, 150, 186
```

Hedef `DOSYA[:ARALIKLAR][@FONKSİYONLAR]` biçimindedir; yalnızca dosya, bütün
dosyadır. Ayrıntı: `scopecov --help`.

### Koşul (MC/DC) kapsamı

Kaynaklar `--coverage -fcondition-coverage -O0` ile derlenirse (GCC ≥ 14)
rapora koşul satırı ve eksik çıktılar eklenir; gcov 14'ten eskiyse bu kısım
sessizce atlanır:

```
src/both.c
  conditions         3/4   75.0%
  conditions not covered
    line 3: #1 false
  tests
    unit/true true                       3/4 lines  2/4 conditions
    unit/false true                      3/4 lines  1/4 conditions
```

`#1 false`: karardaki 1 numaralı (0'dan sayılır) koşulun yanlış değerinin
kararı tek başına belirlediği hiç gösterilmedi. Testlerin kapsamı birleşirken
bir çıktıyı herhangi bir testin göstermesi yeter; GCC de `.gcda`
dosyalarını böyle birleştirir. Masking MC/DC'nin sınırları:
`docs/limitations.md`.

### İki koşumun farkı

İki JSON raporu karşılaştırılır: test başına eklenen/çıkan testler, çıkış kodu
değişenler; hedef başına sayıların önceki ve sonraki hâli, yeni kapsanan ve
artık kapsanmayan satırlar. `--fail-on-loss` bir hedefin kapsamı düştüyse 1
ile çıkar (CI'da kapsamın düşmemesini denetlemek için).

```sh
scopecov diff main.json branch.json --fail-on-loss
```

```
tests
  added    cases/false true
  added    cases/true false
both.c
  lines              3/4 -> 4/4           +1
  branches           2/4 -> 4/4           +2
  functions          1/1 -> 1/1
  conditions         2/4 -> 4/4           +2
  newly covered      5
```

Hedefler etiketleriyle, satırlar numaralarıyla eşleşir. İki koşum arasında
kaynak değiştiyse (çalıştırılabilir satırlar farklıysa) çıktı bunu bir notla
söyler.

### HTML raporu ve eski derleme

`--html report.html` (run ve report) kaynağı satır satır renklendirilmiş,
betik içermeyen tek bir sayfa yazar: kapsanmayan satırlar, eksik dal ve koşul
çıktıları, satırı kapsayan testler. Kaynak dosya `.gcno`'sundan yeniyse
(gcov'un "source file is newer than notes file" uyarısı) hedef `STALE` diye
işaretlenir ve yeniden derleme istenir (ADR 0009).

### VS Code eklentisi

`extensions/vscode`: `scopecov.yaml` bulunan bir çalışma alanında testler ve
case'leri Test Explorer'a gelir; "Run with Coverage" kapsamı VS Code'un
kendi kapsam görünümünde, test başına gösterir. Editörde seçili satırlar ya
da imlecin bulunduğu fonksiyon sağ tıkla hedefe eklenir. Kaynak dosya
kaydedilince yapılandırmadaki satır aralıkları kodla birlikte kayar (ADR
0009); birden çok klasörlü çalışma alanında her klasör kendi yapılandırmasıyla
koşar.

### Uzak ve gömülü hedefler

```yaml
target:
  setup: ./start-emulator.sh
  reset: ./reset-target.sh
  teardown: ./stop-emulator.sh
tests:
  - run: ./run-on-target.sh {test}   # hedef sonunda scopecov_dump_text çağırır
    name: boot_test
```

Hedefe `target/scopecov_target.c` eklenir; ayrıntı `target/README.md` ve
`docs/config.md`.

## Yol haritası (özet)

| Aşama | İçerik |
|---|---|
| M1 ✓ | Yerel gcov JSON okuma, kapsam filtresi, terminal raporu |
| M2 ✓ | Test ve case başına kapsam, birleştirme, JSON raporu |
| M2.1 ✓ | İki koşumun farkı (`scopecov diff`) |
| M3 ✓ | Koşul/MC/DC (GCC ≥ 14) |
| M4 ✓ | Uzak hedef adaptörleri (komut tabanlı, gcov akışı) |
| M5 ✓ | HTML raporu, VS Code eklentisi |

Ayrıntı: `docs/roadmap.md`. Kararlar: `docs/decisions/`.

## Derleme

```sh
cmake -B build
cmake --build build
ctest --test-dir build
```

CMake ≥ 3.20 ve C++20 destekli bir derleyici gerekir. Harici bağımlılık yok.

Lisans: MIT (`LICENSE`).
