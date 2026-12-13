# tests/integration

Gerçek gcc + gcov ile uçtan uca senaryolar.

## Buraya neler girer
- `fixtures/` altındaki örnekleri `--coverage` ile derleyen, çalıştıran ve
  `scopecov` çıktısını beklenen sonuçla karşılaştıran testler
- GCC ≥ 14 gerektiren koşul/MC/DC senaryoları (eski derleyicide atlanır)

## Buraya neler GİRMEZ
- Saf mantık testleri (`unit/`)
- Ağ veya gerçek donanım gerektiren testler (uzak adaptörler ayrıca ele alınacak)

## İlişkiler
- Neye bağımlı: `scopecov` ikilisi, sistemdeki gcc/gcov, `fixtures/`.
- Kim bağımlı: CTest, CI.

Durum: planlandı.
