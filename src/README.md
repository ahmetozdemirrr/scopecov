# src

Çekirdeğin modülleri. Her alt dizin bir modüldür ve kendi README'si vardır.

## Bağımlılık kuralı

| Modül | Bağımlı olabileceği |
|---|---|
| core | hiçbiri |
| support | hiçbiri |
| discover | support |
| parse | core, support |
| scope | core |
| aggregate | core |
| report | core, aggregate |
| collect | support (analiz modülleri değil) |
| cli | hepsi; modülleri birbirine bağlayan tek yer |

Kural dışı bir `#include`'u `module_deps` testi yakalar
(`scripts/check_module_deps.cmake`). Modüller `src/<modül>/` altında durur ve
birbirini `#include "<modül>/<dosya>.hpp"` ile alır.

**Girmez:** testler (`tests/`), eklenti kodu (`extensions/`), betikler
(`scripts/`).

Durum: M2. support (JSON, YAML, süreç) eklendi; JSON okuyucu parse'tan
buraya taşındı.
