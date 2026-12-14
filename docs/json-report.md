# JSON raporu

`scopecov run --json FILE` terminal raporunun yanında makinenin okuyacağı bir
rapor yazar (VS Code eklentisi bunu okuyacak). Biçim sürümü `format` alanındadır;
uyumsuz bir değişiklik sürümü artırır.

```json
{
  "format": 1,
  "tests": [{"name": "unit/positive", "status": 0}],
  "targets": [{
    "label": "src/sign.c@sign",
    "path": "/home/me/proj/src/sign.c",
    "has_data": true,
    "summary": {
      "lines": {"covered": 5, "total": 6},
      "branches": {"covered": 3, "total": 4},
      "functions": {"covered": 1, "total": 1}
    },
    "lines": [{"line": 3, "count": 4, "branches": [2, 2], "tests": [0]}],
    "functions": [{"name": "sign", "first_line": 1, "last_line": 8, "count": 4}]
  }]
}
```

- `tests`: koşulan testler; `status` çıkış kodudur.
- `targets`: yapılandırmadaki `scope` sırasıyla. `has_data` false ise hiçbir
  enstrümanlı nesne o dosyayı derlememiştir; `lines` boştur.
- `lines[].tests`: satırı en az bir kez çalıştıran testlerin `tests`
  dizisindeki sıra numaraları.
- `lines[].branches`: satırdaki her dal yayının çalışma sayısı.
- Yollar mutlak ve `/` ayraçlıdır.
