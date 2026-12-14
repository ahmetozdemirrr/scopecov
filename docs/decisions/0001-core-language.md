# 0001. Çekirdek dili: C++20
Durum: kabul edildi
Tarih: 2026-12-14

## Bağlam
Çekirdek hem VS Code eklentisinin arkasında hem de komut satırında ve CI'da
tek başına çalışacak. Eklenti `.vsix` olarak dağıtılır; kullanıcıdan ek bir
çalışma zamanı kurması istenmemeli.

## Seçenekler
- **C++20 + CMake:** tek statik ikili, çalışma zamanı gerekmez; editörden
  bağımsız. Eksi: platform başına ikili derlenmeli.
- **TypeScript (eklentinin içinde):** eklentiyle tek dil. Eksi: VS Code
  dışında, CLI ve CI'da kullanılamaz.
- **Python:** hızlı geliştirme. Eksi: kullanıcıda yorumlayıcı gerekir.

## Karar
C++20, CMake ≥ 3.20, harici bağımlılık yok.

## Sonuçlar
- `.vsix` her platform için statik bağlanmış ikiliyi taşır (`vsce --target`).
- Eklenti yalnızca arayüzdür; analiz mantığı TS'e kopyalanmaz.
