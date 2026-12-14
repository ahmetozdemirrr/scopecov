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

Kural dışı bir `#include` derlemede yakalanmalı: her modül ayrı bir CMake
hedefi olacak ve yalnızca izinli hedeflere bağlanacak.

**Girmez:** testler (`tests/`), eklenti kodu (`extensions/`), betikler
(`scripts/`).

Durum: yalnızca `cli/main.cpp` var; diğer modüller planlandı.
