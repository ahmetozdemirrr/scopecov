# tests

Çekirdeğin testleri; hepsi CTest ile koşar (`ctest --test-dir build`).

| Dizin | İçerik |
|---|---|
| `CMakeLists.txt` | CLI duman testleri (`--version`, `--help`, bilinmeyen seçenek) |
| `unit/` | Modül başına birim testleri |
| `integration/` | Gerçek gcc + gcov ile uçtan uca senaryolar |
| `fixtures/` | `--coverage` ile derlenecek küçük C örnekleri |

**Girmez:** gerçek bir gömülü kart gerektiren testler.

Durum: duman testleri var; diğerleri planlandı. Framework: doctest
`docs/decisions/0003`.
