# src/core

Kapsam veri modeli: dosya, fonksiyon, satır, dal, koşul ve bunların
sayaçları. Diğer tüm analiz modüllerinin ortak dili.

**Girer:** veri tipleri, satır aralığı gibi küçük değer tipleri, temel
sorgular (ör. bir satırın kapsanıp kapsanmadığı).

**Girmez:** dosya okuma, biçim ayrıştırma, çıktı biçimlendirme, süreç
çalıştırma.

**İlişki:** hiçbir modüle bağımlı değil. parse, scope, aggregate, report ve
cli buna bağımlı.

Durum: M1 — `model.hpp` (dosya, satır, dal, fonksiyon), `path.hpp`; koşullar M3.
