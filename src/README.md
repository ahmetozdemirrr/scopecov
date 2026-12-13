# src

Çekirdek uygulama kodu; her alt dizin bir modüldür.

## Modüller
| Modül | Görev |
|-------|-------|
| `core` | Kapsam veri modeli: dosya, satır, dal, koşul |
| `parse` | `gcov --json-format` çıktısını `core` modeline çevirme |
| `scope` | Kapsam hedefi tanımı, dosya/satır aralığı filtresi |
| `aggregate` | Test başına sonuçları birleştirme, fark alma |
| `collect` | Veri toplama adaptör arayüzü ve adaptörler |
| `report` | Terminal, JSON ve HTML raporlayıcılar |
| `cli` | Komut satırı girişi; modülleri birbirine bağlar |

## Bağımlılık kuralı
```
core       → (hiçbiri)
parse      → core
scope      → core
aggregate  → core
report     → core, aggregate
collect    → (hiçbir analiz modülü: parse/scope/aggregate/report/core yok)
cli        → hepsi
```
- Döngüsel bağımlılık yasaktır.
- Kural CMake hedefleri arasındaki `target_link_libraries` ile zorlanacaktır;
  izin verilmeyen bir bağlantı derleme hatasıyla sonuçlanmalıdır.
- `collect` yalnızca dosya yolları döndürür; veriyi yorumlamak `parse`'ın işidir.

## Buraya neler GİRMEZ
- Testler (`tests/`), örnekler (`examples/`), geliştirici script'leri (`scripts/`)
