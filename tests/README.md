# tests

Çekirdeğin testleri; hepsi CTest ile koşar (`ctest --test-dir build`).

| Yer | İçerik |
|---|---|
| `CMakeLists.txt` | CLI duman testleri, modül bağımlılık kuralı (`module_deps`) |
| `unit/` | Modül başına doctest birim testleri (`unit`) |
| `integration/` | Gerçek gcc + gcov ile uçtan uca senaryolar (`integration.*`) |
| `fixtures/` | `--coverage` ile derlenen küçük C örnekleri |
| `third_party/` | doctest 2.4.11 başlığı ve lisansı (MIT) |

**Girmez:** gerçek bir gömülü kart gerektiren testler.

Entegrasyon testleri, C++ derleyicisinin yanındaki gcc ve gcov'u kullanır
(`g++-14` → `gcc-14`, `gcov-14`); bulunamazsa eklenmez.

Durum: M1 testleri var.
