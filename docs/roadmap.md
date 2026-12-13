# Yol haritası

Her aşama bir öncekinin üstüne kurulur. Tarih verilmez; aşamalar sıralıdır.

## M1: Yerel, tek çalıştırma
- `gcov --json-format` çıktısını okuma (`parse`)
- Kapsam hedefi tanımı ve dosya/satır aralığı filtresi (`scope`)
- Hedef bölge için satır ve dal kapsamı, terminal raporu (`report`)
- Gerçek gcc + gcov ile ilk uçtan uca entegrasyon testi
- Ön koşul: ADR 0002 (JSON), 0003 (config), 0004 (test framework) kapanmış olmalı

## M2: Test başına kapsam ve birleştirme
- Her testi ayrı koşturup sonuçları etiketleme (`collect`, `aggregate`)
- Satır → onu kapsayan testler eşlemesi
- Çalıştırmaları birleştirme ve iki çalıştırma arası fark
- JSON raporu

## M3: Koşul / MC/DC (GCC ≥ 14)
- `-fcondition-coverage` ile üretilen koşul verisini okuma
- Hedef bölge için koşul kapsamı raporu, eksik koşul çiftlerinin gösterimi
- Sınırların dokümantasyonu: [limitations.md](limitations.md)

## M4: Uzak hedef adaptörleri
- Genel adaptör arayüzü: sıfırla / çalıştır / çek
- TFTP ile veri çekme adaptörü
- Özel komut adaptörü: komutlar yapılandırma dosyasından okunur
- QEMU üzerinde uçtan uca örnek

## M5: Sunum
- Statik HTML raporu
- VS Code eklentisi (TypeScript): editörde hedef bölge ve kapsam işaretleri
