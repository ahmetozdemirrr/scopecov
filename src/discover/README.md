# src/discover

Projeyi ve testleri bulur: `.gcno` dizinleri, kullanılacak gcov, testler ve
case'ler.

**Girer:**
- `compile_commands.json` okuma ve derleme dizini tarama.
- Test adaptörleri: yapılandırmadaki komut listesi, CTest
  (`ctest --show-only=json-v1`), framework adaptörleri (GoogleTest, Catch2,
  doctest case listesi).
- Derleyiciye uygun gcov'u bulma.

**Girmez:** testleri koşmak (collect), kapsam verisini yorumlamak.

**İlişki:** yalnızca support'a bağımlı; test ve yol listeleri
üretir. cli buna, collect onun ürettiği test tanımlarına dayanır.

Durum: M2 — `notes.hpp` (`.gcno` taraması), `ctest.hpp` (CTest testleri,
çalışma dizini ve ortamıyla), `cases.hpp` (doctest/gtest/catch2 case listesi
ve tek case argümanları). compile_commands okuma henüz yok.
