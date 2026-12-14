# 0009. Değişen kaynak kod
Durum: önerildi
Tarih: 2026-12-14

## Bağlam
Kapsam hedefi kullanıcının kendi kodudur ve sürekli değişir. Satır
numarasıyla tanımlanmış bir hedef, kod düzenlenince yanlış bölgeyi gösterir;
eski bir derlemenin verisi yeni kaynağa uymaz.

## Karar
Önerilen:
- Hedef üç biçimde tanımlanabilir: dosyanın tamamı, fonksiyon adı (en
  dayanıklısı), satır aralığı.
- Satır aralıkları eklentide editör düzenlemeleriyle birlikte kaydırılır ve
  hedef dosyasına geri yazılır.
- Kaynak dosya, `.gcno`'sundan daha yeniyse ya da gcov'un kaynağa ait
  kontrol bilgisi tutmuyorsa sonuç "eski derleme" olarak işaretlenir ve
  yeniden derleme önerilir; sessizce yanlış satır gösterilmez.

## Sonuçlar
- Fonksiyon adıyla hedef, gcov JSON'undaki fonksiyon başlangıç/bitiş
  satırlarından çözülür; adı değişen fonksiyon hata verir.
