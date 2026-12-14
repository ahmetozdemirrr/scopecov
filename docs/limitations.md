# Sınırlar

scopecov bir ön izleme aracıdır. Aşağıdakiler bilinçli olarak kapsam dışıdır
ya da gcov'un yapısından gelir.

## gcov ile ticari araçların farkı

- gcov derleyicinin ürettiği nesne kodunu sayar; kaynağı kendisi
  enstrümante eden ticari araçlar kaynak ifade düzeyinde ölçer. Satır ve dal
  sayıları bu yüzden aynı kodda farklı çıkabilir.
- gcov, aracın kendisi için sertifikasyon kanıtı (tool qualification) sunmaz.
  Sertifikasyon kapsam kanıtı için nitelikli araç kullanılmalıdır.
- Veri ve kontrol bağlaşımı analizi ve nesne kodu ile kaynak arasındaki
  izlenebilirlik gcov ile ölçülmez.

## MC/DC: masking

GCC'nin `-fcondition-coverage` seçeneği *masking* MC/DC uygular: bir koşulun
etkisi, kısa devre ile maskelenen diğer koşullar dikkate alınarak gösterilir.
*Unique-cause* MC/DC isteyen bir hedef için bu sonuç daha gevşektir. GCC bir
karardaki koşul sayısını da sınırlar (64); daha fazlası ölçülmez.

Test başına raporda bir testin gösterdiği çıktılar o testin kendi
koşumundandır. Birleşik sonuç, testlerin gösterdiği çıktıların birleşimidir;
GCC'nin `.gcda` birleştirmesiyle aynıdır, ama "iki testin birlikte gösterdiği"
bir bağımsızlık çifti anlamına gelmez: masking MC/DC her çıktıyı tek bir
yürütmede gösterir.

## Optimizasyon

- `-O0` dışında satırlar birleşir, kod taşınır, satır içi (inline) fonksiyon
  çağıranın sayacına karışır; satır aralığı filtresi bu yüzden yanılabilir.
  MC/DC için `-O0` kullanılmalıdır.
- Çok iş parçacıklı kodda sayaçlar `-fprofile-update=atomic` olmadan eksik
  sayılabilir.
- Enstrümante kod daha büyük ve yavaştır; zamanlamaya duyarlı testler farklı
  davranabilir.

## Kaynak ve derleme uyumu

- Sonuç, `.gcno`'yu üreten derlemedeki kaynağa aittir. Kaynak sonradan
  değiştiyse satırlar kayar; scopecov bunu algılar ve yeniden derleme ister
  (ADR 0009).
- gcov, derleyiciyle aynı sürümden olmalıdır (çapraz derleyicide
  toolchain'in kendi gcov'u).
