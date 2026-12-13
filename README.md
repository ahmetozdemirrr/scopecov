# scopecov

gcov verisi üzerinde **hedefli kapsam analizi** yapan bir komut satırı aracı.

Kullanıcı, kaynak dosyalar ve satır aralıklarından oluşan bir *kapsam hedefi*
tanımlar. scopecov testleri koşturur, gcov verisini toplar ve sonucu yalnızca
bu hedef bölge için raporlar:

- satır ve dal kapsamı,
- GCC ≥ 14 ile koşul / MC/DC kapsamı,
- test başına hangi satırların kapsandığı.

Gömülü kartlardan ve QEMU hedeflerinden veri toplamak için genel amaçlı
adaptörler kullanılır.

**Konumlandırma:** scopecov bir sertifikasyon aracı değildir. Geliştirme
sırasında hızlı geri bildirim veren bir ön izleme aracıdır. Ayrıntılar için
[docs/limitations.md](docs/limitations.md).

## Durum

**Erken aşama.** Şu an yalnızca iskelet var: dizin yapısı, dokümanlar ve
`--version` / `--help` dışında hiçbir şey yapmayan bir CLI.

## Derleme

Gereksinimler: C++20 derleyici (GCC ≥ 14 önerilir), CMake ≥ 3.20.

```sh
cmake -B build
cmake --build build
ctest --test-dir build
./build/scopecov --version
```

## Yol haritası (özet)

| Aşama | İçerik |
|-------|--------|
| M1 | Yerel gcov JSON okuma, kapsam hedefi filtresi, terminal raporu |
| M2 | Test başına kapsam, sonuçları birleştirme |
| M3 | Koşul / MC/DC kapsamı (GCC ≥ 14) |
| M4 | Uzak hedef adaptörleri (TFTP, özel komut) |
| M5 | HTML raporu, VS Code eklentisi |

Ayrıntı: [docs/roadmap.md](docs/roadmap.md). Mimari:
[docs/architecture.md](docs/architecture.md). Açık kararlar:
[docs/decisions/](docs/decisions/).

## Lisans

Belirlenecek. Bkz. [docs/decisions/0005-license.md](docs/decisions/0005-license.md).
