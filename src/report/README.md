# src/report

Analiz sonucunu kullanıcıya sunar.

## Buraya neler girer
- Terminal raporu (M1), JSON raporu (M2), statik HTML raporu (M5)
- Raporda kullanılan MC/DC yönteminin (masking) belirtilmesi

## Buraya neler GİRMEZ
- Hesaplama: yüzdeler ve birleştirme `core` / `aggregate` tarafından sağlanır
- VS Code eklentisi (`extensions/vscode`, JSON raporunu tüketir)

## İlişkiler
- Neye bağımlı: `core`, `aggregate`.
- Kim bağımlı: `cli`.

Durum: planlandı.
