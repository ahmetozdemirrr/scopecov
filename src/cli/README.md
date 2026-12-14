# src/cli

Komut satırı girişi: argümanları okur, modülleri sırayla çağırır
(collect → parse → scope → aggregate → report), çıkış kodunu döner.

**Girer:** argüman ayrıştırma, alt komutlar, modüllerin bağlanması,
yapılandırma dosyası (`config.hpp`, `docs/config.md`) ve testlerin
planlanması (`plan.hpp`). Bu ikisi birim testlenebilsin diye kütüphanededir.

**Girmez:** analiz mantığı. Bir hesap burada yazılıyorsa yanlış yerdedir.

**İlişki:** tüm modüllere bağımlı; ona kimse bağımlı değil. VS Code eklentisi
çekirdeği bu ikili üzerinden çağırır.

Durum: M4 — `run`, `list`, `report` komutları, `--version`, `--help`;
yapılandırmada `target` bölümü (komutlar collect'te çalışır).
