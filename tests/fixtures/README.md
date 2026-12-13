# tests/fixtures

Entegrasyon testlerinde `--coverage` ile derlenecek küçük C örnekleri.

## Buraya neler girer
- Her biri belirli bir kapsam durumunu gösteren küçük `.c` dosyaları
  (ör. kısmen kapsanan dal, çok koşullu karar, hiç çağrılmayan fonksiyon)
- Gerekirse beklenen sonuç dosyaları

## Buraya neler GİRMEZ
- Derleme çıktıları (`*.gcno`, `*.gcda`, `*.gcov`; `.gitignore` dışlar)
- Gerçek projelerden kopyalanmış kod

## İlişkiler
- Neye bağımlı: hiçbir şey (bağımsız C kaynakları).
- Kim bağımlı: `integration/`.

Durum: planlandı.
