# tests/unit

Modül başına birim testleri; her test tek modülü, bellekteki veriyle sınar.

**Girer:** core, parse, scope, aggregate, report testleri; parse için
elle yazılmış küçük gcov JSON örnekleri.

**Girmez:** gcc/gcov çalıştıran testler (`integration/`), collect
adaptörlerinin dış süreçli testleri.

**İlişki:** test edilen modüle ve seçilecek framework'e bağımlı.

Durum: M1 — json, gcov_json, aggregate, scope, report (`docs/decisions/0003`).
