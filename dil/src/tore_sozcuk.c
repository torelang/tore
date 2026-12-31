/* töre v0.2 — Sözcük çözümleyici, tablolar, taint yönetimi ve 1. geçiş */
#include "tore_ic.h"

#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void tore_sb_init(StrBuf *b) {
    b->veri = NULL;
    b->boy = 0u;
    b->kap = 0u;
    b->hata = 0;
}

void tore_sb_free(StrBuf *b) {
    free(b->veri);
    b->veri = NULL;
    b->boy = 0u;
    b->kap = 0u;
}

int tore_sb_reserve(StrBuf *b, size_t ek) {
    if (b->hata) return -1;
    if (ek > TORE_MAX_CIKTI || b->boy > TORE_MAX_CIKTI - ek) {
        b->hata = 1;
        return -1;
    }
    size_t gerek = b->boy + ek + 1u;
    if (gerek <= b->kap) return 0;
    size_t yeni = (b->kap == 0u) ? 16384u : b->kap;
    while (yeni < gerek) {
        if (yeni >= TORE_MAX_CIKTI + 1u) {
            yeni = TORE_MAX_CIKTI + 1u;
            break;
        }
        yeni *= 2u;
        if (yeni > TORE_MAX_CIKTI + 1u) yeni = TORE_MAX_CIKTI + 1u;
    }
    if (yeni < gerek) {
        b->hata = 1;
        return -1;
    }
    char *p = (char *)realloc(b->veri, yeni);
    if (!p) {
        b->hata = 1;
        return -1;
    }
    b->veri = p;
    b->kap = yeni;
    return 0;
}

void tore_sb_ekle_n(StrBuf *b, const char *s, size_t n) {
    if (n == 0u) return;
    if (tore_sb_reserve(b, n) != 0) return;
    memcpy(b->veri + b->boy, s, n);
    b->boy += n;
    b->veri[b->boy] = '\0';
}

void tore_sb_ekle(StrBuf *b, const char *s) {
    tore_sb_ekle_n(b, s, strlen(s));
}

void tore_sb_fmt(StrBuf *b, const char *fmt, ...) {
    if (b->hata) return;
    char gec[512];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(gec, sizeof(gec), fmt, ap);
    va_end(ap);
    if (n < 0) {
        b->hata = 1;
        return;
    }
    if ((size_t)n < sizeof(gec)) {
        tore_sb_ekle_n(b, gec, (size_t)n);
        return;
    }
    char *din = (char *)malloc((size_t)n + 1u);
    if (!din) {
        b->hata = 1;
        return;
    }
    va_start(ap, fmt);
    vsnprintf(din, (size_t)n + 1u, fmt, ap);
    va_end(ap);
    tore_sb_ekle_n(b, din, (size_t)n);
    free(din);
}


/* ---------------- Yardımcılar ---------------- */
const char *tore_hata_adi(int kod) {
    switch (kod) {
    case TORE_HATA_YOK: return "TORE_OK";
    case TORE_HATA_SOZDIZIM: return "TORE_SOZDIZIM";
    case TORE_HATA_SINIR: return "TORE_SINIR";
    case TORE_HATA_SIR_SIZINTI: return "TORE_SIR_SIZINTI";
    case TORE_HATA_VERI_EMIR: return "TORE_VERI_EMIR";
    default: return "TORE_HATA";
    }
}

void tore_hata_kur(ToreDerleyici *d, int kod, size_t satir, size_t sutun, const char *fmt, ...) {
    if (d->hata_kod != 0) return;
    d->hata_kod = kod;
    d->hata_satir = satir ? satir : 1u;
    d->hata_sutun = sutun ? sutun : 1u;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d->hata_mesaj, sizeof(d->hata_mesaj), fmt, ap);
    va_end(ap);
}

void tore_tok_hata(ToreDerleyici *d, int kod, const ToreTok *t, const char *fmt, ...) {
    if (d->hata_kod != 0) return;
    d->hata_kod = kod;
    d->hata_satir = (t && t->satir) ? t->satir : 1u;
    d->hata_sutun = (t && t->sutun) ? t->sutun : 1u;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(d->hata_mesaj, sizeof(d->hata_mesaj), fmt, ap);
    va_end(ap);
}

int tore_tok_es(const ToreTok *t, const char *s) {
    if (!t || t->tur != TOK_ID) return 0;
    size_t n = strlen(s);
    return (t->boy == n && memcmp(t->ptr, s, n) == 0);
}

int tore_ad_kopyala(char *hedef, size_t kap, const char *p, size_t n) {
    if (n == 0u || n >= kap) return -1;
    memcpy(hedef, p, n);
    hedef[n] = '\0';
    return 0;
}

int tore_tip_coz(const ToreTok *t, ToreTip *out) {
    if (tore_tok_es(t, "sayı")) { *out = TIP_SAYI; return 0; }
    if (tore_tok_es(t, "sır")) { *out = TIP_SIR; return 0; }
    if (tore_tok_es(t, "veri")) { *out = TIP_VERI; return 0; }
    if (tore_tok_es(t, "onaylı")) { *out = TIP_ONAYLI; return 0; }
    return -1;
}

ToreTip tore_tip_birles(ToreTip a, ToreTip b) {
    if (a == TIP_SIR || b == TIP_SIR) return TIP_SIR;
    if (a == TIP_VERI || b == TIP_VERI) return TIP_VERI;
    if (a == TIP_ONAYLI && b == TIP_ONAYLI) return TIP_ONAYLI;
    return TIP_SAYI;
}

static int ad_listedemi(const char *s, size_t n, const char *const *liste, size_t adet) {
    for (size_t i = 0u; i < adet; i++) {
        size_t l = strlen(liste[i]);
        if (l == n && memcmp(s, liste[i], n) == 0) return 1;
    }
    return 0;
}

int tore_ayrilmis_sozcuk_mu(const char *s, size_t n) {
    static const char *const k_ayrilmis[] = {
        "töre", "bitir", "ise", "yoksa", "yinele", "iken", "dur", "atla",
        "işlev", "çağır", "dön", "dış", "dış_çağır", "yapı", "yapı_kur",
        "alan_oku", "alan_yaz", "girdi", "bayt_alan", "kullan",
        "sır", "veri", "sayı", "onaylı", "engel", "tuzak", "yasa",
        "maskele", "onayla", "gönder", "emir", "takas", "sıfırla", "tut", "geri"
    };
    return ad_listedemi(s, n, k_ayrilmis, sizeof(k_ayrilmis) / sizeof(k_ayrilmis[0]));
}

int tore_c_kimlik_ok(const char *s, size_t n) {
    static const char *const k_c_yasak[] = {
        "auto", "break", "case", "char", "const", "continue", "default", "do",
        "dou" "ble", "else", "enum", "extern", "flo" "at", "for", "goto", "if",
        "inline", "int", "long", "register", "restrict", "return", "short",
        "signed", "sizeof", "static", "struct", "switch", "typedef", "union",
        "unsigned", "void", "volatile", "while",
        "system", "popen", "fork", "vfork", "exec", "execl", "execlp", "execle",
        "execv", "execvp", "execve", "kill", "raise", "abort", "exit", "_exit",
        "alarm", "umask", "remove", "unlink", "rename", "chmod", "chown", "open",
        "fopen", "main"
    };
    if (n == 0u) return 0;
    unsigned char c0 = (unsigned char)s[0];
    if (!(isalpha(c0) || c0 == '_')) return 0;
    for (size_t i = 1u; i < n; i++) {
        unsigned char c = (unsigned char)s[i];
        if (!(isalnum(c) || c == '_')) return 0;
    }
    if (ad_listedemi(s, n, k_c_yasak, sizeof(k_c_yasak) / sizeof(k_c_yasak[0]))) return 0;
    if (n >= 5u && memcmp(s, "tore_", 5u) == 0 && !(n >= 9u && memcmp(s, "tore_std_", 9u) == 0)) return 0;
    return 1;
}

const char *tore_rt_hata_kodu(const ToreDerleyici *d) {
    (void)d;
    return "{ out->durum_kod=6; out->karar=-1; goto tore_hata_cikis; }";
}

const char *tore_rt_kod(const ToreDerleyici *d, int kod) {
    (void)d;
    if (kod == 7) {
        return "{ out->durum_kod=7; out->karar=-1; goto tore_hata_cikis; }";
    }
    return tore_rt_hata_kodu(d);
}

/* ---------------- Sözcük çözümleyici (UTF-8, satır:sütun) ---------------- */
static int id_bas_mi(unsigned char c) {
    return (isalpha(c) || c == '_' || c >= 0x80u);
}

static int id_devam_mi(unsigned char c) {
    return (isalnum(c) || c == '_' || c >= 0x80u);
}

static int sayi_coz_i64(const char *p, size_t n, int64_t *out) {
    int neg = 0;
    size_t i = 0u;
    if (n == 0u) return -1;
    if (p[0] == '-') {
        neg = 1;
        i = 1u;
        if (i >= n) return -1;
    }
    uint64_t acc = 0u;
    uint64_t sinir = neg ? ((uint64_t)INT64_MAX + 1u) : (uint64_t)INT64_MAX;
    for (; i < n; i++) {
        unsigned char c = (unsigned char)p[i];
        if (c < '0' || c > '9') return -1;
        uint64_t d = (uint64_t)(c - '0');
        if (acc > (sinir - d) / 10u) return -1;
        acc = acc * 10u + d;
    }
    if (neg) {
        if (acc == (uint64_t)INT64_MAX + 1u) *out = INT64_MIN;
        else *out = -(int64_t)acc;
    } else {
        *out = (int64_t)acc;
    }
    return 0;
}

int tore_sozcukle(ToreDerleyici *d) {
    const char *s = d->kaynak;
    size_t n = d->kaynak_boy;
    size_t i = 0u;
    size_t satir = 1u;
    size_t sutun = 1u;
    size_t kap = 1024u;

    d->toklar = (ToreTok *)calloc(kap, sizeof(ToreTok));
    if (!d->toklar) {
        tore_hata_kur(d, TORE_HATA_SINIR, 1u, 1u, "token bellegi ayrilamadi");
        return -1;
    }
    d->tok_say = 0u;

    while (i < n) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\r') {
            i++;
            if (c != '\r') sutun++;
            continue;
        }
        if (c == '#') {
            while (i < n && s[i] != '\n') i++;
            continue;
        }
        if (d->tok_say + 2u >= kap) {
            if (kap >= TORE_MAX_TOKEN) {
                tore_hata_kur(d, TORE_HATA_SINIR, satir, sutun, "token siniri asildi (%u)", (unsigned)TORE_MAX_TOKEN);
                return -1;
            }
            size_t yeni = kap * 2u;
            if (yeni > TORE_MAX_TOKEN) yeni = TORE_MAX_TOKEN;
            ToreTok *p = (ToreTok *)realloc(d->toklar, yeni * sizeof(ToreTok));
            if (!p) {
                tore_hata_kur(d, TORE_HATA_SINIR, satir, sutun, "token bellegi buyutulemedi");
                return -1;
            }
            memset(p + kap, 0, (yeni - kap) * sizeof(ToreTok));
            d->toklar = p;
            kap = yeni;
        }

        ToreTok *t = &d->toklar[d->tok_say];
        memset(t, 0, sizeof(*t));
        t->ptr = s + i;
        t->satir = satir;
        t->sutun = sutun;

        if (c == '\n') {
            t->tur = TOK_NL;
            t->boy = 1u;
            if (d->tok_say > 0u && d->toklar[d->tok_say - 1u].tur != TOK_NL) {
                d->tok_say++;
            }
            i++;
            satir++;
            sutun = 1u;
            continue;
        }
        if (c == '-' && i + 1u < n && s[i + 1u] == '>') {
            t->tur = TOK_OK; t->boy = 2u; d->tok_say++;
            i += 2u; sutun += 2u;
            continue;
        }
        if (c == '(') { t->tur = TOK_LP; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }
        if (c == ')') { t->tur = TOK_RP; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }
        if (c == '[') { t->tur = TOK_LB; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }
        if (c == ']') { t->tur = TOK_RB; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }
        if (c == ':') { t->tur = TOK_IKI; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }
        if (c == ',') { t->tur = TOK_VIR; t->boy = 1u; d->tok_say++; i++; sutun++; continue; }

        if (c == '"') {
            size_t bas = i + 1u;
            i++;
            sutun++;
            while (i < n && s[i] != '"') {
                if (s[i] == '\\' && i + 1u < n) {
                    i += 2u;
                    sutun += 2u;
                    continue;
                }
                if (s[i] == '\n') {
                    tore_hata_kur(d, TORE_HATA_SOZDIZIM, t->satir, t->sutun, "kapanmamis metin dizgesi");
                    return -1;
                }
                unsigned char ch = (unsigned char)s[i];
                if ((ch & 0xC0u) != 0x80u) sutun++;
                i++;
            }
            if (i >= n || s[i] != '"') {
                tore_hata_kur(d, TORE_HATA_SOZDIZIM, t->satir, t->sutun, "kapanmamis metin dizgesi");
                return -1;
            }
            t->tur = TOK_METIN;
            t->ptr = s + bas;
            t->boy = i - bas;
            d->tok_say++;
            i++;
            sutun++;
            continue;
        }

        if (isdigit(c) || (c == '-' && i + 1u < n && isdigit((unsigned char)s[i + 1u]))) {
            size_t bas = i;
            if (s[i] == '-') { i++; sutun++; }
            while (i < n && isdigit((unsigned char)s[i])) { i++; sutun++; }
            t->tur = TOK_SAYI;
            t->ptr = s + bas;
            t->boy = i - bas;
            if (sayi_coz_i64(t->ptr, t->boy, &t->sayi) != 0) {
                tore_hata_kur(d, TORE_HATA_SINIR, t->satir, t->sutun, "64-bit tamsayi siniri asildi");
                return -1;
            }
            d->tok_say++;
            continue;
        }

        if (id_bas_mi(c)) {
            size_t bas = i;
            while (i < n && id_devam_mi((unsigned char)s[i])) {
                unsigned char ch = (unsigned char)s[i];
                if ((ch & 0xC0u) != 0x80u) sutun++;
                i++;
            }
            t->tur = TOK_ID;
            t->ptr = s + bas;
            t->boy = i - bas;
            d->tok_say++;
            continue;
        }

        tore_hata_kur(d, TORE_HATA_SOZDIZIM, satir, sutun, "beklenmeyen karakter: 0x%02X", (unsigned)c);
        return -1;
    }

    ToreTok *eof = &d->toklar[d->tok_say++];
    memset(eof, 0, sizeof(*eof));
    eof->tur = TOK_EOF;
    eof->satir = satir;
    eof->sutun = sutun;
    return 0;
}

/* ---------------- Tablo arama ---------------- */
int tore_yapi_bul(const ToreDerleyici *d, const char *p, size_t n) {
    for (size_t i = 0u; i < d->yapi_say; i++) {
        if (strlen(d->yapilar[i].ad) == n && memcmp(d->yapilar[i].ad, p, n) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int tore_alan_bul(const ToreYapi *y, const char *p, size_t n) {
    for (size_t i = 0u; i < y->alan_say; i++) {
        if (strlen(y->alanlar[i].ad) == n && memcmp(y->alanlar[i].ad, p, n) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int tore_dis_bul(const ToreDerleyici *d, const char *p, size_t n) {
    for (size_t i = 0u; i < d->dis_say; i++) {
        if (strlen(d->disler[i].ad) == n && memcmp(d->disler[i].ad, p, n) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int tore_islev_bul(const ToreDerleyici *d, const char *p, size_t n) {
    for (size_t i = 0u; i < d->islev_say; i++) {
        if (strlen(d->islevler[i].ad) == n && memcmp(d->islevler[i].ad, p, n) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int tore_var_bul(const ToreDerleyici *d, const char *p, size_t n) {
    for (size_t i = 0u; i < d->var_say; i++) {
        if (d->vars[i].var && strlen(d->vars[i].ad) == n && memcmp(d->vars[i].ad, p, n) == 0) {
            return (int)i;
        }
    }
    return -1;
}

int tore_var_ekle(ToreDerleyici *d, const ToreTok *t, const char *p, size_t n, ToreTip tip, int yapi_id) {
    if (tore_ayrilmis_sozcuk_mu(p, n)) {
        tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "ayrilmis anahtar sozcuk degisken adi olamaz");
        return -1;
    }
    int ix = tore_var_bul(d, p, n);
    if (ix >= 0) {
        d->vars[ix].tip = tip;
        d->vars[ix].yapi_id = yapi_id;
        if (tip == TIP_SIR) {
            d->vars[ix].sir_kullandi = 1;
            d->slot_sir_kullandi[ix] = 1u;
        }
        return ix;
    }
    if (d->var_say >= TORE_MAX_VAR) {
        tore_tok_hata(d, TORE_HATA_SINIR, t, "yerel degisken siniri asildi (%u)", (unsigned)TORE_MAX_VAR);
        return -1;
    }
    ix = (int)d->var_say++;
    d->vars[ix].var = 1;
    if (tore_ad_kopyala(d->vars[ix].ad, TORE_AD_BOY, p, n) != 0) {
        tore_tok_hata(d, TORE_HATA_SINIR, t, "degisken adi cok uzun");
        return -1;
    }
    d->vars[ix].tip = tip;
    d->vars[ix].yapi_id = yapi_id;
    d->vars[ix].sir_kullandi = (tip == TIP_SIR) ? 1 : 0;
    if (tip == TIP_SIR) d->slot_sir_kullandi[ix] = 1u;
    return ix;
}

void tore_taint_al(const ToreDerleyici *d, ToreTaintSnap *snap) {
    memset(snap, 0, sizeof(*snap));
    for (size_t i = 0u; i < TORE_MAX_VAR; i++) snap->vars[i] = d->vars[i];
    snap->bellek_sir = d->bellek_sir_bulasti;
    snap->bellek_veri = d->bellek_veri_bulasti;
    snap->bellek_ham_sir = d->bellek_ham_sir_bulasti;
    snap->bellek_ham_veri = d->bellek_ham_veri_bulasti;
    snap->harf_sir = d->harf_sir_bulasti;
    snap->harf_veri = d->harf_veri_bulasti;
    snap->bayt_sir = d->bayt_sir_bulasti;
    snap->bayt_veri = d->bayt_veri_bulasti;
    snap->durum_veri = d->durum_veri_bulasti;
    snap->yigin_sir = d->yigin_sir_bulasti;
    snap->yigin_veri = d->yigin_veri_bulasti;
    snap->tut_sir = d->tut_sir_bulasti;
    snap->tut_veri = d->tut_veri_bulasti;
    memcpy(snap->tut_sir_var, d->tut_sir_var, sizeof(snap->tut_sir_var));
    memcpy(snap->tut_veri_var, d->tut_veri_var, sizeof(snap->tut_veri_var));
    memcpy(snap->tut_var, d->tut_var, sizeof(snap->tut_var));
}

void tore_taint_yukle(ToreDerleyici *d, const ToreTaintSnap *snap) {
    for (size_t i = 0u; i < TORE_MAX_VAR; i++) d->vars[i] = snap->vars[i];
    d->bellek_sir_bulasti = snap->bellek_sir;
    d->bellek_veri_bulasti = snap->bellek_veri;
    d->bellek_ham_sir_bulasti = snap->bellek_ham_sir;
    d->bellek_ham_veri_bulasti = snap->bellek_ham_veri;
    d->harf_sir_bulasti = snap->harf_sir;
    d->harf_veri_bulasti = snap->harf_veri;
    d->bayt_sir_bulasti = snap->bayt_sir;
    d->bayt_veri_bulasti = snap->bayt_veri;
    d->durum_veri_bulasti = snap->durum_veri;
    d->yigin_sir_bulasti = snap->yigin_sir;
    d->yigin_veri_bulasti = snap->yigin_veri;
    d->tut_sir_bulasti = snap->tut_sir;
    d->tut_veri_bulasti = snap->tut_veri;
    memcpy(d->tut_sir_var, snap->tut_sir_var, sizeof(d->tut_sir_var));
    memcpy(d->tut_veri_var, snap->tut_veri_var, sizeof(d->tut_veri_var));
    memcpy(d->tut_var, snap->tut_var, sizeof(d->tut_var));
}

void tore_taint_birles_snap(ToreTaintSnap *hedef, const ToreTaintSnap *a, const ToreTaintSnap *b) {
    ToreTaintSnap gec;
    memset(&gec, 0, sizeof(gec));
    for (size_t i = 0u; i < TORE_MAX_VAR; i++) {
        if (a->vars[i].var && b->vars[i].var && strcmp(a->vars[i].ad, b->vars[i].ad) == 0) {
            gec.vars[i] = a->vars[i];
            gec.vars[i].tip = tore_tip_birles(a->vars[i].tip, b->vars[i].tip);
            gec.vars[i].sir_kullandi = (a->vars[i].sir_kullandi || b->vars[i].sir_kullandi);
            if (a->vars[i].yapi_id != b->vars[i].yapi_id) gec.vars[i].yapi_id = -1;
        } else if (a->vars[i].var) {
            gec.vars[i] = a->vars[i];
        } else if (b->vars[i].var) {
            gec.vars[i] = b->vars[i];
        }
        gec.tut_sir_var[i] = (uint8_t)(a->tut_sir_var[i] || b->tut_sir_var[i]);
        gec.tut_veri_var[i] = (uint8_t)(a->tut_veri_var[i] || b->tut_veri_var[i]);
        gec.tut_var[i] = (uint8_t)(a->tut_var[i] || b->tut_var[i]);
    }
    gec.bellek_sir = (a->bellek_sir || b->bellek_sir);
    gec.bellek_veri = (a->bellek_veri || b->bellek_veri);
    gec.bellek_ham_sir = (a->bellek_ham_sir || b->bellek_ham_sir);
    gec.bellek_ham_veri = (a->bellek_ham_veri || b->bellek_ham_veri);
    gec.harf_sir = (a->harf_sir || b->harf_sir);
    gec.harf_veri = (a->harf_veri || b->harf_veri);
    gec.bayt_sir = (a->bayt_sir || b->bayt_sir);
    gec.bayt_veri = (a->bayt_veri || b->bayt_veri);
    gec.durum_veri = (a->durum_veri || b->durum_veri);
    gec.yigin_sir = (a->yigin_sir || b->yigin_sir);
    gec.yigin_veri = (a->yigin_veri || b->yigin_veri);
    gec.tut_sir = (a->tut_sir || b->tut_sir);
    gec.tut_veri = (a->tut_veri || b->tut_veri);
    *hedef = gec;
}

void tore_taint_birles(ToreDerleyici *d, const ToreTaintSnap *a, const ToreTaintSnap *b) {
    ToreTaintSnap gec;
    tore_taint_birles_snap(&gec, a, b);
    tore_taint_yukle(d, &gec);
}

/* ---------------- 1. Geçiş: bildirimleri kaydet ---------------- */
void tore_nl_atla(ToreDerleyici *d) {
    while (d->pos < d->tok_say && d->toklar[d->pos].tur == TOK_NL) d->pos++;
}

int tore_gecis1_tara(ToreDerleyici *d) {
    d->pos = 0u;
    tore_nl_atla(d);
    if (!tore_tok_es(&d->toklar[d->pos], "töre")) {
        tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[d->pos], "program 'töre' basligi ile baslamali");
        return -1;
    }
    d->pos++;
    if (d->toklar[d->pos].tur == TOK_SAYI) d->pos++;
    if (d->toklar[d->pos].tur == TOK_NL) d->pos++;

    int derinlik = 1;
    while (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_EOF) {
        tore_nl_atla(d);
        ToreTok *t = &d->toklar[d->pos];
        if (t->tur == TOK_EOF) break;

        if (derinlik == 1 && tore_tok_es(t, "kullan")) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "kullan yalniz tore_derle_dosya ile cozumlenir");
            return -1;
        }

        if (derinlik == 1 && tore_tok_es(t, "bayt_alan")) {
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_alan boyutu eksik");
                return -1;
            }
            ToreTok *tn = &d->toklar[d->pos];
            if (tn->tur != TOK_SAYI || tn->sayi < 1 || (uint64_t)tn->sayi > TORE_MAX_BAYT_ALAN) {
                tore_tok_hata(d, TORE_HATA_SINIR, tn, "bayt_alan 1..4194304 araliginda olmali");
                return -1;
            }
            if (d->bayt_var) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "birden fazla bayt_alan tanimlanamaz");
                return -1;
            }
            d->bayt_var = 1;
            d->bayt_boy = (size_t)tn->sayi;
            d->pos++;
            if (d->pos < d->tok_say && d->toklar[d->pos].tur == TOK_NL) d->pos++;
            continue;
        }

        if (derinlik == 1 && tore_tok_es(t, "yapı")) {
            if (d->yapi_say >= TORE_MAX_YAPI) {
                tore_tok_hata(d, TORE_HATA_SINIR, t, "yapi sayisi siniri asildi");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yapi adi eksik");
                return -1;
            }
            ToreTok *ad = &d->toklar[d->pos++];
            if (ad->tur != TOK_ID || tore_ayrilmis_sozcuk_mu(ad->ptr, ad->boy)) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "gecerli yapi adi bekleniyordu");
                return -1;
            }
            if (tore_yapi_bul(d, ad->ptr, ad->boy) >= 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "yapi zaten tanimli");
                return -1;
            }
            ToreYapi *y = &d->yapilar[d->yapi_say++];
            memset(y, 0, sizeof(*y));
            if (tore_ad_kopyala(y->ad, TORE_AD_BOY, ad->ptr, ad->boy) != 0) {
                tore_tok_hata(d, TORE_HATA_SINIR, ad, "yapi adi cok uzun");
                return -1;
            }
            tore_nl_atla(d);
            while (d->pos < d->tok_say && !tore_tok_es(&d->toklar[d->pos], "bitir")) {
                if (d->toklar[d->pos].tur == TOK_EOF) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "yapi icin 'bitir' eksik");
                    return -1;
                }
                if (y->alan_say >= TORE_MAX_ALAN) {
                    tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[d->pos], "yapi alan siniri asildi");
                    return -1;
                }
                ToreTok *fa = &d->toklar[d->pos++];
                if (fa->tur != TOK_ID || tore_ayrilmis_sozcuk_mu(fa->ptr, fa->boy)) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, fa, "gecerli alan adi bekleniyordu");
                    return -1;
                }
                if (tore_alan_bul(y, fa->ptr, fa->boy) >= 0) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, fa, "yapi alani tekrar edemez");
                    return -1;
                }
                if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_IKI) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, fa, "':' bekleniyordu");
                    return -1;
                }
                d->pos++;
                if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, fa, "alan tipi eksik");
                    return -1;
                }
                ToreTok *ft = &d->toklar[d->pos++];
                ToreTip tip = TIP_SAYI;
                if (tore_tip_coz(ft, &tip) != 0) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, ft, "gecersiz alan tipi");
                    return -1;
                }
                if (tore_ad_kopyala(y->alanlar[y->alan_say].ad, TORE_AD_BOY, fa->ptr, fa->boy) != 0) {
                    tore_tok_hata(d, TORE_HATA_SINIR, fa, "alan adi cok uzun");
                    return -1;
                }
                y->alanlar[y->alan_say].tip = tip;
                y->alan_say++;
                tore_nl_atla(d);
            }
            if (d->pos >= d->tok_say || !tore_tok_es(&d->toklar[d->pos], "bitir")) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "yapi kapanis 'bitir' eksik");
                return -1;
            }
            d->pos++;
            tore_nl_atla(d);
            continue;
        }

        if (derinlik == 1 && tore_tok_es(t, "dış")) {
            if (d->dis_say >= TORE_MAX_DIS) {
                tore_tok_hata(d, TORE_HATA_SINIR, t, "dis cagri bildirim siniri asildi");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dis islev adi eksik");
                return -1;
            }
            ToreTok *ad = &d->toklar[d->pos++];
            if (ad->tur != TOK_ID || !tore_c_kimlik_ok(ad->ptr, ad->boy)) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "gecerli C dis islev adi bekleniyordu");
                return -1;
            }
            if (tore_dis_bul(d, ad->ptr, ad->boy) >= 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "dis islev zaten tanimli");
                return -1;
            }
            ToreDis *ds = &d->disler[d->dis_say++];
            memset(ds, 0, sizeof(*ds));
            if (tore_ad_kopyala(ds->ad, TORE_AD_BOY, ad->ptr, ad->boy) != 0) {
                tore_tok_hata(d, TORE_HATA_SINIR, ad, "dis islev adi cok uzun");
                return -1;
            }
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_LP) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "'(' bekleniyordu");
                return -1;
            }
            d->pos++;
            while (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_RP) {
                if (d->toklar[d->pos].tur == TOK_EOF || d->toklar[d->pos].tur == TOK_NL) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[d->pos], "')' bekleniyordu");
                    return -1;
                }
                if (ds->param_say >= TORE_MAX_PARAM) {
                    tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[d->pos], "parametre siniri asildi");
                    return -1;
                }
                ToreTok *pa = &d->toklar[d->pos++];
                if (pa->tur != TOK_ID || d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_IKI) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "parametre 'ad: tip' biciminde olmali");
                    return -1;
                }
                d->pos++;
                if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "parametre tipi eksik");
                    return -1;
                }
                ToreTok *pt = &d->toklar[d->pos++];
                ToreTip tip = TIP_SAYI;
                if (tore_tip_coz(pt, &tip) != 0) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pt, "gecersiz parametre tipi");
                    return -1;
                }
                if (tip == TIP_SIR) {
                    tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, pt, "dis islev 'sır' parametre alamaz");
                    return -1;
                }
                ds->param_tip[ds->param_say++] = tip;
                if (d->pos < d->tok_say && d->toklar[d->pos].tur == TOK_VIR) d->pos++;
                else if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_RP) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "',' veya ')' bekleniyordu");
                    return -1;
                }
            }
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_RP) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "')' bekleniyordu");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_OK) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "'->' bekleniyordu");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "donus tipi eksik");
                return -1;
            }
            ToreTok *dt = &d->toklar[d->pos++];
            if (tore_tip_coz(dt, &ds->donus_tip) != 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, dt, "gecersiz donus tipi");
                return -1;
            }
            tore_nl_atla(d);
            continue;
        }

        if (derinlik == 1 && tore_tok_es(t, "işlev")) {
            if (d->islev_say >= TORE_MAX_ISLEV) {
                tore_tok_hata(d, TORE_HATA_SINIR, t, "islev sayisi siniri asildi");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "islev adi eksik");
                return -1;
            }
            ToreTok *ad = &d->toklar[d->pos++];
            if (ad->tur != TOK_ID || tore_ayrilmis_sozcuk_mu(ad->ptr, ad->boy)) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "gecerli islev adi bekleniyordu");
                return -1;
            }
            if (tore_islev_bul(d, ad->ptr, ad->boy) >= 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "islev zaten tanimli");
                return -1;
            }
            ToreIslev *fn = &d->islevler[d->islev_say++];
            memset(fn, 0, sizeof(*fn));
            if (tore_ad_kopyala(fn->ad, TORE_AD_BOY, ad->ptr, ad->boy) != 0) {
                tore_tok_hata(d, TORE_HATA_SINIR, ad, "islev adi cok uzun");
                return -1;
            }
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_LP) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "'(' bekleniyordu");
                return -1;
            }
            d->pos++;
            while (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_RP) {
                if (d->toklar[d->pos].tur == TOK_EOF || d->toklar[d->pos].tur == TOK_NL) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[d->pos], "')' bekleniyordu");
                    return -1;
                }
                if (fn->param_say >= TORE_MAX_PARAM) {
                    tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[d->pos], "parametre siniri asildi");
                    return -1;
                }
                ToreTok *pa = &d->toklar[d->pos++];
                if (pa->tur != TOK_ID || tore_ayrilmis_sozcuk_mu(pa->ptr, pa->boy) ||
                    d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_IKI) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "parametre 'ad: tip' biciminde olmali");
                    return -1;
                }
                for (size_t pk = 0u; pk < fn->param_say; pk++) {
                    if (strlen(fn->param_ad[pk]) == pa->boy && memcmp(fn->param_ad[pk], pa->ptr, pa->boy) == 0) {
                        tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "parametre adi tekrar edemez");
                        return -1;
                    }
                }
                d->pos++;
                if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "parametre tipi eksik");
                    return -1;
                }
                ToreTok *pt = &d->toklar[d->pos++];
                ToreTip tip = TIP_SAYI;
                if (tore_tip_coz(pt, &tip) != 0) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pt, "gecersiz parametre tipi");
                    return -1;
                }
                if (tore_ad_kopyala(fn->param_ad[fn->param_say], TORE_AD_BOY, pa->ptr, pa->boy) != 0) {
                    tore_tok_hata(d, TORE_HATA_SINIR, pa, "parametre adi cok uzun");
                    return -1;
                }
                fn->param_tip[fn->param_say++] = tip;
                if (d->pos < d->tok_say && d->toklar[d->pos].tur == TOK_VIR) d->pos++;
                else if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_RP) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, pa, "',' veya ')' bekleniyordu");
                    return -1;
                }
            }
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_RP) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "')' bekleniyordu");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur != TOK_OK) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "'->' bekleniyordu");
                return -1;
            }
            d->pos++;
            if (d->pos >= d->tok_say || d->toklar[d->pos].tur == TOK_EOF) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "donus tipi eksik");
                return -1;
            }
            ToreTok *dt = &d->toklar[d->pos++];
            if (tore_tip_coz(dt, &fn->donus_tip) != 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, dt, "gecersiz donus tipi");
                return -1;
            }
            if (fn->donus_tip == TIP_SIR) fn->donus_sir = 1;
            tore_nl_atla(d);
            fn->bas_tok = d->pos;
            int fd = 1;
            while (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_EOF) {
                ToreTok *ft = &d->toklar[d->pos];
                if (tore_tok_es(ft, "ise") || tore_tok_es(ft, "yinele") || tore_tok_es(ft, "iken")) fd++;
                else if (tore_tok_es(ft, "bitir")) {
                    fd--;
                    if (fd == 0) {
                        fn->son_tok = d->pos;
                        d->pos++;
                        break;
                    }
                }
                d->pos++;
            }
            if (fd != 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ad, "islev icin 'bitir' eksik");
                return -1;
            }
            tore_nl_atla(d);
            continue;
        }

        if (tore_tok_es(t, "ise") || tore_tok_es(t, "yinele") || tore_tok_es(t, "iken")) {
            derinlik++;
            d->pos++;
            continue;
        }
        if (tore_tok_es(t, "bitir")) {
            derinlik--;
            d->pos++;
            if (derinlik == 0) {
                tore_nl_atla(d);
                if (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_EOF) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[d->pos], "program kapanis 'bitir' sonrasinda fazladan kod");
                    return -1;
                }
                break;
            }
            continue;
        }
        d->pos++;
    }
    if (derinlik != 0) {
        tore_hata_kur(d, TORE_HATA_SOZDIZIM, 1u, 1u, "program kapanis 'bitir' eksik");
        return -1;
    }
    return 0;
}

