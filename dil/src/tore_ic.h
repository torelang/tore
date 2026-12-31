/* töre v0.2 — Modüller arası iç veri yapıları ve prototipler (saf ISO C99) */
#ifndef TORE_IC_H
#define TORE_IC_H

#include "tore_derleyici.h"

#include <stdint.h>

/* ---------------- Sabit sınırlar ---------------- */
#define TORE_MAX_KAYNAK       (1024u * 1024u)
#define TORE_MAX_CIKTI        (8u * 1024u * 1024u)
#define TORE_MAX_TOKEN        131072u
#define TORE_MAX_VAR          128u
#define TORE_MAX_ISLEV        256u
#define TORE_MAX_PARAM        16u
#define TORE_MAX_YAPI         64u
#define TORE_MAX_ALAN         32u
#define TORE_MAX_DIS          128u
#define TORE_MAX_YAPI_ORNEK   512u
#define TORE_MAX_IFADE_YIG    64u
#define TORE_MAX_IFADE_DERIN  64
#define TORE_MAX_BLOK         64u
#define TORE_MAX_BAYT_ALAN    (4u * 1024u * 1024u)
#define TORE_AD_BOY           96u
#define TORE_BELLEK_BUMP_ILK  4096
#define TORE_BELLEK_BOY       16384
#define TORE_KANAL_BOY        256u
#define TORE_YIGIN_BOY        256u
#define TORE_TUT_MAX          64u
#define TORE_IKEN_MAX_ADIM    1000000ULL
#define TORE_YINELE_MAX_ADIM  INT64_C(100000000)
#define TORE_MAX_MODUL        64u
#define TORE_MAX_MODUL_DERIN  16u
#define TORE_YOL_BOY          512u
#define TORE_MAX_TAINT_GECIS  512u
#define TORE_MAX_DONGU_KAYIT  1024u

/* ---------------- Etiket (IFC) tipleri ---------------- */
typedef enum {
    TIP_SAYI = 0,
    TIP_SIR = 1,
    TIP_VERI = 2,
    TIP_ONAYLI = 3
} ToreTip;

/* ---------------- Sözcük türleri ---------------- */
typedef enum {
    TOK_EOF = 0,
    TOK_NL,
    TOK_ID,
    TOK_SAYI,
    TOK_METIN,
    TOK_OK,    /* -> */
    TOK_LP,    /* (  */
    TOK_RP,    /* )  */
    TOK_LB,    /* [  */
    TOK_RB,    /* ]  */
    TOK_IKI,   /* :  */
    TOK_VIR    /* ,  */
} ToreTokTur;

typedef struct {
    ToreTokTur tur;
    const char *ptr;
    size_t boy;
    int64_t sayi;
    size_t satir;
    size_t sutun;
} ToreTok;

/* ---------------- Büyüyebilir metin tamponu ---------------- */
typedef struct {
    char *veri;
    size_t boy;
    size_t kap;
    int hata;
} StrBuf;


/* ---------------- Tablo kayıtları ---------------- */
typedef struct {
    char ad[TORE_AD_BOY];
    ToreTip tip;
} ToreAlan;

typedef struct {
    char ad[TORE_AD_BOY];
    ToreAlan alanlar[TORE_MAX_ALAN];
    size_t alan_say;
} ToreYapi;

typedef struct {
    char ad[TORE_AD_BOY];
    ToreTip param_tip[TORE_MAX_PARAM];
    size_t param_say;
    ToreTip donus_tip;
} ToreDis;

typedef struct {
    int bellek_sir;
    int bellek_veri;
    int bellek_ham_sir;
    int bellek_ham_veri;
    int harf_sir;
    int harf_veri;
    int bayt_sir;
    int bayt_veri;
    int durum_veri;
} ToreGenelTaint;

typedef struct {
    char ad[TORE_AD_BOY];
    char param_ad[TORE_MAX_PARAM][TORE_AD_BOY];
    ToreTip param_tip[TORE_MAX_PARAM];
    size_t param_say;
    ToreTip donus_tip;
    size_t bas_tok;
    size_t son_tok;
    int donus_sir;
    int donus_veri;
    ToreGenelTaint yaz_taint;
} ToreIslev;

typedef struct {
    int var;
    char ad[TORE_AD_BOY];
    ToreTip tip;
    int yapi_id;
    int sir_kullandi;
} ToreVar;

typedef struct {
    ToreVar vars[TORE_MAX_VAR];
    int bellek_sir;
    int bellek_veri;
    int bellek_ham_sir;
    int bellek_ham_veri;
    int harf_sir;
    int harf_veri;
    int bayt_sir;
    int bayt_veri;
    int durum_veri;
    int yigin_sir;
    int yigin_veri;
    int tut_sir;
    int tut_veri;
    uint8_t tut_sir_var[TORE_MAX_VAR];
    uint8_t tut_veri_var[TORE_MAX_VAR];
    uint8_t tut_var[TORE_MAX_VAR];
} ToreTaintSnap;

typedef struct {
    size_t tok_idx;
    int dolu;
    ToreTaintSnap snap;
} ToreDonguKayit;

typedef enum {
    BLOK_ISE = 1,
    BLOK_YOKSA = 2,
    BLOK_YINELE = 3,
    BLOK_IKEN = 4
} ToreBlokTur;

typedef struct {
    ToreBlokTur tur;
    ToreTaintSnap giris;
    ToreTaintSnap dal_then;
    size_t dongu_tok_idx;
    int yinele_slot;
    int dur_goruldu;
    ToreTaintSnap dur_taint;
    int atla_goruldu;
    ToreTaintSnap atla_taint;
} ToreBlok;

typedef enum {
    SY_DEGER = 0,
    SY_YAPI_AD,
    SY_ALAN_AD,
    SY_ISLEV_AD,
    SY_DIS_AD
} SymKind;

typedef struct {
    SymKind kind;
    ToreTip tip;
    int yapi_id;     /* >= 0 ise yapı örneği veya SY_YAPI_AD indeksi */
    int ref_id;      /* SY_ISLEV_AD / SY_DIS_AD / SY_ALAN_AD indeksi */
    char ad[TORE_AD_BOY];
    int cagri_sonuc; /* Satır sonunda kullanılmayan çağrı sonucunu atmak için */
    int var_slot_p1; /* Tek bir değişkenden yüklendiyse slot+1, yoksa 0 */
    int sabit_mi;    /* Doğrudan tamsayı sabiti ise 1 */
    int64_t sabit_deger;
} SymItem;

typedef struct {
    int yapi_id;
    int base_slot;
    int sir_mi;
} YapiSirSlot;

typedef struct {
    const char *kaynak;
    size_t kaynak_boy;
    ToreTok *toklar;
    size_t tok_say;
    size_t pos;

    ToreYapi yapilar[TORE_MAX_YAPI];
    size_t yapi_say;

    ToreDis disler[TORE_MAX_DIS];
    size_t dis_say;

    ToreIslev islevler[TORE_MAX_ISLEV];
    size_t islev_say;

    size_t bayt_boy;
    int bayt_var;
    int bayt_sir_bulasti;
    int bayt_veri_bulasti;
    int bellek_sir_bulasti;
    int bellek_veri_bulasti;
    int bellek_ham_sir_bulasti;
    int bellek_ham_veri_bulasti;
    int harf_sir_bulasti;
    int harf_veri_bulasti;
    int durum_veri_bulasti;
    int yigin_sir_bulasti;
    int yigin_veri_bulasti;
    int tut_sir_bulasti;
    int tut_veri_bulasti;
    uint8_t tut_sir_var[TORE_MAX_VAR];
    uint8_t tut_veri_var[TORE_MAX_VAR];
    uint8_t tut_var[TORE_MAX_VAR];
    uint8_t slot_sir_kullandi[TORE_MAX_VAR];
    int girdi_slot[TORE_MAX_VAR];
    int ifade_derinlik;
    int bellek_bump_ilk;
    int bellek_bump;
    int bellek_sir_yuva[TORE_MAX_YAPI_ORNEK];
    size_t bellek_sir_say;
    int tekrar_degisti;
    ToreGenelTaint genel_taint;
    ToreGenelTaint fn_yaz_taint;
    ToreDonguKayit *dongu_kayitlar;
    size_t dongu_kayit_say;
    size_t dongu_kayit_kap;
    int kul_bellek;
    int kul_bellek_tam;
    int kul_bellek_bump;
    int bellek_sabit_max;

    int kul_ekle;
    int kul_eksilt;
    int kul_carp;
    int kul_bol;
    int kul_kalan;
    int kul_dizi_kiyas;
    int kul_tablo_bak;
    int kul_ozetle;
    int kul_trit5_kodla;
    int kul_trit5_coz;
    int kul_trit5_tart;
    int kul_girdi_oku;
    int kul_dis[TORE_MAX_DIS];

    /* Geçerli kapsam */
    int in_func;
    int cur_func_id;
    int cur_kul_tut;
    int cur_kul_yigin;
    int girdi_say;
    ToreVar vars[TORE_MAX_VAR];
    size_t var_say;

    ToreBlok bloklar[TORE_MAX_BLOK];
    size_t blok_say;

    StrBuf ana_kod;
    StrBuf islev_kod;
    StrBuf *aktif;

    int hata_kod;
    size_t hata_satir;
    size_t hata_sutun;
    char hata_mesaj[256];
} ToreDerleyici;


/* ---------------- Modüller arası iç prototipler ---------------- */
void tore_sb_init(StrBuf *b);
void tore_sb_free(StrBuf *b);
int tore_sb_reserve(StrBuf *b, size_t ek);
void tore_sb_ekle_n(StrBuf *b, const char *s, size_t n);
void tore_sb_ekle(StrBuf *b, const char *s);
void tore_sb_fmt(StrBuf *b, const char *fmt, ...);

void tore_hata_kur(ToreDerleyici *d, int kod, size_t satir, size_t sutun, const char *fmt, ...);
void tore_tok_hata(ToreDerleyici *d, int kod, const ToreTok *t, const char *fmt, ...);
int tore_tok_es(const ToreTok *t, const char *s);
int tore_ad_kopyala(char *hedef, size_t kap, const char *p, size_t n);
int tore_tip_coz(const ToreTok *t, ToreTip *out);
ToreTip tore_tip_birles(ToreTip a, ToreTip b);
int tore_c_kimlik_ok(const char *s, size_t n);
int tore_ayrilmis_sozcuk_mu(const char *s, size_t n);
const char *tore_rt_hata_kodu(const ToreDerleyici *d);
const char *tore_rt_kod(const ToreDerleyici *d, int kod);

int tore_sozcukle(ToreDerleyici *d);
int tore_yapi_bul(const ToreDerleyici *d, const char *p, size_t n);
int tore_alan_bul(const ToreYapi *y, const char *p, size_t n);
int tore_dis_bul(const ToreDerleyici *d, const char *p, size_t n);
int tore_islev_bul(const ToreDerleyici *d, const char *p, size_t n);
int tore_var_bul(const ToreDerleyici *d, const char *p, size_t n);
int tore_var_ekle(ToreDerleyici *d, const ToreTok *t, const char *p, size_t n, ToreTip tip, int yapi_id);
void tore_taint_al(const ToreDerleyici *d, ToreTaintSnap *snap);
void tore_taint_yukle(ToreDerleyici *d, const ToreTaintSnap *snap);
void tore_taint_birles_snap(ToreTaintSnap *hedef, const ToreTaintSnap *a, const ToreTaintSnap *b);
void tore_taint_birles(ToreDerleyici *d, const ToreTaintSnap *a, const ToreTaintSnap *b);
void tore_nl_atla(ToreDerleyici *d);
int tore_gecis1_tara(ToreDerleyici *d);

#endif /* TORE_IC_H */
