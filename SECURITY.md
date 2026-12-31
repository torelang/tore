# Güvenlik Bildirimi / Security Policy

`töre` açık temel çekirdeğinde (`.töre v0.2`), `Lean 4` sözleşme modelinde veya `Mühür-240 v1.0` ölçüm kümesinde bir güvenlik açığı ya da hata bulursan lütfen herkese açık issue açmadan önce doğrudan e-postayla bildir.

- **E-posta:** `iletisim@tore-dili.org`
- **PGP açık anahtar:** https://tore-dili.org/pgp.asc
- **Parmak izi:** `C141 9797 4C14 7D89 1A62 9887 3C04 9B30 9E94 B843` (`Ed25519`, son kullanma: `29 Aralık 2028`)

## Kapsam içi

- Açık bilgi akışı denetiminde (`sır -> gönder`, `veri -> emir`, `maskele -> 0`) atlatma durumları
- `dil/src/` C99 derleyicisinde bellek güvenliği veya tanımsız davranış (`ASan+UBSan` bulgusu)
- `kullan "..."` göreceli modül yolu kaçışları
- `kanit/ToreV02IfcKanit.lean` içinde kapsam iddiasıyla çelişen modelleme hataları

## Bilinen kapsam dışı

- Örtük denetim akışı (sır üzerine dallanma)
- Zamanlama, güç tüketimi ve önbellek yan kanalları
- Güven sınırının içindeki hatalı `dış` FFI bildirimleri
- İşletim sistemi düzeyinde kumkutusu / çekirdek izolasyonu
