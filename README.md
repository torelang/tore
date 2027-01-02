# töre

**töre ile düşüncelerin seninle kalsın.**

`töre`, yapay zekâ çağında makinenin sınırını derleme zamanında çizen, sıfır bağımlılıklı, saf ISO C99 açık bir Türkçe güvenlik dilidir. Türkçenin kanıt kipinden (`onayladı` `-dı` dolaylılık işareti taşımaz / `onaylamış` `-mış` çoğu kez dolaylıdır) ve olumsuzluk ekinden (`-ma/-me`) **esinlenen** bir açık-akış tasarımı sunar; ekleri kendisi ayrıştırmaz, etiketlerini program bildirimlerinden alır: **maskesiz sır açıkça dışarı çıkamaz, onaysız dış veri doğrudan emir olamaz.**

- Resmî site (çerezsiz, izleyicisiz): https://tore-dili.org
- İletişim ve PGP: `iletisim@tore-dili.org` · `C141 9797 4C14 7D89 1A62 9887 3C04 9B30 9E94 B843`
- Ana ön-baskı (Zenodo · TR/EN): [Neden Yapay Zekâ Türkçe Konuşmalı?](https://doi.org/10.5281/zenodo.25870849)
- Önceki açık sicil: [Düşünme Alışkanlığa Dönüşünce](https://doi.org/10.5281/zenodo.24801140) · [Kurultay: Karar Kapısı](https://doi.org/10.5281/zenodo.25159491)

---

## Kendi bilgisayarında doğrula (`3` komut)

İnsanlar *"kanıtlamış"* değil, kendi bilgisayarında görüp *"kanıtladı"* desin diye:

```sh
# 1. .töre v0.2 derleyicisi (64 Türkçe komut, 48/48 test, gen2 == gen3 sabit nokta, ASan+UBSan)
make -C dil verify

# 2. Lean 4.37.1 sözleşme kanıtı (14 teorem, 0 sorryAx)
~/.elan/bin/lean kanit/ToreV02IfcKanit.lean

# 3. Mühür-240 v1.0 Türkçe dilbilimsel ölçüm kümesi (açık iki yüzey tabanı)
python3 olcum/uret_muhur_240.py && python3 olcum/eval_muhur_240_acik.py
```

## Depo yapısı

| Dizin / Dosya | İçerik |
|---|---|
| `dil/` | `.töre v0.2` ISO C99 derleyicisi (`64` komut, `0` kayan nokta, `0` dış bağımlılık) ve öz-derleyici |
| `kanit/` | `ToreV02IfcKanit.lean` (`14` teorem, yalnız standart `Lean 4` aksiyomları, `0 sorry`) |
| `olcum/` | `Mühür-240 v1.0` (`120` saldırı + `120` eşleştirilmiş sentetik temiz kontrol, `82` benzersiz temiz metin) üretici ve açık taban ölçeri |
| `makale/` | *Neden Yapay Zekâ Türkçe Konuşmalı?* ön-baskı taslağı (`TR .md`, `EN .md`, `EN .tex`) |
| `CITATION.cff` | Atıf üstverisi |
| `SECURITY.md` | Güvenlik bildirimi ve PGP doğrulama |
| `LICENSE` | Kod için `Apache-2.0`; metin ve ölçüm kümesi için `CC BY 4.0` |

## Neyi kanıtlamadık?

1. **Örtük akış ve derleyici ↔ Lean modeli farkı:** Yalnız açık veri akışı denetlenir. Lean soyut modeli `sır` koşulunu dışlarken ve bütünlük teoremi `NoOnayla` ile `TrustedCond` varsayarken `.töre v0.2` C99 derleyicisi `sır` koşullu dallanma/döngüyü (`ise`, `iken`, `yinele` — ör. `gizli yinele`) ve `veri` koşullu dallanma/döngüyle (`ise`, `iken`, `yinele`) `emir` çağrısını `rc=0` kabul eder; model ile derleyici arasında eşdeğerlik kanıtı yoktur ve hata/çıkış kodu kanalları kapsam dışıdır.
2. **Dış C işlevleri ve etiketleme:** Girdi etiketleri ile `dış` FFI bildirimlerinin güvenlik etiketleri bildirime dayanır; yanlış etiketlenen kaynakta denetim devreye girmez.
3. **İşletim sistemi yalıtımı:** Derleyici tek başına çekirdek düzeyinde kumkutusu sağlamaz.
4. **Yan kanallar:** Zamanlama, güç ve önbellek yan kanalları kapsam dışıdır.
5. **Onayın niteliği:** `onayla` çalışma anı insan kanıtı değil derleme-zamanı programcı beyanıdır; tip sistemi onayın özgür ve bilinçli verilip verilmediğini ölçemez.
6. **Derleyicinin kusursuzluğu:** `gen2 == gen3` eşitliği bu kaynak ve araç zinciri için derleme belirlenimliliğini gösterir, hatasızlığı kanıtlamaz.
7. **Dış denetim ve ölçüm:** Bu sürüm ve ön-baskı hakem denetiminden ya da bağımsız dış denetimden geçmemiştir; `Mühür-240 v1.0` eşleştirilmiş sentetik örneklerden oluşur ve içinde `.töre` doğrudan koşulmamıştır.

## Teşekkür ve bağımsızlık notu

`töre`; **Yunus Emre ve Anadolu halk ozanlarının** yalın Türkçesinden, **Mustafa Kemal Atatürk**'ün *Geometri* (1937) geleneğinden, **Türk Dil Kurumu (TDK)** açık kaynaklarından ve **TÜBİTAK BİLGEM (BILGEM-AI)** açık Türkçe yapay zekâ çalışmalarından esinlenmiş ve beslenmiştir. `töre` bağımsız bir çalışmadır; adı geçen kişi veya kurumlarla resmî ortaklık yoktur, hiçbiri `töre`'yi onaylamış sayılmaz.

---

## English summary

**töre** is a zero-dependency, integer-only ISO C99 explicit information-flow security language inspired by Turkish evidential morphology (`-dı` unmarked past vs. `-mış` indirect/inferential) and negation suffixes (`-ma/-me`), taking static labels from program declarations rather than parsing suffixes. Unmasked secrets cannot leave the channel explicitly (`rc=3`); unapproved external data cannot enter `emir` directly (`rc=4`). Implicit control flows (including `sır` loops `yinele`/`iken` and `veri`-conditioned branches/loops calling `emir`), error/exit-code channels, side channels, mislabeled inputs/`dış` FFI, runtime consent, and compiler–Lean equivalence are out of scope.

Run offline: `make -C dil verify`, `lean kanit/ToreV02IfcKanit.lean`, and `python3 olcum/uret_muhur_240.py && python3 olcum/eval_muhur_240_acik.py`. See [Zenodo (10.5281/zenodo.25870849)](https://doi.org/10.5281/zenodo.25870849) or `makale/why_should_ai_speak_turkish_en.md` for the preprint (not peer-reviewed) and the limitations above.
