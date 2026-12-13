# 0004: Test framework

- Durum: Açık
- Tarih: 2026-12-13

## Bağlam
Testler CTest ile koşturulur. Şu an yalnızca CLI duman testleri var ve bunlar
framework gerektirmiyor. Birim testleri için bir framework seçilmeli.

## Seçenekler
- **GoogleTest:** yaygın, zengin özellikler. Eksi: ağır, derleme süresi.
- **Catch2 v3:** okunaklı söz dizimi, BDD tarzı bölümler. Eksi: derleme süresi.
- **doctest:** çok hafif, tek başlık. Eksi: daha küçük ekosistem.
- **Framework'süz:** `assert` + CTest. Eksi: zayıf hata mesajları.

## Karar
Henüz verilmedi. İlk birim testinden (M1) önce kapatılmalı.
