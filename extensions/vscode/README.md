# extensions/vscode

VS Code eklentisi için yer tutucu.

## Buraya neler girer
- TypeScript ile yazılacak eklenti (M5): editörde hedef bölgenin ve
  satır/dal/koşul kapsamının gösterimi, test başına kapsam görünümü

## Buraya neler GİRMEZ
- Kapsam analizi: eklenti hesaplama yapmaz, `scopecov` çıktısını tüketir
- C++ çekirdek kodu

## İlişkiler
- Neye bağımlı: `scopecov` ikilisi ve JSON rapor formatı (`report`).
- Kim bağımlı: hiçbir şey.

Durum: planlandı (M5).
