# 0001: Çekirdek dil ve derleme sistemi

- Durum: Kabul edildi
- Tarih: 2026-12-13

## Bağlam
Araç gcov ile aynı ortamlarda (Linux geliştirme makineleri, CI, gömülü
geliştirme kutuları) çalışacak. Kurulumu kolay, tek ikili dosya olmalı ve
hedef kitle (C/C++ geliştiricileri) tarafından kolayca katkı verilebilmeli.

## Seçenekler
- **C++20 + CMake:** hedef kitlenin dili; tek statik ikili; gcov ile aynı
  araç zinciri. Eksi: JSON/YAML gibi işler için standart kütüphane yetersiz.
- **Python:** hızlı geliştirme, zengin kütüphane. Eksi: çalışma zamanı
  bağımlılığı, gömülü geliştirme ortamlarında sürüm sorunları.
- **Rust:** güvenli, tek ikili. Eksi: hedef kitle için katkı eşiği yüksek.

## Karar
Çekirdek C++20 ile yazılır, CMake ≥ 3.20 ile derlenir. Şimdilik harici
bağımlılık yoktur; bağımlılık eklemek ayrı bir ADR gerektirir (bkz. 0002–0004).
VS Code eklentisi ayrı bir bileşen olarak TypeScript ile yazılacaktır.

## Sonuçlar
- Kod stili `.clang-format` (LLVM tabanlı, 4 boşluk) ile zorlanır.
- CI, koşul kapsamı desteği için GCC ≥ 14 ile derler.
