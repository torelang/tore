# töre `v0.2` (Tam `64/64` Komut)

`töre v0.2`, saf ISO C99 ile yazılmış, tam `64` Türkçe komutlu, sıfır kayan noktalı (`0` `float`/`double`), `system`/`popen` çağrısı içermeyen ve hiçbir dış kütüphaneye bağımlı olmayan açık bilgi-akışı güvenliği (IFC) derleyicisidir.

## Özellikler

- **Tam `64` Türkçe komut:** Güvenlik (`engel`, `yasa`, `tuzak`, `ölç`, `uzlaş`, `maskele`, `onayla`, `gönder`, `emir`), koltuk/geri alma/yığın (`yükle`, `kopyala`, `takas`, `sıfırla`, `tut`, `geri`, `yığına_koy`, `yığından_al`), metin/bellek (`birleştir`, `dizi_kıyas`), tablo/SHA-256 (`tablo_bak`, `özetle`), 5-trit (`trit5_kodla`, `trit5_çöz`, `trit5_tuzak`, `trit5_tart`), döngü-içi güvenli `atla` (`continue`), `girdi_oku` ve akış komutları (`daralt`, `genişlet`, `tart`, `eşik`, `seç`, `iken`, `dur`).
- **Bilgi akışı güvenliği (IFC):** `takas`, `sıfırla`, `tut`/`geri`, `yığına_koy`/`yığından_al`, `dizi_kıyas`, `özetle`, `atla` ve `girdi_oku` tam etiket birleşimi ve dal yalıtımıyla korunur.
- **Yıkıcı maskeleme ve sıkı denetim:** `maskele` sabit `0` üretir (geri çevrilemez); döngülerde (`yinele`, `iken`, `atla`) etiket sabit noktası tekrarlı geçişle hesaplanır; `bellek`, `harf`, `bayt_alan`, `durum`, `dilimle` ve `metin_isle` için `sır` ve `veri` etiketleri işlevler arasında taşınır; ham `bellek_yaz` sonrası `alan_oku` tür etiketini atlayamaz; `çağır` argümanlarında `sır` yalnız `sır` parametreye, `veri` yalnız `veri` veya `sır` parametreye geçebilir (`alan_yaz` için de aynı kural geçerlidir).
- **Güvenli modül sistemi (`kullan "goreli/yol.töre"`):** Yalnız göreli `.töre` yollarına izin verir; `/`, `..`, `\`, döngüsel modül ve çift ekleme fail-closed denetlenir (`derinlik <= 16`, `toplam <= 64`).
- **Sabit sınırlar:** `1 MiB` kaynak, `128` değişken/koltuk, `256` işlev, `16384` bellek hücresi, `4 MiB` `bayt_alan`, `256` `gönder`/`emir` kanalı, `256` yığın ve `64` `tut` kaydı.
- **Yerel standart köprü (`lib/tore_std.{h,c}` + `--std`):** `tore_std_zaman_*`, `tore_std_bellek_ekle`, `tore_std_kanit_durum`, `tore_std_hash64` ve `tore_std_yaz_satir` saf ISO C99 ile bağlanır (sıfır dış bağımlılık, sıfır `malloc`).

## İlk 5 Dakika (`make verify`)

Ağ bağlantısı ve ek paket olmadan altı kapıyı birlikte çalıştırmak için:

```sh
make verify
```

Bu komut sırasıyla derleme (`all`), birim testleri (`test`, `48/48`), öz-derleme sabit nokta kontrolü (`selfhost`, `gen2 == gen3`), sıfır-float / yasak çağrı / hijyen taraması (`leak-check`), `ASan + UBSan` bellek ve tanımsız davranış denetimi (`sanitize`) ve üç canlı örneği (`verify-examples`) doğrular (`TORE_V02_VERIFY: GEÇTİ (6/6)`).

Örnek komutlar ve beklenen çıkış kodları:

```sh
./tore --denetle ornekler/01_sir_engeli.töre      # çıkış kodu 3 (TORE_SIR_SIZINTI, ham sır yazdırılmaz)
./tore --calistir ornekler/02_maskeli_cikis.töre  # çıkış kodu 0 (gonder[0]=0, ham sır yazdırılmaz)
./tore --denetle ornekler/03_dis_veri_engeli.töre # çıkış kodu 4 (TORE_VERI_EMIR, yardım satırı döner)
./tore --calistir ornekler/fabrika_nabiz.töre --std
```

## Tehdit Modeli ve Kapsam Dışı (Neyi Kanıtlamaz?)

- Bu araç, tanımlanmış bilgi akışı (`sır`, `veri`, `maskele`, `onayla`) politikalarını derleme anında denetler; dış kaynaklı `veri` güvenilmez kabul edilir.
- Amaç, modellenen kanallar üzerinde maskesiz `sır` çıkışını (`TORE_SIR_SIZINTI`) ve onaysız `veri -> emir` geçişini (`TORE_VERI_EMIR`) engellemektir.
- Politika tanımları, `onayla` adımı ve `dış` FFI bildirimleri güven sınırının içindedir; `dış` işlevlerin dönüş etiketi bildirime dayanır.
- Etiketlenmemiş sırların otomatik keşfi garanti edilmez; örtük denetim akışı (ör. sır üzerine koşul dalları) ve zamanlama/güç/önbellek yan kanalları kapsam dışıdır.
- Çalışma zamanı yalıtımı veya işletim sistemi kumkutusu sağlamaz; `src/tore_cli.c` `--ikili`/`--calistir` akışında `fork` + `execvp` kullanır (`system`/`popen` yoktur).
- `oz_derleyici/oz_derleyici.töre` güvenlik denetimi C99 derleyicisinden daha dardır (`maskele -> 0` her ikisinde uygulanmıştır).
- Öz-derleme sabit noktası (`gen2 == gen3`) derleme belirlenimliliğini gösterir, derleyicinin hatasız veya arka kapısız olduğunu tek başına kanıtlamaz.
- `make verify` ve `ASan + UBSan` geçişleri biçimsel doğrulama veya açık bulunmadığının kanıtı değildir.
