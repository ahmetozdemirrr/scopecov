# tests

Projenin testleri; hepsi CTest üzerinden koşturulur.

## Buraya neler girer
- `unit/`: modül başına birim testleri
- `integration/`: gerçek gcc + gcov ile uçtan uca senaryolar
- `fixtures/`: `--coverage` ile derlenecek küçük C örnekleri

## Buraya neler GİRMEZ
- Kullanıcıya yönelik örnekler (`examples/`)
- Benchmark'lar

## İlişkiler
- Neye bağımlı: test edilen modüller; framework kararı için ADR 0004.
- Kim bağımlı: CI (`.github/workflows/ci.yml`).

Durum: şu an yalnızca kök `CMakeLists.txt` içindeki CLI duman testleri var;
birim ve entegrasyon testleri planlandı.
