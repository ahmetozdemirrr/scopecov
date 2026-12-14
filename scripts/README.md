# scripts

Geliştirici yardımcı betikleri.

**Girer:** `check_module_deps.cmake` (src/README.md'deki bağımlılık kuralı,
`module_deps` testi).

**Girecek:** biçim denetimi (`clang-format --dry-run`), statik ikili derleme,
`.vsix` içine platform ikililerini koyma.

**Girmez:** aracın parçası olan kod, CI tanımları (`.github/workflows/`).

**İlişki:** hiçbir modül bunlara bağımlı değil.

Durum: bağımlılık denetimi var; diğerleri planlandı.
