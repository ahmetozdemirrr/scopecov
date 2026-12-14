# src/cli

Komut satırı girişi: argümanları okur, modülleri sırayla çağırır
(collect → parse → scope → aggregate → report), çıkış kodunu döner.

**Girer:** argüman ayrıştırma, alt komutlar, modüllerin bağlanması.

**Girmez:** analiz mantığı. Bir hesap burada yazılıyorsa yanlış yerdedir.

**İlişki:** tüm modüllere bağımlı; ona kimse bağımlı değil. VS Code eklentisi
çekirdeği bu ikili üzerinden çağırır.

Durum: `--version` ve `--help` var; diğer komutlar planlandı.
