# Sınırlar

scopecov geliştirme sırasında hızlı geri bildirim için tasarlanmıştır.
**Sertifikasyon kanıtı üretmez.** Aşağıdaki farklar bilinçli olarak kabul edilir.

## gcov ve ticari kapsam araçları

- **Araç yeterliliği yok.** Güvenlik kritik standartlar (ör. DO-178C,
  ISO 26262) kapsam aracının nitelendirilmesini ister. gcov ve scopecov için
  böyle bir nitelendirme paketi yoktur.
- **Kaynak değil, derleyici seviyesi ölçüm.** gcov, derleyicinin ürettiği
  temel bloklar ve kenarlar üzerinden sayar. Dallar kaynak koddaki karar
  noktalarına birebir karşılık gelmeyebilir: istisna yolları, kısa devre
  değerlendirme ve derleyicinin eklediği kontroller ek dal olarak görünür.
- **Nesne kodu kapsamı yok.** Kaynak ile makine kodu arasındaki izlenebilirlik
  analizi yapılmaz.

## MC/DC: masking yaklaşımı

GCC 14 ile gelen `-fcondition-coverage`, MC/DC'yi **masking** yöntemiyle
ölçer: bir koşulun etkisi, diğer koşulların sonucu maskelediği durumlar
dikkate alınarak değerlendirilir. Bazı süreçler **unique-cause** MC/DC
bekler; bu, masking'den daha katıdır. Bu nedenle scopecov'un "tam MC/DC"
dediği bir karar, unique-cause ölçütüne göre eksik olabilir. Raporlar
kullanılan yöntemi açıkça belirtecektir.

## Optimizasyonun kapsam verisine etkisi

- `-O0` dışındaki seviyelerde satırlar birleşebilir, yeniden sıralanabilir
  veya tamamen kaybolabilir; ölü kod elenir, sabit katlama dalları yok eder.
- Satır içi açılan (inline) fonksiyonların sayaçları çağıran yere dağılabilir.
- Bu nedenle kapsam ölçümü için `-O0 --coverage` önerilir. Farklı
  optimizasyon seviyeleriyle derlenmiş çalıştırmaların birleştirilmesi
  anlamlı sonuç vermeyebilir.

## Diğer

- Kapsam hedefi satır aralıklarıyla tanımlanır; kaynak değişince aralıklar
  kayabilir. Hedefin güncel tutulması kullanıcının sorumluluğundadır.
- Uzak hedeflerde sayaç verisinin bütünlüğü, kullanılan aktarım komutlarına
  bağlıdır; scopecov veriyi doğrulamaya çalışır ama garanti veremez.
