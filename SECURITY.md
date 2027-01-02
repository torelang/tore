# Güvenlik Bildirimi / Security Policy

`töre` açık temel çekirdeğinde (`.töre v0.2`), `Lean 4` sözleşme modelinde veya `Mühür-240 v1.0` ölçüm kümesinde bir güvenlik açığı ya da hata bulursan lütfen herkese açık issue açmadan önce doğrudan e-postayla bildir.

- **E-posta:** `iletisim@tore-dili.org` · **Resmî giden / şifreli kutu (Proton):** `tore-dili@proton.me`
- **PGP açık anahtar:** https://tore-dili.org/pgp.asc
- **Parmak izi:** `C141 9797 4C14 7D89 1A62 9887 3C04 9B30 9E94 B843` (`Ed25519`, son kullanma: `29 Aralık 2028`)

## Kapsam içi

- Açık veri akışı denetiminde (`sır -> gönder`, doğrudan `veri -> emir`, `maskele -> 0`) örtük kontrol akışı kullanmayan atlatma durumları
- `dil/src/` C99 derleyicisinde bellek güvenliği veya tanımsız davranış (`ASan+UBSan` bulgusu)
- `kullan "..."` göreceli modül yolu kaçışları
- `kanit/ToreV02IfcKanit.lean` içinde kapsam iddiasıyla çelişen modelleme hataları

## Bilinen kapsam dışı

- Örtük denetim akışı: `sır` koşullu dallanma ve döngüler (`ise`, `yinele`, `iken` — ör. `gizli yinele`) ve `veri` koşullu dallanma/döngüyle (`ise`, `yinele`, `iken`) `emir` çağrılması (`Lean 4` soyut modeli koşul kısıtı koyarken `.töre v0.2` C99 derleyicisi bu programları `rc=0` kabul eder)
- Çalışma anı hata ve çıkış kodu kanalları (taşma, sıfıra bölme)
- Zamanlama, güç tüketimi ve önbellek yan kanalları
- Güven sınırının içindeki hatalı etiketlemeler, `dış` FFI bildirimleri ve `onayla` adımının çalışma anı insan onayı olarak doğrulanması (`onaylı` derleme-zamanı programcı beyanıdır)
- İşletim sistemi düzeyinde kumkutusu / çekirdek izolasyonu
- `Lean 4` soyut sözleşme modeli ile C99 derleyicisi arasındaki çeviri eşdeğerliği
