# tests/fixtures

`--coverage` (ve MC/DC için `-fcondition-coverage`) ile derlenecek küçük C
örnekleri. Her örnek tek bir durumu gösterir: dallar, kısa devreli koşullar,
inline fonksiyon, birden çok dosya.

**Girer:** C kaynakları ve her biri için kısa bir açıklama.

**Girmez:** üretilmiş `.gcno`/`.gcda`/`.gcov` dosyaları (derlemede oluşur,
`.gitignore`'da).

**İlişki:** `integration/` testleri bunları kullanır.

Durum: planlandı.
