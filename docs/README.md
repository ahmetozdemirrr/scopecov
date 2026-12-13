# docs

Projenin tasarım, kapsam ve karar dokümanları.

## Buraya neler girer
- `architecture.md`: katmanlar ve veri akışı
- `roadmap.md`: kilometre taşları (M1–M5)
- `limitations.md`: aracın neyi garanti etmediği
- `decisions/`: ADR formatında karar kayıtları

## Buraya neler GİRMEZ
- Kod veya kod üreten şablonlar
- Kullanıcı örnekleri (bunlar `examples/` altında)
- Bir modülün iç ayrıntıları (bunlar ilgili `src/<modül>/README.md` içinde)

## İlişkiler
Kod hiçbir şekilde buraya bağımlı değil. Mimari ya da bağımlılık kuralını
değiştiren her değişiklik, aynı commit'te bu dokümanları ve gerekiyorsa yeni
bir ADR'yi güncellemelidir.
