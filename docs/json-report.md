# JSON raporu

`scopecov run --json FILE` terminal raporunun yanında makinenin okuyacağı bir
rapor yazar. VS Code eklentisi ve `scopecov diff` bunu okur. Biçim sürümü `format` alanındadır;
uyumsuz bir değişiklik sürümü artırır.

```json
{
  "format": 1,
  "tests": [{"name": "unit/positive", "status": 0}],
  "targets": [{
    "label": "src/sign.c@sign",
    "path": "/home/me/proj/src/sign.c",
    "has_data": true,
    "stale": false,
    "summary": {
      "lines": {"covered": 5, "total": 6},
      "branches": {"covered": 3, "total": 4},
      "functions": {"covered": 1, "total": 1},
      "conditions": {"covered": 3, "total": 4}
    },
    "lines": [{"line": 3, "count": 4, "branches": [2, 2],
               "conditions": [{"outcomes": 4, "covered": 3, "not_true": [], "not_false": [1]}],
               "tests": [0]}],
    "functions": [{"name": "sign", "first_line": 1, "last_line": 8, "count": 4}]
  }]
}
```

- `tests`: koşulan testler; `status` çıkış kodudur.
- `targets`: yapılandırmadaki `scope` sırasıyla. `has_data` false ise hiçbir
  enstrümanlı nesne o dosyayı derlememiştir; `lines` boştur. `stale` true
  ise kaynak dosya `.gcno`'sundan yenidir: satırlar kaynağa uymayabilir,
  yeniden derlenmeli.
- `lines[].tests`: satırı en az bir kez çalıştıran testlerin `tests`
  dizisindeki sıra numaraları.
- `lines[].branches`: satırdaki her dal yayının çalışma sayısı.
- `lines[].conditions`: satırdaki her karar (GCC ≥ 14, `-fcondition-coverage`;
  yoksa boş). `outcomes` koşul sayısının iki katıdır; `not_true`/`not_false`
  doğru/yanlış değeri gösterilmemiş koşulların 0'dan sıra numaralarıdır.
  `summary.conditions` bunların toplamıdır.
- Yollar mutlak ve `/` ayraçlıdır.
