# include/scopecov

Dışa açık başlıklar: eklenti ya da başka bir araç çekirdeği kütüphane olarak
kullanırsa göreceği arayüz.

**Girer:** kararlı tipler ve fonksiyon bildirimleri. Şimdilik yalnızca
`version.hpp` (sürüm `CMakeLists.txt`'teki `project(VERSION)`'dan gelir).

**Girmez:** modüllerin iç başlıkları (`src/<modül>/` altında kalır),
uygulama kodu, platforma özgü ayrıntılar.

**İlişki:** tüm modüller buradan okuyabilir; bu dizin hiçbir modüle bağımlı
değildir.

Durum: planlandı (yalnızca sürüm başlığı var).
