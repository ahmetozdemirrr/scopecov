# include/scopecov

Projenin public başlıkları: kütüphane olarak kullanılacak arayüzler.

## Buraya neler girer
- Kararlı, dışarıya açık tipler ve fonksiyon bildirimleri
- Şimdilik yalnızca `version.hpp` (sürümün tek kaynağı; CMake buradan okur)

## Buraya neler GİRMEZ
- Modül içi yardımcılar ve uygulama ayrıntıları (bunlar `src/<modül>/` altında)
- Harici kütüphane başlıklarını dışarı sızdıran tipler

## İlişkiler
- Neye bağımlı: yalnızca standart kütüphane.
- Kim bağımlı: `src/` altındaki tüm modüller ve ileride harici kullanıcılar.

Durum: planlandı (yalnızca `version.hpp` mevcut).
