# target

Kapsam verisini dosya sistemi olmayan bir hedeften (kart, emülatör) almak
için hedefe eklenen yardımcı C kodu (ADR 0008). Hedef sayaçları bir **gcov
akışı** olarak gönderir; scopecov bunu ana makinede `.gcda` dosyalarına
geri çevirir.

| Dosya | İçerik |
|---|---|
| `scopecov_target.h/.c` | `scopecov_dump` (ikili akış), `scopecov_dump_text` (konsol için hex satırları), `scopecov_reset` (sayaçları sıfırlar) |
| `gcov_info.ld` | ELF bağlayıcı betiği parçası: `.gcov_info` bölümünün başı ve sonu |
| `gcov_info_pe.ld` | Aynısı, PE/COFF (MinGW) için |

## Kullanım

1. Ölçülecek kodu `--coverage -fprofile-info-section` ile derleyin (MC/DC için
   `-fcondition-coverage -O0` de). GCC ≥ 12 gerekir.
2. `scopecov_target.c`'yi **`--coverage` olmadan** derleyip hedefe ekleyin.
3. Bağlarken `-Wl,-T,gcov_info.ld` verin; kendi bağlayıcı betiğiniz varsa
   içindeki çıktı bölümünü oraya taşıyın. `--coverage` libgcov'u getirir.
4. Test bitince sayaçları gönderin:
   - Konsol/seri hat: `scopecov_dump_text(uart_putc, 0);`. scopecov testin
     çıktısında `scopecov-stream-begin` … `scopecov-stream-end` bloklarını
     arar; satır başındaki zaman damgası gibi önekler sorun olmaz.
   - Başka bir kanal: `scopecov_dump(yaz, ctx)` ile ikili akışı alıp bir
     dosyaya koyun; yapılandırmadaki `target.fetch` komutu onu testin
     `{out}` dizinine getirir.
5. Aynı açılışta birden çok test koşuyorsa her testten önce
   `scopecov_reset()` çağırın (ya da `target.reset` ile hedefi yeniden
   başlatın).

Yapılandırma: `docs/config.md` (`target` bölümü).

## Sınırlar

- `scopecov_reset`, libgcov'un iç yapısını (`struct gcov_info`) kullanır.
  Yapı GCC 12–16'da aynıdır; sayaç türü sayısı sürüme göre seçilir. Daha
  yeni bir GCC'de dosya derlenmez (`#error`), tablo güncellenmelidir.
- Yalnızca `--coverage` sayaçları desteklenir; değer profillemesi
  (`-fprofile-generate`) bellek ayırır ve burada ayırıcı yoktur.
- Bir testte aynı nesne birden çok kez gönderilirse sonuncusu geçerlidir.
