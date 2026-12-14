# extensions/vscode

VS Code eklentisi için yer tutucu (TypeScript ile yazılacak).

**Girecek:**
- Kendi test denetleyicisi: testler ve case'ler Test Explorer'da (ADR 0005,
  0007).
- "Run with Coverage" profili: seçilen testler çekirdekle koşar, sonuç
  VS Code'un yerleşik kapsam görünümünde, test başına.
- Editörde seçimden kapsam hedefi oluşturma; hedef dosyasının
  (`.scopecov.yaml`) düzenlemelerle güncel tutulması (ADR 0009).

**Girmez:** analiz; eklenti çekirdek ikiliyi (`scopecov`) çağırır ve JSON
raporunu okur.

**İlişki:** çekirdeğin CLI'ına ve JSON rapor şemasına bağımlı. Başka bir
eklentiye bağımlı değil.

Durum: planlandı (M5).
