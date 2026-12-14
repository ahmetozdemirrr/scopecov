# src

Çekirdeğin modülleri. Her alt dizin bir modüldür ve kendi README'si vardır.

## Bağımlılık kuralı

| Modül | Bağımlı olabileceği |
|---|---|
| core | hiçbiri |
| discover | hiçbir analiz modülü |
| parse | core |
| scope | core |
| aggregate | core |
| report | core, aggregate |
| collect | hiçbir analiz modülü (core, parse, scope, aggregate, report değil) |
| cli | hepsi; modülleri birbirine bağlayan tek yer |

Kural dışı bir `#include`'u `module_deps` testi yakalar
(`scripts/check_module_deps.cmake`). Modüller `src/<modül>/` altında durur ve
birbirini `#include "<modül>/<dosya>.hpp"` ile alır.

**Girmez:** testler (`tests/`), eklenti kodu (`extensions/`), betikler
(`scripts/`).

Durum: M1 modülleri var (core, parse, scope, aggregate, report, discover,
collect, cli).
