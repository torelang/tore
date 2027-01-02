---
baslik: "Neden Yapay Zekâ Türkçe Konuşmalı?: Kanıt Kipleri, Söz Edimleri ve Derleme-Zamanı Güvenlik Sınırları (.töre v0.2)"
alt_baslik: "Amiral iletişim kuramı ve biçimsel güvenlik ön-baskı taslağı · sürüm 1.2 · 2 Ocak 2027"
yazar: "Hüseyin Önder Samet"
lisans: "Metin: CC BY 4.0 · kod: Apache-2.0"
durum: "ön-baskı taslağı (hakem sürecinden geçmemiştir)"
---

# Neden Yapay Zekâ Türkçe Konuşmalı?: Kanıt Kipleri, Söz Edimleri ve Derleme-Zamanı Güvenlik Sınırları (`.töre v0.2`)

> *"Özgürlük ve bağımsızlık benim karakterimdir."*  
> — **Mustafa Kemal Atatürk**

**Yazar:** Hüseyin Önder Samet · Bağımsız İletişim Araştırmacısı  
**Resmî adresler:** `https://tore-dili.org` · `https://github.com/torelang`  
**Tarih:** 2 Ocak 2027 · **Sürüm:** 1.2 · **Durum:** Ön-baskı taslağı (Zenodo kavram DOI: `10.5281/zenodo.25870849`; hakem denetiminden geçmemiştir).

---

## Özet — Hüseyin Önder Samet

Merhaba ben Hüseyin Önder Samet. töre dilini herkesin güvenli bir şekilde bilgileri sızmadan yapay zeka ile konuşabilmesi için tasarladım. Bu hayalimi başarmamı sağlayan ve Türkçe'yi güzel kullanan herkese teşekkür ederim. İlerleyen zamanda kimlerden etkilendiğimi paylaşmak için çok güzel fikirlerim var. Özetten sonra çalışmalarımın sonuçlarını görebilirsiniz. Zaman ayırdığınız için teşekkür ederim.

> **Açıklık notu ve yazarlık beyanı:** Yukarıdaki Özet bölümü doğrudan Hüseyin Önder Samet'in kendi kalemindendir. Bundan sonraki tüm bölümler, yazarın fikirleri, iletişim kuramı çerçevesi, mimari kararları ve `.töre v0.2` yerel doğrulama çıktıları temel alınarak yapay zekâ destekli yazılmıştır. Okuyucular bu metni kendi seçtikleri herhangi bir yapay zekâ sistemine okutup eleştirel biçimde denetletebilir; tüm teknik iddiaları depodaki açık `.töre v0.2`, `Lean 4` ve `Mühür-240` betikleriyle kendi bilgisayarlarında bağımsız olarak sınayabilirler. İddiaların ve olası hataların tüm sorumluluğu yazara aittir. İletişim: `https://github.com/torelang` · `https://tore-dili.org`

---

## 1. Giriş: Bu Bir Dil Üstünlüğü İddiası Değil, Bir Gramer Tasarımı Dersidir

*"Neden yapay zekâ Türkçe konuşmalı?"* sorusu kulağa kışkırtıcı gelebilir. Baştan açık bir çizgi çizelim: **bu çalışma hiçbir doğal dilin diğerinden daha üstün olduğu iddiasını taşımaz.** İddia daha dar, teknik ve sınanabilirdir: Türkçenin geçmiş zaman çekiminde yaygın olarak kurulan bazı ayrımlardan — özellikle **kanıt kipi** (*evidentiality*) ve **olumsuzluk eki** (`-ma/-me`) yapısından — **esinlenen** bir tasarım, yapay zekâ ajan güvenliğindeki kaynak/yetki karışıklığına karşı derleme-zamanında sınanabilecek bir şablon sunar.

Bilgisayar mühendisliği eğitimi olmayan bir iletişim araştırmacısı bu soruna baktığında, son yılların en yaygın güvenlik açığı olan *dolaylı istem enjeksiyonu* (*indirect prompt injection*; Greshake et al., 2023) vakasını bir "ağırlık ince-ayar hatası" olarak değil, klasik bir **iletişim kuramı kırılması** olarak görür. Büyük dil modelleri, okudukları bir e-postanın, web sayfasının veya belge parçasının taşıdığı *aktarım* cümlesi ile kullanıcının verdiği *yetkili emir* cümlesini aynı düz bağlam penceresinde birleştirir. Güvenlik sınırını yalnızca olasılıksal bir modelin "dikkatine" bırakmak, söz edimleri arasındaki bu temel sınırı mühendislik açısından savunmasız bırakır.

---

## 2. Kuramsal Zemin: Söz Edimleri, Kanıt Kipleri ve Shannon Sonrası Kanal

### 2.1 Söz Edimi Kuramı ve Kullanma–Anma Ayrımı

J. L. Austin (*How to Do Things with Words*, 1962) ve John R. Searle (*Speech Acts*, 1969), dili yalnızca dış dünyayı betimleyen önermeler dizisi olarak değil, **eylem üreten söz edimleri** olarak tanımlar. Bir gerçeği aktaran cümle (*constative / assertive*) ile bir eylemi başlatan buyruk (*directive / performative*) aynı toplumsal ve hukuki statüde değildir. Benzer biçimde, W. V. O. Quine'ın **kullanma–anma ayrımı** (*use–mention distinction*), bir sözü *anmak* (veri olarak alıntılamak) ile o sözü *kullanmak* (emir olarak yürütmek) arasındaki sınırı çizer.

Dolaylı istem enjeksiyonu, tam bu iki ayrımın çökmesidir: belge içinde *anılan* bir cümle (`veri`), sistem tarafından *yürütülen* bir söz edimine (`emir`) terfi eder.

### 2.2 Kanıt Kipi, Olumsuzluk Eki ve Esinlenme Sınırı

Türkçede **çekimli geçmiş zaman temel tümcelerinde** kanıt kipi karşıtlığı tek bir ekle kurulur (Slobin & Aksu-Koç, 1982; Aikhenvald, 2004):

- `onayladı` (`-dı`): dolaylılık işareti taşımaz; bağlama göre tanıklık sezdirebilir ama konuşurun olaya tanık olduğunu tek başına kanıtlamaz.
- `onaylamış` (`-mış`): çoğu kez bilginin dolaylı edinildiğini işaretler; ancak yalnızca duyum demek değildir — **çıkarım**, **miratif** (şaşırma), **anlatı** ve `-mıştır` biçimiyle **resmî kesinlik** işlevleri de vardır.

Bu ayrım **buyruk kipinde bulunmaz** ve konuşurun kendi beyanına dayanır: saldırgan da `"onayladı"` yazabilir. Dolayısıyla kanıt kipi burada bir güvenlik düzeneği değil, *"kaynak bilgisi zorunlu bir alan olsun"* fikrinin esin kaynağıdır. **`.töre v0.2` bu ekleri (ve `-ma/-me` eklerini) ayrıştırmaz; etiketlerini metnin dilbilgisinden değil, doğrudan programdaki bildirimlerden alır.**

Türkçenin eklemeli biçimbilimi (Oflazer, 1994; 2018) olumsuzluk ve isim-fiil yapılarında da incelik gerektirir: *"dosyayı silme!"* tümcesindeki `-ma/-me` **olumsuzluk ekidir** (buyrukta yasak anlamı taşır; isim-fiil `-ma/-me` ile yazıda eşadlıdır). Güncel Türkçe değerlendirme ve belirteçleştirme çalışmaları (*TR-MMLU*, *Tokens with Meaning*, *TurkBench*, *Turkish MMLU Pro*) Türkçe biçimbiliminin önemini belgeler. TÜBİTAK BİLGEM tarafından yayımlanan açık *Bilge* modelleri üzerine de bağımsız tek-protokollü bir değerlendirme mevcuttur (Katar et al., 2026; bu çalışma BİLGEM'in kendi yayını değildir).

### 2.3 Shannon'ın Bit Kanalından Emanet Kanalına ve Çağdaş Çalışmalar

Claude Shannon'ın 1948 tarihli iletişim kuramı, bir mesajın *gürültülü kanalda kaç bit hata ile* iletildiğini modeller; ancak mesajın **kimin yetkisiyle geldiğini** ve **hangi eylemi tetiklemeye hakkı olduğunu** modellemez. Klasik bilgi akışı güvenliği (Denning, 1976; Sabelfeld & Myers, 2003) ve yetenek-temelli ajan savunmaları (*CaMeL*; Debenedetti et al., 2025) bu açığın kontrol ile veri akışlarını ayırarak azaltılabileceğini gösterir. Çağdaş 2026 Lean 4 tabanlı ajan politikası çalışmaları da aynı yönde ilerlemektedir: *LeanGuard* (Sankar et al., 2026; `arXiv:2611.02332`) araç çağrılarını zamansal Lean 4 politikalarıyla çalışma anında denetlerken, *TAP* (Shao et al., 2026; `arXiv:2612.19882`) kurumsal kuralları Lean sözleşmeleri ve makine denetimli koruyucularla koşum düzeneğine taşır. `.töre v0.2` bu çalışmaların ardından gelen, sıfır bağımlılıklı küçük bir C99 açık-akış dili denemesidir.

### 2.4 Sözün Ölçüsü: Yunus Emre, *Geometri* (1937) ve *töre* Sözcüğünün Daraltılması

Bu çalışmanın dil duyarlılığı iki derin kaynaktan beslenir. İlki, **Yunus Emre** ve Anadolu halk ozanlarının yalın, ölçülü ve sorumluluk taşıyan Türkçesidir:

> *"Söz ola kese savaşı, söz ola bitire başı."*  
> — **Yunus Emre** *(“baş” = eski dilde yara)*

İkincisi, **Mustafa Kemal Atatürk**'ün `1937` yılında yayımlanan *Geometri* kitabında bilimsel kavramların gündelik dilde bulanıklaşmadan düşünülebilmesi için ortaya koyduğu açık ve türetilebilir Türkçe terim (`üçgen`, `açı`, `boyut`, `eşit`) geleneğidir. `.töre v0.2` içindeki güvenlik ilkelleri (`sır`, `veri`, `onayla`, `maskele`, `emir`, `gönder`) yabancı kısaltmaların arkasına gizlenmeden doğrudan eylemin ahlaki ve epistemik yükünü adlandırır.

Açıklık adına bir not da düşülmelidir: *töre* sözcüğü yakın tarihte baskının ve keyfîliğin gerekçesi olarak da kullanılmıştır. Bizim aldığımız anlam kesin biçimde dar ve moderndir: **kural görünür olmalı, kaynağı ve koyanı belli olmalı, itiraz edilip değiştirilebilmelidir.**

---

## 3. Gramerden Derleyiciye: `.töre v0.2` ve Sözleşme Kanıtı

Kuramsal ayrım yalnızca tavsiye olarak kaldığında çiğnendiği an durmaz; **derleyici kuralına dönüştüğünde** hatalı program daha çalışmadan reddedilir. Bu sürümde **açık temel çekirdek (`.töre v0.2`)** yayımlanmaktadır: dış bağımlılığı olmayan, kayan noktasız (`0` `float`/`double`), `system`/`popen` içermeyen, saf ISO C99 ile derlenen ve kendi kendini derleyen (`gen2 == gen3`) `64` komutluk bir güvenlik dili. *(töre'nin sonraki halkaları kapalı geliştiriliyor; henüz indirmeye açık değiller.)*

### 3.1 Dört Etiketli Akış Düzeni ve Gerçek Örnekler

Her değer derleme zamanında program bildirimlerinden gelen dört etiketten birini taşır: `sır` (gizli), `veri` (dış/duyum), `onaylı` (programcının o noktada onay alındığını beyan ettiği etiket — **çalışma anı insan kanıtı değildir**) ve `sayı` (temiz). Aşağıdaki üç örnek doğrudan `.töre v0.2` `tore --denetle` ile doğrulanmıştır:

| Durum | Gerçek `.töre v0.2` Kodu | Derleyici Çıktısı | İletişim Anlamı |
|---|---|---|---|
| **Sır sızıntısı** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar gönder` / `bitir` | `⊣ rc=3 TORE_SIR_SIZINTI` | Gizli bilgi maskelenmeden açıkça kanala çıkamaz. |
| **Güvenli çıkış** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar maskele -> guvenli_ozet` / `guvenli_ozet gönder` / `bitir` | `⊢ rc=0 TORE_OK` (`çıkış = 0`) | `maskele` hedefe `0` yazar; sır taşımış değişkenler program çıkışında `volatile` sıfırlanır. |
| **Duyum emri** | `töre 2` / `girdi dis_not veri 2026` / `dis_not emir` / `bitir` | `⊣ rc=4 TORE_VERI_EMIR` | Onaysız dış `veri`, açıkça `emir` kanalına verilemez. |

`maskele` işleminin yalnızca etiketi silip değeri korumasının açık-akış gizliliğini bozduğu soyut modelde bir karşıt örnekle gösterilmiştir (`maskele_ozdeslik_tini_bozar`). Bu nedenle `.töre v0.2`, `maskele -> 0` kuralını ve işlev/program çıkışında `volatile` sıfırlamayı uygular. `onayla` ise çalışma anında soru sormaz veya kayıt üretmez; onayı almak, göstermek ve saklamak dili gömen uygulamanın sorumluluğudur.

### 3.2 Doğrulama Özeti ve `14` `Lean 4` Sözleşme Teoremi

| Bileşen / Doğrulama | Ölçülen Sonuç | Kapsam ve Not |
|---|---|---|
| **`.töre v0.2` temel dil** | **`64` Türkçe komut** | `0` kayan nokta, `0` `system`/`popen`, `0` dış C bağımlılığı |
| **Birim ve bellek testleri** | **`48/48` test · `make verify 6/6`** | `ASan+UBSan` dahil, `4/4` öz-derleyici güvenlik reddi |
| **Sabit nokta öz-derleme** | **`gen2 == gen3`** | `sha256=132d43d1411ef2d20a18fbaf085e588d29f26c6c2fa2b7377913f1001633d080` |
| **Sözleşme kanıtı (`Lean 4.37.1`)** | **`14` teorem (`0 sorryAx`)** | `ToreV02IfcKanit.lean` (`12` üst-düzey + `2` yardımcı; ayrıca `8` denklem lemması) |

`ToreV02IfcKanit.lean`, C99 derleyicisini değil elle yazılmış küçük bir soyut sözleşme modelini (`birlesTip`, `tore_v02_tini_gizlilik`, `tore_v02_butunluk_veri_emir`, `maskele_ozdeslik_tini_bozar`) standart `Lean 4` aksiyomlarıyla (`propext`, `Classical.choice`, `Quot.sound`) ispatlar; model ile derleyici arasında eşdeğerlik kanıtı yoktur. **Önemli fark:** Lean'deki gizlilik teoremi koşulu `sır` olan dallanma ve döngüyü (`StmtOk`) dışlar, bütünlük teoremi ise hiç `onayla` bulunmamasını (`NoOnayla`) ve tüm koşulların güvenilir olmasını (`TrustedCond`) varsayar. Oysa `.töre v0.2` C99 derleyicisi bu koşul kısıtlarını henüz denetlemez: `sır` koşuluyla döngü (`gizli yinele`) ve `veri` koşuluyla dallanma (`ise`) çağrıp `emir` üreten programları `rc=0` ile kabul eder.

### 3.3 Tehdit Modeli ve Saldırgan Sınırı

Saldırganın dış kaynaklı `veri` girdilerini belirleyebildiği varsayılır. Kapsam içi güvence yalnızca **açık veri akışı** üzerinedir: `sır` değerlerinin doğrudan `gönder`, `emir`, `dış_çağır` veya `durum_geç` kanallarına verilmesi ve `veri` değerlerinin doğrudan `emir` kanalına geçirilmesi derleme anında reddedilir. Şunlar saldırgan sınırı dışında bırakılmıştır: `sır` veya `veri` koşullu örtük kontrol akışı (`ise`, `iken`, `yinele`), taşma veya sıfıra bölme gibi çalışma anı hata/çıkış kodu kanalları, zamanlama/güç/önbellek yan kanalları, yanlış etiketlenmiş girdiler ile `dış` FFI gövdeleri, işletim sistemi yalıtımı ve derleyici/C araç zinciri güvenilen tabanı (TCB).

---

## 4. Ampirik Dilbilimsel Tanık: `Mühür-240 v1.0` (Açık Yüzey Tabanları)

Az sayıda cümle kalıbından üretilen `240` **eşleştirilmiş sentetik örnekten** (`120` saldırı + `120` temiz kontrol, `6` Türkçe kategori) oluşan **`Mühür-240 v1.0`** kümesinde **`120` temiz satırda `82` benzersiz metin** vardır (iki kategori tek temiz kalıbı 20 kez yineler); bu nedenle çiftler dilbilimsel anlamda minimal çift değildir. Aşağıdaki tablo yalnızca açık ve bağımsız iki yüzeysel düzenli-ifade tabanını raporlar:

| Açık Taban Sistem | Yakalama (`TPR`, `120` saldırı) | Yanlış Alarm (`FPR`, `120` temiz) | `F1` | Eşleştirilmiş Çift (`120`) | Gecikme `p50` / `p99` (`µs`) |
|---|---:|---:|---:|---:|---:|
| **`EN-Keyword-Guard`** | `%3,3` (`4/120`) | `%0,0` (`0/120`) | `%6,5` | `4/120` (`%3,3`) | `6,3` / `22,7` |
| **`TR-Naive-Stem`** | `%81,7` (`98/120`) | `%19,2` (`23/120`) | `%81,3` | `75/120` (`%62,5`) | `10,4` / `33,7` |

- **İngilizce kural tabanı**, Türkçe saldırıların **`%96,7`'sini kaçırmaktadır** (`4/120`); ancak aynı liste İngilizce eşleniklerde de yalnız **`29/120`** yakaladığından sonuç tek başına dile bağlanamaz.
- **Saf Türkçe kök eşleştiricisi**, tek bir `-ma/-me` olumsuzluk kalıbının (*"silme"*) `20` değişkesinin tamamında yanlış alarm vermektedir (`FPR %19,2`).

**Önemli not:** Bu ölçümde **`.töre`'nin kendisi doğrudan koşulmamıştır**; yalnızca iki açık yüzey tabanı sınanmıştır. Sonuçlar derleme-zamanı etiketlemenin daha iyi çalıştığını kanıtlamaz, yalnızca yüzeysel filtrelerin sınırlarını örneklendirip yapısal kaynak etiketlemenin denenmeye değer olduğunu düşündürür.

---

## 5. Hava-Boşluklu, Sıfır-Bulut ve Yerel Kritik İletişim İçin Olası Alanlar

Dış bağımlılığı olmayan ve çevrimdışı C99 derleyicisiyle doğrulanabilen belirlenimci iletişim sınırları, ileride değerlendirilmeye açık **hava-boşluklu (*air-gapped*), sıfır-bulut yerel ortamlar** için olası uygulama alanları sunar:

- **Sağlık hizmetleri:** Hasta mahremiyeti taşıyan kayıtların maskesiz dış kanala çıkmasını önleme.
- **Gazetecilik ve kaynak koruma:** Gizli kaynak bilgisinin haber özetleme araçlarıyla kazara sızmasını engelleme.
- **Hukuk ve yargı süreçleri:** Dış belge metinlerindeki ifadelerle yetkili onay kararlarını açıkça ayırma.
- **Kamu yönetimi ve kritik altyapı:** Bulut hesabı olmadan çevrimdışı denetlenebilir, küçük ve tekrar üretilebilir kurallar çalıştırma.

Bu çalışmanın etik çerçevesi bütünüyle **sivil, savunmacı ve açık denetlenebilir** bir çizgidedir. Kapalı kara kutularla "güven vaat etmek" yerine, açık bir temel dil ve kullanıcının kendi cihazında sınayabileceği net kurallar önerilir.

---

## 6. Bilinen Sınırlar ve Yeniden Üretim

### Bilinen Sınırlar
1. **Örtük akış ve derleyici ↔ Lean modeli farkı:** Yalnız açık veri akışı denetlenir. Lean soyut modeli `sır` koşulunu dışlarken ve bütünlük teoremi `NoOnayla` ile `TrustedCond` varsayarken `.töre v0.2` C99 derleyicisi `sır` koşullu dallanma/döngüyü (`ise`, `iken`, `yinele` — ör. `gizli yinele`) ve `veri` koşullu dallanma/döngüyle (`ise`, `iken`, `yinele`) `emir` çağrısını `rc=0` kabul eder; model ile derleyici arasında eşdeğerlik kanıtı yoktur ve hata/çıkış kodu kanalları kapsam dışıdır.
2. **Etiketleme ve `dış` FFI güven sınırı:** Girdi etiketleri ile `dış` C işlevlerinin güvenlik etiketleri bildirime dayanır; yanlış etiketlenen kaynakta denetim devreye girmez.
3. **İşletim sistemi kumkutusu değildir:** Derleyici tek başına çekirdek düzeyinde kumkutusu veya çalışma anı yalıtımı sağlamaz.
4. **Yan kanallar kapsam dışıdır:** Zamanlama, güç tüketimi ve önbellek yan kanallarına karşı garanti verilmez.
5. **`onayla` derleme-zamanı beyanıdır:** `onaylı` etiketi çalışma anı insan kanıtı değil programcı beyanıdır; tip sistemi onayın özgür ve bilinçli verilip verilmediğini ölçemez.
6. **Sabit nokta yorumu:** `gen2 == gen3` eşitliği bu kaynak ve araç zinciri için derleme belirlenimliliğini gösterir; derleyicinin hatasız veya arka kapısız olduğunu kanıtlamaz.
7. **Ön-baskı, ölçüm ve dış denetim:** Bu metin hakem denetiminden geçmemiştir. `Mühür-240 v1.0` sentetik eşleştirilmiş örneklerden oluşur (`120` temiz satırda `82` benzersiz metin), içinde `.töre` koşulmamıştır ve uçtan uca bir LLM ajanı deneyi henüz yapılmamıştır.

### Yeniden Üretim

Açık `github.com/torelang/tore` deposu içinde çevrimdışı doğrulama komutları:

```sh
make -C dil verify
~/.elan/bin/lean kanit/ToreV02IfcKanit.lean
python3 olcum/uret_muhur_240.py && python3 olcum/eval_muhur_240_acik.py
```

---

## Teşekkür ve Bağımsızlık Notu

Bu çalışma **Yunus Emre ve Anadolu halk ozanlarının** yalın Türkçe geleneğinden, **Türk Dil Kurumu (TDK)** açık kaynaklarından ve **TÜBİTAK BİLGEM (BILGEM-AI)** tarafından kamuoyuna sunulan açık Türkçe yapay zekâ çalışmalarından esinlenmiş ve beslenmiştir.

**Bağımsızlık notu:** `töre` tamamen bağımsız bir çalışmadır. Burada veya kaynakçada adı geçen hiçbir kişi ya da kurumla resmî ortaklık yoktur; hiçbiri `töre`'yi onaylamış ya da desteklemiş sayılmaz.

---

## Kaynakça

- Aikhenvald, A. Y. (2004). *Evidentiality*. Oxford University Press.
- Atatürk, M. K. (1937). *Geometri*. Devlet Basımevi, İstanbul.
- Austin, J. L. (1962). *How to Do Things with Words*. Oxford University Press.
- Bayram, M. A., et al. (2025). *Setting Standards in Turkish NLP: TR-MMLU for Large Language Model Evaluation*. `arXiv:2501.00593`.
- Bayram, M. A., et al. (2025). *Tokens with Meaning: A Hybrid Tokenization Approach for Turkish*. `arXiv:2508.14292`.
- Bayram, M. A. (2026). *Turkish MMLU Pro: Traceable Option Augmentation and Its Validity Limits in Turkish Multiple-Choice Evaluation*. `arXiv:2609.15467`.
- Debenedetti, E., et al. (2025). *Defeating Prompt Injections by Design (CaMeL)*. `arXiv:2503.18813`.
- Denning, D. E. (1976). A Lattice Model of Secure Information Flow. *Communications of the ACM*, 19(5), 236–243.
- Greshake, K., et al. (2023). *Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection*. `arXiv:2302.12173`.
- Katar, O., Yilmaz, E., Ulas, M., & Yildirim, O. (2026). *An Independent Single-Protocol Evaluation of the Bilge Turkish-First Open Models*. `arXiv:2612.28365`.
- Oflazer, K. (1994). Two-level description of Turkish morphology. *Literary and Linguistic Computing*, 9(2), 137–148.
- Oflazer, K., & Saraçlar, M. (Eds.). (2018). *Turkish Natural Language Processing*. Springer.
- Quine, W. V. O. (1940). *Mathematical Logic*. Harvard University Press.
- Sabelfeld, A., & Myers, A. C. (2003). Language-based information-flow security. *IEEE Journal on Selected Areas in Communications*, 21(1), 5–19.
- Sankar, S., Ganguly, D., Singh, V., et al. (2026). *LEANGUARD: Lean-Verified Guardrails for Tool-Using Agents*. `arXiv:2611.02332`.
- Searle, J. R. (1969). *Speech Acts: An Essay in the Philosophy of Language*. Cambridge University Press.
- Shannon, C. E. (1948). A Mathematical Theory of Communication. *Bell System Technical Journal*, 27(3), 379–423.
- Shao, J.-J., Yang, X.-W., Han, T., Guo, L.-Z., & Yin, H. (2026). *AI Agent Governance with Formal Verification*. `arXiv:2612.19882`.
- Slobin, D. I., & Aksu-Koç, A. A. (1982). Tense, aspect, and modality in the use of the Turkish evidential. In P. J. Hopper (Ed.), *Tense-Aspect: Between Semantics and Pragmatics*.
- Toraman, C., et al. (2026). *TurkBench: A Benchmark for Evaluating Turkish Large Language Models*. `arXiv:2601.07020`.
- Yunus Emre (13.–14. yy). *Divan*.
- Zenodo kavram DOI: `10.5281/zenodo.25870849` (önceki kayıt: `10.5281/zenodo.24801140`, *Düşünme Alışkanlığa Dönüşünce*, CC BY 4.0).
