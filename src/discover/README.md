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

**İlişki:** hiçbir analiz modülüne bağımlı değil; test ve yol listeleri
üretir. cli buna, collect onun ürettiği test tanımlarına dayanır.

Durum: M1 — `notes.hpp` (`.gcno` taraması); compile_commands ve test
adaptörleri M2 (`docs/decisions/0007`).
