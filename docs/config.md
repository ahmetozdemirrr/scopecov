# Yapılandırma dosyası

`scopecov run` ve `scopecov list` bir YAML dosyası okur (genelde
`scopecov.yaml`). Desteklenen YAML alt kümesi ADR 0002'dedir: blok eşleme ve
listeler, `[a, b]` biçiminde düz listeler, tırnaklı/tırnaksız değerler, `#`
yorumları. Bilinmeyen anahtar hatadır ve satırını söyler. Göreli yollar
yapılandırma dosyasının dizinine göre çözülür.

```yaml
build:
  dir: build              # zorunlu; .gcno dosyaları burada aranır
  gcov: gcov-14           # varsayılan: gcov (derleyiciyle aynı sürüm olmalı)
  ctest: ctest            # varsayılan: ctest

tests:                    # yoksa ya da boşsa: CTest'in bütün testleri
  - unit_tests            # kısa yazım: "- ctest: unit_tests"
  - ctest: parser_tests
    framework: gtest      # doctest | gtest | catch2: her case ayrı koşar
    cases: [Lexer.Empty]  # yoksa: framework'ün listelediği bütün case'ler
  - run: ./build/tool --self-test   # kabuk komutu (Windows'ta cmd.exe)
    name: tool            # run için zorunlu; "/" içeremez
    cwd: build            # varsayılan: CTest'inki ya da bu dosyanın dizini

scope:                    # zorunlu; raporlanacak bölgeler
  - src/parser.c:120-188  # DOSYA[:ARALIKLAR][@FONKSİYONLAR], --target gibi
  - file: src/lexer.c
    lines: [10-20, 42]
    functions: [next_token]

collect:
  jobs: 4                 # aynı anda koşan test; varsayılan 1
  work: build/.scopecov   # geçici dizin; varsayılan <build.dir>/.scopecov
```

## Testler nasıl koşar

Her test (ya da framework verilmişse her case) ayrı bir süreçtir ve kendi
`GCOV_PREFIX` dizinine yazar (ADR 0006). Derleme ağacındaki `.gcda`
dosyalarına dokunulmaz. Koşum bitince geçici dizin silinir.

Test adları `<test>` ya da `<test>/<case>` biçimindedir. `scopecov list`
bunları yazar; `scopecov run --test AD` yalnızca o testi ya da o testin
case'lerini koşar.

Bir test sıfırdan farklı kodla çıkarsa kapsamı yine sayılır; raporda çıkış
kodu yazılır.

## Framework'ler

| framework | Case listesi | Tek case |
|---|---|---|
| doctest | `--list-test-cases` | `--test-case=AD` (`,` yerine `?` joker) |
| gtest | `--gtest_list_tests` | `--gtest_filter=Suite.Test` |
| catch2 | `--list-tests --verbosity quiet` (v3) | ad, `\ , [ ]` kaçışlı |
