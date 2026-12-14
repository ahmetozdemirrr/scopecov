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

Erken aşama. M1 tamam: yerel gcov verisinden hedefli terminal raporu.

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

## Yol haritası (özet)

| Aşama | İçerik |
|---|---|
| M1 | Yerel gcov JSON okuma, kapsam filtresi, terminal raporu |
| M2 | Test ve case başına kapsam, birleştirme |
| M3 | Koşul/MC/DC (GCC ≥ 14) |
| M4 | Uzak hedef adaptörleri (komut tabanlı, gcov akışı) |
| M5 | HTML raporu, VS Code eklentisi |

Ayrıntı: `docs/roadmap.md`. Kararlar: `docs/decisions/`.

## Derleme

```sh
cmake -B build
cmake --build build
ctest --test-dir build
```

CMake ≥ 3.20 ve C++20 destekli bir derleyici gerekir. Harici bağımlılık yok.

Lisans: MIT (`LICENSE`).
