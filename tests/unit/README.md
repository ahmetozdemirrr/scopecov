# tests/unit

Modül başına, hızlı ve G/Ç'siz birim testleri.

## Buraya neler girer
- `core`, `parse`, `scope`, `aggregate`, `report` için testler
- Küçük, elle yazılmış gcov JSON parçaları (test içinde veya yanında)

## Buraya neler GİRMEZ
- Derleyici veya gcov çalıştıran testler (`integration/`)

## İlişkiler
- Neye bağımlı: test ettiği modül ve seçilecek framework (ADR 0004).
- Kim bağımlı: CTest, CI.

Durum: planlandı.
