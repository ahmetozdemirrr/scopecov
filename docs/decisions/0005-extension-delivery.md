# 0005. VS Code eklentisi
Durum: önerildi
Tarih: 2026-12-14

## Bağlam
Eklenti herhangi bir C/C++ projesinde çalışmalı ve başka bir eklentiye
bağlı olmamalı. Test seçimi, kod bloğu seçimi ve sonucun editörde
gösterilmesi gerekiyor.

## Seçenekler
- **Kendi arayüzümüz:** ağaç görünümü, dekorasyonlar, rapor paneli. Tam
  denetim. Eksi: çok kod; VS Code'un yerleşik test ve kapsam arayüzünü
  tekrar eder.
- **VS Code'un Testing ve Test Coverage API'si:** eklenti kendi test
  denetleyicisini (TestController) kaydeder, testleri ve case'leri Test
  Explorer'da gösterir, bir "Run with Coverage" profili sunar; sonuç
  yerleşik kapsam görünümünde (satır, dal, test başına) görünür. Eksi:
  başka bir eklentinin (ör. CMake Tools) test ağacına kapsam profili
  eklenemez; testleri kendimiz keşfederiz (ADR 0007).

## Karar
Önerilen: **Testing + Test Coverage API**, kendi test denetleyicimizle.
Kapsam hedefi editörde seçimden eklenir ("Kapsam hedefine ekle"), hedef
dosyasına (`.scopecov.yaml`) yazılır; yerleşik görünüm yalnızca hedef
bölgeyi gösterir. Gereken en düşük VS Code sürümü, kullanılacak API
alanlarına göre uygulamada belirlenir.

## Sonuçlar
- Çekirdek ikili, platform başına `.vsix` içinde taşınır (`vsce --target`).
- Eklenti analiz yapmaz; çekirdeğin JSON raporunu VS Code nesnelerine çevirir.
