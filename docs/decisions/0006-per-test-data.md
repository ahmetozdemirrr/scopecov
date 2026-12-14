# 0006. Test ve case başına veri (yerel)
Durum: önerildi
Tarih: 2026-12-14

## Bağlam
gcov sayaçları süreç bitince `.gcda` dosyalarına *eklenir*. Aynı dizinde art
arda koşan testlerin verisi birikir; paralel koşanlar aynı dosyaya yazar.
MC/DC koşul sayaçları OR'lanır: iki koşum arasındaki fark MC/DC için yetmez.

## Seçenekler
1. **Her testten önce `.gcda`'ları sil:** basit. Eksi: testler sırayla koşmak
   zorunda; derleme dizinini kirletir.
2. **Her test için ayrı `GCOV_PREFIX`:** süreç `.gcda`'ları
   `GCOV_PREFIX/<yol>` altına yazar (`GCOV_PREFIX_STRIP` ile kısaltılır).
   Her test kendi ağacına yazar; derleme dizinine dokunulmaz; testler paralel
   koşabilir. gcov çalışırken ilgili `.gcno`'lar bu ağaca bağlanır ya da
   kopyalanır.
3. **Ardışık koşumların farkı:** MC/DC için yanlış.

## Karar
Önerilen: **seçenek 2.**
- **Test düzeyi:** her test (ör. bir CTest testi) bir süreç, bir önek.
- **Case düzeyi:** framework adaptörü bir test ikilisinin case'lerini listeler
  (`--gtest_list_tests`, Catch2 `--list-tests`, doctest
  `--list-test-cases`) ve her case'i kendi önekiyle ayrı süreçte koşar.
- Tek süreçte birden çok case'in ayrılması (süreç içi `__gcov_dump` /
  `__gcov_reset`) yalnızca kullanıcı test koduna bir kanca eklerse mümkündür;
  varsayılan değildir.

## Sonuçlar
- Case başına ayrı süreç, süreç başlatma maliyeti kadar yavaştır; seçilen
  case sayısı arttıkça paralel koşum bunu dengeler.
- Global durum paylaşan case'ler ayrı süreçte farklı davranabilir; adaptör
  istenirse test düzeyine düşer.
