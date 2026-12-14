# src/parse

`gcov --json-format` çıktısını okuyup core modeline çevirir.

**Girer:** gcov JSON okuyucu (satır, dal, GCC ≥ 14 ile `conditions`),
biçim sürümü denetimi.

**Girmez:** gcov'u çalıştırmak ve gcov akışını açmak (collect), filtreleme
(scope).

**İlişki:** core ve support'a bağımlı. cli buna bağımlı.

Durum: M1 — `gcov_json.hpp` (satır, dal,
fonksiyon, `gcov -g` ile koşullar), `gcov --stdout --json-format`
(`docs/decisions/0002`). M2.1: `report_json.hpp`, scopecov'un kendi JSON
raporunu (biçim 1) geri okur; `scopecov diff` kullanır.
