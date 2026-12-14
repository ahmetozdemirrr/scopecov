# tests/fixtures

`--coverage` (ve MC/DC için `-fcondition-coverage`) ile derlenecek küçük C
örnekleri. Her örnek tek bir durumu gösterir: dallar, kısa devreli koşullar,
inline fonksiyon, birden çok dosya.

**Girer:** C kaynakları ve her biri için kısa bir açıklama.

**Girmez:** üretilmiş `.gcno`/`.gcda`/`.gcov` dosyaları (derlemede oluşur,
`.gitignore`'da).

**İlişki:** `integration/` testleri bunları kullanır.

Durum: M2 — `classify.c` (kısa devreli koşul, hiç çağrılmayan fonksiyon),
`sign.c` + `sign_test.cpp` (iki doctest case'i; case başına kapsam),
`both.c` + `both_test.cpp` (`a && b`; MC/DC ancak üç case birlikte tamam),
`remote_main.c` (dosya sistemi olmayan hedef taklidi; `both.c`'yi gcov akışıyla gönderir).
