# scripts

Geliştiricilere yönelik yardımcı script'ler.

## Buraya neler girer
- Format kontrolü (`clang-format`), yerel CI benzetimi, fixture üretimi gibi
  tekrar eden geliştirme görevleri

## Buraya neler GİRMEZ
- Aracın çalışması için gereken kod (çekirdek `src/` altında)
- Belirli bir uzak hedefe özgü script'ler (kullanıcı kendi deposunda tutar)

## İlişkiler
- Neye bağımlı: derleme sistemi ve standart geliştirici araçları.
- Kim bağımlı: geliştiriciler; ileride CI.

Durum: planlandı.
