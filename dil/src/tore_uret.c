/* töre v0.2 — İfade/deyim derleyicisi, 2. geçiş ve deterministik C99 üretimi */
#include "tore_ic.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------- İfade derleyicisi (postfix / SOV) ---------------- */
static void sir_yerel_sifirla_yaz(ToreDerleyici *d) {
    int sir_var = 0;
    for (size_t i = 0u; i < d->var_say; i++) {
        if ((d->vars[i].var && d->vars[i].sir_kullandi) || d->slot_sir_kullandi[i]) {
            tore_sb_fmt(d->aktif, "    { volatile int64_t *vp=&v[%u]; *vp=0; }\n", (unsigned)i);
            sir_var = 1;
        }
    }
    if (sir_var || d->bellek_sir_bulasti || d->harf_sir_bulasti || d->bayt_sir_bulasti || d->yigin_sir_bulasti || d->tut_sir_bulasti) {
        tore_sb_ekle(d->aktif, "    { for(size_t si=0u;si<64u;si++) ((volatile int64_t*)s)[si]=0; }\n");
    }
    if (d->cur_kul_yigin && d->yigin_sir_bulasti) {
        tore_sb_fmt(d->aktif, "    { for(size_t yi=0u;yi<%uu;yi++) ((volatile int64_t*)yigin)[yi]=0; }\n", (unsigned)TORE_YIGIN_BOY);
    }
    if (d->cur_kul_tut && d->tut_sir_bulasti) {
        tore_sb_fmt(d->aktif, "    { for(size_t ti=0u;ti<%uu;ti++) ((volatile int64_t*)tut_val)[ti]=0; }\n", (unsigned)TORE_TUT_MAX);
    }
}

static ToreTip alan_taint_tip(int sir_flag, int veri_flag) {
    if (sir_flag) return TIP_SIR;
    if (veri_flag) return TIP_VERI;
    return TIP_SAYI;
}

static ToreTip okuma_tip_uygula(ToreTip addr_tip, int sir_flag, int veri_flag) {
    if (sir_flag || addr_tip == TIP_SIR) return TIP_SIR;
    if (veri_flag || addr_tip == TIP_VERI) return TIP_VERI;
    return TIP_SAYI;
}

static void taint_bellek_isaretle(ToreDerleyici *d, int sir, int veri, int ham) {
    if (sir) {
        d->bellek_sir_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.bellek_sir = 1;
        if (ham) {
            d->bellek_ham_sir_bulasti = 1;
            if (d->in_func) d->fn_yaz_taint.bellek_ham_sir = 1;
        }
    }
    if (veri) {
        d->bellek_veri_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.bellek_veri = 1;
        if (ham) {
            d->bellek_ham_veri_bulasti = 1;
            if (d->in_func) d->fn_yaz_taint.bellek_ham_veri = 1;
        }
    }
}

static void taint_harf_isaretle(ToreDerleyici *d, int sir, int veri) {
    if (sir) {
        d->harf_sir_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.harf_sir = 1;
    }
    if (veri) {
        d->harf_veri_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.harf_veri = 1;
    }
}

static void taint_bayt_isaretle(ToreDerleyici *d, int sir, int veri) {
    if (sir) {
        d->bayt_sir_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.bayt_sir = 1;
    }
    if (veri) {
        d->bayt_veri_bulasti = 1;
        if (d->in_func) d->fn_yaz_taint.bayt_veri = 1;
    }
}

static void taint_durum_veri_isaretle(ToreDerleyici *d) {
    d->durum_veri_bulasti = 1;
    if (d->in_func) d->fn_yaz_taint.durum_veri = 1;
}

static int genel_taint_birles(ToreGenelTaint *hedef, const ToreGenelTaint *ek) {
    int ch = 0;
    if (ek->bellek_sir && !hedef->bellek_sir) { hedef->bellek_sir = 1; ch = 1; }
    if (ek->bellek_veri && !hedef->bellek_veri) { hedef->bellek_veri = 1; ch = 1; }
    if (ek->bellek_ham_sir && !hedef->bellek_ham_sir) { hedef->bellek_ham_sir = 1; ch = 1; }
    if (ek->bellek_ham_veri && !hedef->bellek_ham_veri) { hedef->bellek_ham_veri = 1; ch = 1; }
    if (ek->harf_sir && !hedef->harf_sir) { hedef->harf_sir = 1; ch = 1; }
    if (ek->harf_veri && !hedef->harf_veri) { hedef->harf_veri = 1; ch = 1; }
    if (ek->bayt_sir && !hedef->bayt_sir) { hedef->bayt_sir = 1; ch = 1; }
    if (ek->bayt_veri && !hedef->bayt_veri) { hedef->bayt_veri = 1; ch = 1; }
    if (ek->durum_veri && !hedef->durum_veri) { hedef->durum_veri = 1; ch = 1; }
    return ch;
}

static void genel_taint_ekle_aktif(ToreDerleyici *d, const ToreGenelTaint *gt) {
    if (gt->bellek_sir) d->bellek_sir_bulasti = 1;
    if (gt->bellek_veri) d->bellek_veri_bulasti = 1;
    if (gt->bellek_ham_sir) d->bellek_ham_sir_bulasti = 1;
    if (gt->bellek_ham_veri) d->bellek_ham_veri_bulasti = 1;
    if (gt->harf_sir) d->harf_sir_bulasti = 1;
    if (gt->harf_veri) d->harf_veri_bulasti = 1;
    if (gt->bayt_sir) d->bayt_sir_bulasti = 1;
    if (gt->bayt_veri) d->bayt_veri_bulasti = 1;
    if (gt->durum_veri) d->durum_veri_bulasti = 1;
    if (d->in_func) genel_taint_birles(&d->fn_yaz_taint, gt);
}

static void genel_taint_tohumla(ToreDerleyici *d, const ToreGenelTaint *gt) {
    d->bellek_sir_bulasti = gt->bellek_sir;
    d->bellek_veri_bulasti = gt->bellek_veri;
    d->bellek_ham_sir_bulasti = gt->bellek_ham_sir;
    d->bellek_ham_veri_bulasti = gt->bellek_ham_veri;
    d->harf_sir_bulasti = gt->harf_sir;
    d->harf_veri_bulasti = gt->harf_veri;
    d->bayt_sir_bulasti = gt->bayt_sir;
    d->bayt_veri_bulasti = gt->bayt_veri;
    d->durum_veri_bulasti = gt->durum_veri;
}

static void aktif_genel_taint_al(const ToreDerleyici *d, ToreGenelTaint *out) {
    out->bellek_sir = d->bellek_sir_bulasti;
    out->bellek_veri = d->bellek_veri_bulasti;
    out->bellek_ham_sir = d->bellek_ham_sir_bulasti;
    out->bellek_ham_veri = d->bellek_ham_veri_bulasti;
    out->harf_sir = d->harf_sir_bulasti;
    out->harf_veri = d->harf_veri_bulasti;
    out->bayt_sir = d->bayt_sir_bulasti;
    out->bayt_veri = d->bayt_veri_bulasti;
    out->durum_veri = d->durum_veri_bulasti;
}

static ToreDonguKayit *dongu_kayit_bul(ToreDerleyici *d, size_t tok_idx) {
    for (size_t i = 0u; i < d->dongu_kayit_say; i++) {
        if (d->dongu_kayitlar[i].tok_idx == tok_idx) return &d->dongu_kayitlar[i];
    }
    return NULL;
}

static ToreDonguKayit *dongu_kayit_al(ToreDerleyici *d, size_t tok_idx) {
    ToreDonguKayit *bul = dongu_kayit_bul(d, tok_idx);
    if (bul) return bul;
    if (d->dongu_kayit_say >= TORE_MAX_DONGU_KAYIT) {
        tore_hata_kur(d, TORE_HATA_SINIR, d->toklar[tok_idx].satir, d->toklar[tok_idx].sutun, "dongu kayit siniri asildi");
        return NULL;
    }
    if (d->dongu_kayit_say >= d->dongu_kayit_kap) {
        size_t yeni_kap = (d->dongu_kayit_kap == 0u) ? 8u : (d->dongu_kayit_kap * 2u);
        if (yeni_kap > TORE_MAX_DONGU_KAYIT) yeni_kap = TORE_MAX_DONGU_KAYIT;
        ToreDonguKayit *p = (ToreDonguKayit *)realloc(d->dongu_kayitlar, yeni_kap * sizeof(ToreDonguKayit));
        if (!p) {
            tore_hata_kur(d, TORE_HATA_SINIR, 1u, 1u, "dongu kayit bellegi yetersiz");
            return NULL;
        }
        d->dongu_kayitlar = p;
        d->dongu_kayit_kap = yeni_kap;
    }
    ToreDonguKayit *dk = &d->dongu_kayitlar[d->dongu_kayit_say++];
    memset(dk, 0, sizeof(*dk));
    dk->tok_idx = tok_idx;
    return dk;
}

static void dongu_giris_uygula(ToreDerleyici *d, const ToreTaintSnap *snap) {
    for (size_t i = 0u; i < d->var_say && i < TORE_MAX_VAR; i++) {
        if (d->vars[i].var && snap->vars[i].var && strcmp(d->vars[i].ad, snap->vars[i].ad) == 0) {
            d->vars[i].tip = tore_tip_birles(d->vars[i].tip, snap->vars[i].tip);
            d->vars[i].sir_kullandi = (d->vars[i].sir_kullandi || snap->vars[i].sir_kullandi);
            if (d->vars[i].yapi_id != snap->vars[i].yapi_id) d->vars[i].yapi_id = -1;
        }
        d->tut_sir_var[i] = (uint8_t)(d->tut_sir_var[i] || snap->tut_sir_var[i]);
        d->tut_veri_var[i] = (uint8_t)(d->tut_veri_var[i] || snap->tut_veri_var[i]);
        d->tut_var[i] = (uint8_t)(d->tut_var[i] || snap->tut_var[i]);
    }
    for (size_t i = d->var_say; i < TORE_MAX_VAR; i++) {
        d->tut_sir_var[i] = (uint8_t)(d->tut_sir_var[i] || snap->tut_sir_var[i]);
        d->tut_veri_var[i] = (uint8_t)(d->tut_veri_var[i] || snap->tut_veri_var[i]);
        d->tut_var[i] = (uint8_t)(d->tut_var[i] || snap->tut_var[i]);
    }
    if (snap->bellek_sir) d->bellek_sir_bulasti = 1;
    if (snap->bellek_veri) d->bellek_veri_bulasti = 1;
    if (snap->bellek_ham_sir) d->bellek_ham_sir_bulasti = 1;
    if (snap->bellek_ham_veri) d->bellek_ham_veri_bulasti = 1;
    if (snap->harf_sir) d->harf_sir_bulasti = 1;
    if (snap->harf_veri) d->harf_veri_bulasti = 1;
    if (snap->bayt_sir) d->bayt_sir_bulasti = 1;
    if (snap->bayt_veri) d->bayt_veri_bulasti = 1;
    if (snap->durum_veri) d->durum_veri_bulasti = 1;
    if (snap->yigin_sir) d->yigin_sir_bulasti = 1;
    if (snap->yigin_veri) d->yigin_veri_bulasti = 1;
    if (snap->tut_sir) d->tut_sir_bulasti = 1;
    if (snap->tut_veri) d->tut_veri_bulasti = 1;
}

static int dongu_snap_farkli_mi(const ToreTaintSnap *eski, const ToreTaintSnap *yeni) {
    if (eski->bellek_sir != yeni->bellek_sir ||
        eski->bellek_veri != yeni->bellek_veri ||
        eski->bellek_ham_sir != yeni->bellek_ham_sir ||
        eski->bellek_ham_veri != yeni->bellek_ham_veri ||
        eski->harf_sir != yeni->harf_sir ||
        eski->harf_veri != yeni->harf_veri ||
        eski->bayt_sir != yeni->bayt_sir ||
        eski->bayt_veri != yeni->bayt_veri ||
        eski->durum_veri != yeni->durum_veri ||
        eski->yigin_sir != yeni->yigin_sir ||
        eski->yigin_veri != yeni->yigin_veri ||
        eski->tut_sir != yeni->tut_sir ||
        eski->tut_veri != yeni->tut_veri) {
        return 1;
    }
    if (memcmp(eski->tut_sir_var, yeni->tut_sir_var, sizeof(eski->tut_sir_var)) != 0 ||
        memcmp(eski->tut_veri_var, yeni->tut_veri_var, sizeof(eski->tut_veri_var)) != 0 ||
        memcmp(eski->tut_var, yeni->tut_var, sizeof(eski->tut_var)) != 0) {
        return 1;
    }
    for (size_t i = 0u; i < TORE_MAX_VAR; i++) {
        if (eski->vars[i].var && yeni->vars[i].var) {
            if (strcmp(eski->vars[i].ad, yeni->vars[i].ad) != 0 ||
                eski->vars[i].tip != yeni->vars[i].tip ||
                eski->vars[i].sir_kullandi != yeni->vars[i].sir_kullandi ||
                eski->vars[i].yapi_id != yeni->vars[i].yapi_id) {
                return 1;
            }
        } else if (eski->vars[i].var != yeni->vars[i].var) {
            return 1;
        }
    }
    return 0;
}

static int tip_guvenlik_derecesi(ToreTip t) {
    if (t == TIP_SIR) return 3;
    if (t == TIP_VERI) return 2;
    if (t == TIP_ONAYLI) return 1;
    return 0;
}

static int kapsamda_komut_var(const ToreDerleyici *d, size_t bas, size_t son, const char *a, const char *b) {
    for (size_t i = bas; i < son && i < d->tok_say; i++) {
        const ToreTok *t = &d->toklar[i];
        if ((a && tore_tok_es(t, a)) || (b && tore_tok_es(t, b))) return 1;
    }
    return 0;
}

static int ana_govde_komut_var(const ToreDerleyici *d, const char *a, const char *b) {
    size_t i = 0u;
    while (i < d->tok_say && d->toklar[i].tur != TOK_EOF) {
        while (i < d->tok_say && d->toklar[i].tur == TOK_NL) i++;
        if (i >= d->tok_say || d->toklar[i].tur == TOK_EOF) break;
        const ToreTok *t = &d->toklar[i];
        if (tore_tok_es(t, "yapı")) {
            while (i < d->tok_say && !tore_tok_es(&d->toklar[i], "bitir")) i++;
            if (i < d->tok_say) i++;
            continue;
        }
        if (tore_tok_es(t, "dış")) {
            while (i < d->tok_say && d->toklar[i].tur != TOK_NL && d->toklar[i].tur != TOK_EOF) i++;
            continue;
        }
        if (tore_tok_es(t, "işlev")) {
            int fd = 1;
            i++;
            while (i < d->tok_say && fd > 0) {
                if (tore_tok_es(&d->toklar[i], "ise") || tore_tok_es(&d->toklar[i], "yinele") || tore_tok_es(&d->toklar[i], "iken")) fd++;
                else if (tore_tok_es(&d->toklar[i], "bitir")) fd--;
                i++;
            }
            continue;
        }
        if ((a && tore_tok_es(t, a)) || (b && tore_tok_es(t, b))) return 1;
        i++;
    }
    return 0;
}

static void yigin_tasmaz(ToreDerleyici *d, int *sp, const ToreTok *t) {
    if (*sp >= (int)TORE_MAX_IFADE_YIG) {
        tore_tok_hata(d, TORE_HATA_SINIR, t, "ifade yigini tasti");
    }
}

static int satir_sonu_indeks(const ToreDerleyici *d, size_t bas) {
    size_t i = bas;
    while (i < d->tok_say && d->toklar[i].tur != TOK_NL && d->toklar[i].tur != TOK_EOF) i++;
    return (int)i;
}

static int ifade_derle(ToreDerleyici *d, size_t bas, size_t son, SymItem *stk, int *sp);

static int metin_isle(ToreDerleyici *d, const ToreTok *t, SymItem *stk, int *sp) {
    yigin_tasmaz(d, sp, t);
    if (d->hata_kod) return -1;
    tore_sb_ekle(d->aktif, "    s[sp++]=(int64_t)out->harf_boy;\n");
    for (size_t i = 0u; i < t->boy; i++) {
        unsigned char ch = (unsigned char)t->ptr[i];
        if (ch == '\\' && i + 1u < t->boy) {
            char nx = t->ptr[++i];
            if (nx == 'n') ch = '\n';
            else if (nx == 't') ch = '\t';
            else if (nx == 'r') ch = '\r';
            else if (nx == '\\') ch = '\\';
            else if (nx == '"') ch = '"';
            else if (nx == '0') ch = 0u;
            else ch = (unsigned char)nx;
        }
        tore_sb_fmt(d->aktif,
               "    { if(out->harf_boy>=65536u) %s out->harf[out->harf_boy++]=%u; }\n",
               tore_rt_hata_kodu(d), (unsigned)ch);
    }
    SymItem *it = &stk[(*sp)++];
    memset(it, 0, sizeof(*it));
    it->kind = SY_DEGER;
    it->tip = alan_taint_tip(d->harf_sir_bulasti, d->harf_veri_bulasti);
    it->yapi_id = -1;
    return 0;
}

static int dizi_isle(ToreDerleyici *d, size_t lb_idx, size_t rb_idx, SymItem *stk, int *sp) {
    if (d->ifade_derinlik >= TORE_MAX_IFADE_DERIN) {
        tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[lb_idx], "ifade/dizi ic-ice derinlik siniri asildi");
        return -1;
    }
    d->ifade_derinlik++;
    int base = d->bellek_bump;
    int adet = 0;
    size_t i = lb_idx + 1u;
    int any_sir = 0;
    int any_veri = 0;

    while (i < rb_idx) {
        size_t e_son = i;
        int pd = 0;
        while (e_son < rb_idx) {
            if (d->toklar[e_son].tur == TOK_LP || d->toklar[e_son].tur == TOK_LB) pd++;
            else if (d->toklar[e_son].tur == TOK_RP || d->toklar[e_son].tur == TOK_RB) pd--;
            else if (d->toklar[e_son].tur == TOK_VIR && pd == 0) break;
            e_son++;
        }
        if (e_son > i) {
            if (base + adet >= TORE_BELLEK_BOY) {
                d->ifade_derinlik--;
                tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[i], "bellek dizi havuzu doldu");
                return -1;
            }
            SymItem alt[TORE_MAX_IFADE_YIG];
            int asp = 0;
            if (*sp >= (int)TORE_MAX_IFADE_YIG) {
                d->ifade_derinlik--;
                tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[i], "calisma zamani yigini doldu");
                return -1;
            }
            if (ifade_derle(d, i, e_son, alt, &asp) != 0) { d->ifade_derinlik--; return -1; }
            if (asp != 1 || alt[0].kind != SY_DEGER) {
                d->ifade_derinlik--;
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[i], "dizi elemani tek deger olmali");
                return -1;
            }
            if (*sp + asp >= (int)TORE_MAX_IFADE_YIG) {
                d->ifade_derinlik--;
                tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[i], "calisma zamani yigin derinligi asildi");
                return -1;
            }
            if (alt[0].tip == TIP_SIR) any_sir = 1;
            if (alt[0].tip == TIP_VERI) any_veri = 1;
            tore_sb_fmt(d->aktif, "    bellek[%d]=s[--sp];\n", base + adet);
            adet++;
        }
        i = (e_son < rb_idx && d->toklar[e_son].tur == TOK_VIR) ? (e_son + 1u) : e_son;
    }

    taint_bellek_isaretle(d, any_sir, any_veri, 0);
    d->kul_bellek = 1;
    d->kul_bellek_bump = 1;
    d->bellek_bump = base + adet;
    yigin_tasmaz(d, sp, &d->toklar[lb_idx]);
    if (d->hata_kod) { d->ifade_derinlik--; return -1; }
    tore_sb_fmt(d->aktif, "    s[sp++]=INT64_C(%d);\n", base);
    SymItem *it = &stk[(*sp)++];
    memset(it, 0, sizeof(*it));
    it->kind = SY_DEGER;
    it->tip = any_sir ? TIP_SIR : (any_veri ? TIP_VERI : TIP_SAYI);
    it->yapi_id = -1;
    d->ifade_derinlik--;
    return 0;
}

static int alan_ad_olabilir_mi(const ToreDerleyici *d, size_t idx, size_t son, const SymItem *stk, int sp) {
    if (sp < 1) return 0;
    const SymItem *onceki = &stk[sp - 1];
    if (onceki->kind != SY_DEGER || onceki->yapi_id < 0 || onceki->yapi_id >= (int)d->yapi_say) return 0;
    const ToreTok *t = &d->toklar[idx];
    if (t->tur != TOK_ID) return 0;
    if (tore_alan_bul(&d->yapilar[onceki->yapi_id], t->ptr, t->boy) < 0) return 0;
    /* Bir sonraki token alan_oku ise kesin alan adı */
    if (idx + 1u < son && tore_tok_es(&d->toklar[idx + 1u], "alan_oku")) return 1;
    /* Aynı ifade içinde üst parantez düzeyinde alan_yaz varsa alan adı */
    int pd = 0;
    for (size_t k = idx + 1u; k < son; k++) {
        if (d->toklar[k].tur == TOK_LP) pd++;
        else if (d->toklar[k].tur == TOK_RP) {
            if (pd == 0) break;
            pd--;
        } else if (pd == 0 && tore_tok_es(&d->toklar[k], "alan_yaz")) {
            return 1;
        }
    }
    return 0;
}

static int ikili_islem_yaz(ToreDerleyici *d, const ToreTok *t, const char *ad, SymItem *stk, int *sp) {
    if (*sp < 2) {
        tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'%s' icin 2 operand gerekli", ad);
        return -1;
    }
    SymItem b = stk[--(*sp)];
    SymItem a = stk[--(*sp)];
    if (a.kind != SY_DEGER || b.kind != SY_DEGER) {
        tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'%s' gecersiz operand", ad);
        return -1;
    }
    const char *rt = tore_rt_hata_kodu(d);
    if (strcmp(ad, "ekle") == 0) {
        d->kul_ekle = 1;
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp], o=0; if(tore_ekle(a,b,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "eksilt") == 0) {
        d->kul_eksilt = 1;
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp], o=0; if(tore_eksilt(a,b,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "çarp") == 0) {
        d->kul_carp = 1;
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp], o=0; if(tore_carp(a,b,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "böl") == 0) {
        d->kul_bol = 1;
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp], o=0; if(tore_bol(a,b,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "kalan") == 0) {
        d->kul_kalan = 1;
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp], o=0; if(tore_kalan(a,b,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "eş") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a==b)?1:0; }\n");
    } else if (strcmp(ad, "küçük") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a<b)?1:0; }\n");
    } else if (strcmp(ad, "büyük") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a>b)?1:0; }\n");
    } else if (strcmp(ad, "en_küçük") == 0 || strcmp(ad, "daralt") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a<b)?a:b; }\n");
    } else if (strcmp(ad, "en_büyük") == 0 || strcmp(ad, "genişlet") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a>b)?a:b; }\n");
    } else if (strcmp(ad, "kıyas") == 0 || strcmp(ad, "tart") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a<b)?-1:((a>b)?1:0); }\n");
    } else if (strcmp(ad, "eşik") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a<b)?0:a; }\n");
    } else if (strcmp(ad, "ölç") == 0) {
        int ra = tip_guvenlik_derecesi(a.tip);
        int rb = tip_guvenlik_derecesi(b.tip);
        int r = (ra > rb) ? ra : rb;
        tore_sb_fmt(d->aktif, "    { sp-=2; s[sp++]=INT64_C(%d); }\n", r);
        SymItem *it = &stk[(*sp)++];
        memset(it, 0, sizeof(*it));
        it->kind = SY_DEGER;
        it->yapi_id = -1;
        it->tip = TIP_SAYI;
        return 0;
    } else if (strcmp(ad, "uzlaş") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a<b)?a:b; }\n");
    } else if (strcmp(ad, "trit5_çöz") == 0) {
        d->kul_trit5_coz = 1;
        tore_sb_fmt(d->aktif, "    { int64_t sl=s[--sp], bt=s[--sp], o=0; if(tore_trit5_coz(bt,sl,&o)!=0) %s s[sp++]=o; }\n", rt);
    } else if (strcmp(ad, "özetle") == 0) {
        d->kul_ozetle = 1;
        tore_sb_fmt(d->aktif, "    { int64_t uz=s[--sp], bs=s[--sp], o=0; if(tore_sha256_64(out->harf,out->harf_boy,bs,uz,&o)!=0) %s s[sp++]=o; }\n", rt);
        SymItem *it = &stk[(*sp)++];
        memset(it, 0, sizeof(*it));
        it->kind = SY_DEGER;
        it->yapi_id = -1;
        if (d->harf_sir_bulasti || a.tip == TIP_SIR || b.tip == TIP_SIR) it->tip = TIP_SIR;
        else if (d->harf_veri_bulasti || a.tip == TIP_VERI || b.tip == TIP_VERI) it->tip = TIP_VERI;
        else it->tip = TIP_SAYI;
        return 0;
    } else if (strcmp(ad, "ve") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a!=0&&b!=0)?1:0; }\n");
    } else if (strcmp(ad, "veya") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(a!=0||b!=0)?1:0; }\n");
    } else if (strcmp(ad, "bit_ve") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(int64_t)((uint64_t)a&(uint64_t)b); }\n");
    } else if (strcmp(ad, "bit_veya") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(int64_t)((uint64_t)a|(uint64_t)b); }\n");
    } else if (strcmp(ad, "bit_xor") == 0 || strcmp(ad, "bit_fark") == 0) {
        tore_sb_ekle(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; s[sp++]=(int64_t)((uint64_t)a^(uint64_t)b); }\n");
    } else if (strcmp(ad, "sola_kay") == 0) {
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; if(b<0||b>=64) %s s[sp++]=(int64_t)((uint64_t)a<<(unsigned)b); }\n", rt);
    } else if (strcmp(ad, "sağa_kay") == 0) {
        tore_sb_fmt(d->aktif, "    { int64_t b=s[--sp], a=s[--sp]; if(b<0||b>=64) %s s[sp++]=(int64_t)((uint64_t)a>>(unsigned)b); }\n", rt);
    }
    SymItem *it = &stk[(*sp)++];
    memset(it, 0, sizeof(*it));
    it->kind = SY_DEGER;
    it->yapi_id = -1;
    if (a.tip == TIP_SIR || b.tip == TIP_SIR) it->tip = TIP_SIR;
    else if (a.tip == TIP_VERI || b.tip == TIP_VERI) it->tip = TIP_VERI;
    else it->tip = TIP_SAYI;
    return 0;
}

static int ifade_derle_ic(ToreDerleyici *d, size_t bas, size_t son, SymItem *stk, int *sp);

static int ifade_derle(ToreDerleyici *d, size_t bas, size_t son, SymItem *stk, int *sp) {
    if (d->ifade_derinlik >= TORE_MAX_IFADE_DERIN) {
        tore_tok_hata(d, TORE_HATA_SINIR, &d->toklar[bas], "ifade ic-ice derinlik siniri asildi");
        return -1;
    }
    d->ifade_derinlik++;
    int rc = ifade_derle_ic(d, bas, son, stk, sp);
    d->ifade_derinlik--;
    return rc;
}

static int ifade_derle_ic(ToreDerleyici *d, size_t bas, size_t son, SymItem *stk, int *sp) {
    size_t i = bas;
    while (i < son) {
        if (d->hata_kod) return -1;
        const ToreTok *t = &d->toklar[i];

        if (t->tur == TOK_SAYI) {
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            if (t->sayi == INT64_MIN) tore_sb_ekle(d->aktif, "    s[sp++]=INT64_MIN;\n");
            else tore_sb_fmt(d->aktif, "    s[sp++]=INT64_C(%lld);\n", (long long)t->sayi);
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER; it->tip = TIP_SAYI; it->yapi_id = -1;
            it->sabit_mi = 1; it->sabit_deger = t->sayi;
            i++;
            continue;
        }

        if (t->tur == TOK_METIN) {
            if (metin_isle(d, t, stk, sp) != 0) return -1;
            i++;
            continue;
        }

        if (t->tur == TOK_LP) {
            int pd = 1;
            size_t j = i + 1u;
            while (j < son && pd > 0) {
                if (d->toklar[j].tur == TOK_LP) pd++;
                else if (d->toklar[j].tur == TOK_RP) pd--;
                if (pd > 0) j++;
            }
            if (pd != 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "kapanmamis '('");
                return -1;
            }
            if (ifade_derle(d, i + 1u, j, stk, sp) != 0) return -1;
            i = j + 1u;
            continue;
        }

        if (t->tur == TOK_LB) {
            int pd = 1;
            size_t j = i + 1u;
            while (j < son && pd > 0) {
                if (d->toklar[j].tur == TOK_LB) pd++;
                else if (d->toklar[j].tur == TOK_RB) pd--;
                if (pd > 0) j++;
            }
            if (pd != 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "kapanmamis '['");
                return -1;
            }
            if (dizi_isle(d, i, j, stk, sp) != 0) return -1;
            i = j + 1u;
            continue;
        }

        if (t->tur != TOK_ID) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "ifade icinde beklenmeyen simge");
            return -1;
        }

        /* Anahtar kelime / işleç denetimi */
        if (tore_tok_es(t, "ekle") || tore_tok_es(t, "eksilt") || tore_tok_es(t, "çarp") || tore_tok_es(t, "böl") || tore_tok_es(t, "kalan") ||
            tore_tok_es(t, "eş") || tore_tok_es(t, "küçük") || tore_tok_es(t, "büyük") || tore_tok_es(t, "en_küçük") || tore_tok_es(t, "daralt") ||
            tore_tok_es(t, "en_büyük") || tore_tok_es(t, "genişlet") || tore_tok_es(t, "kıyas") || tore_tok_es(t, "tart") || tore_tok_es(t, "eşik") ||
            tore_tok_es(t, "ölç") || tore_tok_es(t, "uzlaş") || tore_tok_es(t, "trit5_çöz") || tore_tok_es(t, "özetle") ||
            tore_tok_es(t, "ve") || tore_tok_es(t, "veya") || tore_tok_es(t, "bit_ve") || tore_tok_es(t, "bit_veya") ||
            tore_tok_es(t, "bit_xor") || tore_tok_es(t, "bit_fark") || tore_tok_es(t, "sola_kay") || tore_tok_es(t, "sağa_kay")) {
            char opad[32];
            tore_ad_kopyala(opad, sizeof(opad), t->ptr, t->boy);
            if (ikili_islem_yaz(d, t, opad, stk, sp) != 0) return -1;
            i++;
            continue;
        }

        if (tore_tok_es(t, "seç")) {
            if (*sp < 3) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'seç' icin 3 operand gerekli (kosul dogru yanlis)");
                return -1;
            }
            SymItem y = stk[--(*sp)];
            SymItem d_ = stk[--(*sp)];
            SymItem k = stk[--(*sp)];
            if (k.kind != SY_DEGER || d_.kind != SY_DEGER || y.kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'seç' gecersiz operand");
                return -1;
            }
            tore_sb_ekle(d->aktif, "    { int64_t y=s[--sp], d_=s[--sp], k=s[--sp]; s[sp++]=(k!=0)?d_:y; }\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->yapi_id = -1;
            if (k.tip == TIP_SIR || d_.tip == TIP_SIR || y.tip == TIP_SIR) it->tip = TIP_SIR;
            else if (k.tip == TIP_VERI || d_.tip == TIP_VERI || y.tip == TIP_VERI) it->tip = TIP_VERI;
            else if (d_.tip == TIP_ONAYLI && y.tip == TIP_ONAYLI) it->tip = TIP_ONAYLI;
            else it->tip = TIP_SAYI;
            i++;
            continue;
        }

        if (tore_tok_es(t, "yükle")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yükle operand eksik"); return -1; }
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "kopyala")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "kopyala operand eksik"); return -1; }
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "tut")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tut operand eksik"); return -1; }
            if (!d->cur_kul_tut) { tore_tok_hata(d, TORE_HATA_SINIR, t, "tut tamponu baslatilmadi"); return -1; }
            int vs = stk[*sp - 1].var_slot_p1 - 1;
            if (vs >= 0 && vs < (int)TORE_MAX_VAR) d->tut_var[vs] = 1u;
            if (stk[*sp - 1].tip == TIP_SIR) {
                d->tut_sir_bulasti = 1;
                if (vs >= 0 && vs < (int)TORE_MAX_VAR) d->tut_sir_var[vs] = 1u;
            } else if (stk[*sp - 1].tip == TIP_VERI) {
                d->tut_veri_bulasti = 1;
                if (vs >= 0 && vs < (int)TORE_MAX_VAR) d->tut_veri_var[vs] = 1u;
            }
            tore_sb_fmt(d->aktif, "    { if(tut_sp>=%uu) %s tut_slot[tut_sp]=%d; tut_val[tut_sp]=s[sp-1]; tut_sp++; }\n",
                   (unsigned)TORE_TUT_MAX, tore_rt_hata_kodu(d), vs);
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "yığına_koy")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yığına_koy operand eksik"); return -1; }
            if (!d->cur_kul_yigin) { tore_tok_hata(d, TORE_HATA_SINIR, t, "yigin tamponu baslatilmadi"); return -1; }
            SymItem val = stk[--(*sp)];
            if (val.tip == TIP_SIR) d->yigin_sir_bulasti = 1;
            else if (val.tip == TIP_VERI) d->yigin_veri_bulasti = 1;
            tore_sb_fmt(d->aktif, "    { if(ysp>=%uu) %s yigin[ysp++]=s[--sp]; }\n",
                   (unsigned)TORE_YIGIN_BOY, tore_rt_hata_kodu(d));
            i++; continue;
        }
        if (tore_tok_es(t, "yığından_al")) {
            if (!d->cur_kul_yigin) { tore_tok_hata(d, TORE_HATA_SINIR, t, "yigin tamponu baslatilmadi"); return -1; }
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            tore_sb_fmt(d->aktif, "    { if(ysp==0u) %s s[sp++]=yigin[--ysp]; }\n", tore_rt_hata_kodu(d));
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->yapi_id = -1;
            it->tip = d->yigin_sir_bulasti ? TIP_SIR : (d->yigin_veri_bulasti ? TIP_VERI : TIP_SAYI);
            i++; continue;
        }
        if (tore_tok_es(t, "girdi_oku")) {
            if (d->in_func) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "girdi_oku yalniz ust duzeyde kullanilir"); return -1; }
            d->kul_girdi_oku = 1;
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            tore_sb_ekle(d->aktif, "    s[sp++]=(bas&&girdi_imlec<bas_adet)?bas[girdi_imlec++]:0;\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->tip = TIP_VERI;
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "birleştir")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "birleştir operand eksik"); return -1; }
            SymItem ch = stk[--(*sp)];
            taint_harf_isaretle(d, ch.tip == TIP_SIR, ch.tip == TIP_VERI);
            tore_sb_fmt(d->aktif,
                   "    { int64_t ch=s[--sp]; if(ch<0||ch>255||out->harf_boy>=65536u) %s out->harf[out->harf_boy++]=(uint8_t)ch; s[sp++]=(int64_t)out->harf_boy; }\n",
                   tore_rt_hata_kodu(d));
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->yapi_id = -1;
            it->cagri_sonuc = 1;
            it->tip = okuma_tip_uygula(ch.tip, d->harf_sir_bulasti, d->harf_veri_bulasti);
            i++; continue;
        }
        if (tore_tok_es(t, "dizi_kıyas")) {
            if (*sp < 3) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dizi_kıyas icin 3 operand gerekli"); return -1; }
            SymItem n_it = stk[--(*sp)];
            SymItem b2 = stk[--(*sp)];
            SymItem b1 = stk[--(*sp)];
            if (n_it.kind != SY_DEGER || b2.kind != SY_DEGER || b1.kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dizi_kıyas gecersiz operand"); return -1;
            }
            d->kul_dizi_kiyas = 1;
            d->kul_bellek = 1;
            d->kul_bellek_tam = 1;
            tore_sb_fmt(d->aktif,
                   "    { int64_t n=s[--sp],b2=s[--sp],b1=s[--sp],o=0; if(tore_dizi_kiyas(bellek,b1,b2,n,&o)!=0) %s s[sp++]=o; }\n",
                   tore_rt_hata_kodu(d));
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->yapi_id = -1;
            if (d->bellek_sir_bulasti || b1.tip == TIP_SIR || b2.tip == TIP_SIR || n_it.tip == TIP_SIR) it->tip = TIP_SIR;
            else if (d->bellek_veri_bulasti || b1.tip == TIP_VERI || b2.tip == TIP_VERI || n_it.tip == TIP_VERI) it->tip = TIP_VERI;
            else it->tip = TIP_SAYI;
            i++; continue;
        }
        if (tore_tok_es(t, "tablo_bak")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tablo_bak operand eksik"); return -1; }
            d->kul_tablo_bak = 1;
            tore_sb_fmt(d->aktif,
                   "    { int64_t ix=s[--sp]; if(ix<0||ix>=256) %s s[sp++]=(int64_t)TORE_ASCII_KUCUK[ix]; }\n",
                   tore_rt_hata_kodu(d));
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "trit5_kodla")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "trit5_kodla operand eksik"); return -1; }
            d->kul_trit5_kodla = 1;
            d->kul_bellek = 1;
            if (stk[*sp - 1].sabit_mi && stk[*sp - 1].sabit_deger >= 0 &&
                stk[*sp - 1].sabit_deger <= TORE_BELLEK_BOY - 5) {
                int need = (int)stk[*sp - 1].sabit_deger + 5;
                if (need > d->bellek_sabit_max) d->bellek_sabit_max = need;
            } else {
                d->kul_bellek_tam = 1;
            }
            tore_sb_fmt(d->aktif,
                   "    { int64_t bs=s[--sp], o=0; if(tore_trit5_kodla(bellek,bs,&o)!=0) %s s[sp++]=o; }\n",
                   tore_rt_hata_kodu(d));
            stk[*sp - 1].tip = okuma_tip_uygula(stk[*sp - 1].tip, d->bellek_sir_bulasti, d->bellek_veri_bulasti);
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "trit5_tuzak")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "trit5_tuzak operand eksik"); return -1; }
            tore_sb_ekle(d->aktif, "    { int64_t bt=s[--sp]; s[sp++]=(bt<0||bt>=243)?1:0; }\n");
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "trit5_tart")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "trit5_tart operand eksik"); return -1; }
            d->kul_trit5_tart = 1;
            tore_sb_ekle(d->aktif, "    { int64_t bt=s[--sp]; s[sp++]=tore_trit5_tart(bt); }\n");
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "işaret_çevir")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "işaret_çevir operand eksik"); return -1; }
            tore_sb_fmt(d->aktif, "    { if(s[sp-1]==INT64_MIN) %s s[sp-1]=-s[sp-1]; }\n", tore_rt_hata_kodu(d));
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "değil")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "değil operand eksik"); return -1; }
            tore_sb_ekle(d->aktif, "    s[sp-1]=(s[sp-1]==0)?1:0;\n");
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "bit_değil") || tore_tok_es(t, "bit_ters")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bit_ters operand eksik"); return -1; }
            tore_sb_ekle(d->aktif, "    s[sp-1]=(int64_t)(~(uint64_t)s[sp-1]);\n");
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "maskele")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "maskele operand eksik"); return -1; }
            tore_sb_ekle(d->aktif, "    s[sp-1]=INT64_C(0);\n");
            stk[*sp - 1].tip = TIP_SAYI;
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "onayla")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "onayla operand eksik"); return -1; }
            if (stk[*sp - 1].tip == TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "sır etiketli deger onayla ile acilamaz; once maskele kullanin");
                return -1;
            }
            stk[*sp - 1].tip = TIP_ONAYLI;
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].var_slot_p1 = 0;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "gönder")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "gönder operand eksik"); return -1; }
            if (stk[*sp - 1].tip == TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "maskesiz sır 'gönder' kanalina verilemez");
                return -1;
            }
            tore_sb_fmt(d->aktif, "    { if(out->gonder_adet>=%uu) %s out->gonder[out->gonder_adet++]=s[--sp]; }\n", (unsigned)TORE_KANAL_BOY, tore_rt_hata_kodu(d));
            (*sp)--;
            i++; continue;
        }
        if (tore_tok_es(t, "emir")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "emir operand eksik"); return -1; }
            if (stk[*sp - 1].tip == TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "maskesiz sır 'emir' kanalina verilemez");
                return -1;
            }
            if (stk[*sp - 1].tip == TIP_VERI) {
                tore_tok_hata(d, TORE_HATA_VERI_EMIR, t, "onaysiz dis 'veri' emir kanalina verilemez; once onayla kullanin");
                return -1;
            }
            tore_sb_fmt(d->aktif, "    { if(out->emir_adet>=%uu) %s out->emir[out->emir_adet++]=s[--sp]; }\n", (unsigned)TORE_KANAL_BOY, tore_rt_hata_kodu(d));
            (*sp)--;
            i++; continue;
        }
        if (tore_tok_es(t, "durum_oku")) {
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            tore_sb_ekle(d->aktif, "    s[sp++]=out->durum_no;\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->tip = alan_taint_tip(0, d->durum_veri_bulasti);
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "durum_geç")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "durum_geç operand eksik"); return -1; }
            if (stk[*sp - 1].tip == TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "sır etiketli deger durum_geç ile aciga cikamaz");
                return -1;
            }
            if (stk[*sp - 1].tip == TIP_VERI) taint_durum_veri_isaretle(d);
            tore_sb_ekle(d->aktif, "    out->durum_no=s[--sp];\n");
            (*sp)--;
            i++; continue;
        }
        if (tore_tok_es(t, "bellek_oku")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bellek_oku indeks eksik"); return -1; }
            d->kul_bellek = 1;
            if (stk[*sp - 1].sabit_mi && stk[*sp - 1].sabit_deger >= 0 &&
                stk[*sp - 1].sabit_deger < TORE_BELLEK_BOY) {
                int need = (int)stk[*sp - 1].sabit_deger + 1;
                if (need > d->bellek_sabit_max) d->bellek_sabit_max = need;
            } else {
                d->kul_bellek_tam = 1;
            }
            tore_sb_fmt(d->aktif, "    { int64_t ix=s[--sp]; if(ix<0||ix>=TORE_B_CAP) %s s[sp++]=bellek[ix]; }\n", tore_rt_hata_kodu(d));
            stk[*sp - 1].tip = okuma_tip_uygula(stk[*sp - 1].tip, d->bellek_sir_bulasti, d->bellek_veri_bulasti);
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "bellek_yaz")) {
            if (*sp < 2 || stk[*sp - 1].kind != SY_DEGER || stk[*sp - 2].kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bellek_yaz icin indeks ve deger gerekli"); return -1;
            }
            SymItem val = stk[--(*sp)];
            SymItem idx = stk[--(*sp)];
            d->kul_bellek = 1;
            if (idx.sabit_mi && idx.sabit_deger >= 0 && idx.sabit_deger < TORE_BELLEK_BOY) {
                int need = (int)idx.sabit_deger + 1;
                if (need > d->bellek_sabit_max) d->bellek_sabit_max = need;
            } else {
                d->kul_bellek_tam = 1;
            }
            taint_bellek_isaretle(d, val.tip == TIP_SIR || idx.tip == TIP_SIR, val.tip == TIP_VERI || idx.tip == TIP_VERI, 1);
            tore_sb_fmt(d->aktif, "    { int64_t vl=s[--sp], ix=s[--sp]; if(ix<0||ix>=TORE_B_CAP) %s bellek[ix]=vl; }\n", tore_rt_hata_kodu(d));
            i++; continue;
        }
        if (tore_tok_es(t, "harf_oku")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "harf_oku indeks eksik"); return -1; }
            tore_sb_fmt(d->aktif, "    { int64_t ix=s[--sp]; if(ix<0||(size_t)ix>=out->harf_boy) %s s[sp++]=(int64_t)out->harf[ix]; }\n", tore_rt_hata_kodu(d));
            stk[*sp - 1].tip = okuma_tip_uygula(stk[*sp - 1].tip, d->harf_sir_bulasti, d->harf_veri_bulasti);
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "harf_yaz")) {
            if (*sp < 2 || stk[*sp - 1].kind != SY_DEGER || stk[*sp - 2].kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "harf_yaz icin indeks ve bayt gerekli"); return -1;
            }
            SymItem ch = stk[--(*sp)];
            SymItem idx = stk[--(*sp)];
            taint_harf_isaretle(d, ch.tip == TIP_SIR || idx.tip == TIP_SIR, ch.tip == TIP_VERI || idx.tip == TIP_VERI);
            tore_sb_fmt(d->aktif,
                   "    { int64_t ch=s[--sp], ix=s[--sp]; if(ix<0||ix>=65536||ch<0||ch>255) %s if((size_t)ix>out->harf_boy) memset(out->harf+out->harf_boy,0,(size_t)ix-out->harf_boy); out->harf[ix]=(uint8_t)ch; if((size_t)ix+1u>out->harf_boy) out->harf_boy=(size_t)ix+1u; }\n",
                   tore_rt_hata_kodu(d));
            i++; continue;
        }
        if (tore_tok_es(t, "boy_oku")) {
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            tore_sb_ekle(d->aktif, "    s[sp++]=(int64_t)out->harf_boy;\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->tip = alan_taint_tip(d->harf_sir_bulasti, d->harf_veri_bulasti);
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "dilimle")) {
            if (*sp < 2 || stk[*sp - 1].kind != SY_DEGER || stk[*sp - 2].kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dilimle icin bas ve uzunluk gerekli"); return -1;
            }
            SymItem uz = stk[--(*sp)];
            SymItem bs = stk[--(*sp)];
            taint_harf_isaretle(d, uz.tip == TIP_SIR || bs.tip == TIP_SIR, uz.tip == TIP_VERI || bs.tip == TIP_VERI);
            tore_sb_fmt(d->aktif,
                   "    { int64_t l=s[--sp], b=s[--sp]; if(b<0||l<0||(size_t)b>out->harf_boy||(size_t)l>out->harf_boy-(size_t)b) %s memmove(out->harf,out->harf+(size_t)b,(size_t)l); out->harf_boy=(size_t)l; s[sp++]=l; }\n",
                   tore_rt_hata_kodu(d));
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            if (d->harf_sir_bulasti || uz.tip == TIP_SIR || bs.tip == TIP_SIR) it->tip = TIP_SIR;
            else if (d->harf_veri_bulasti || uz.tip == TIP_VERI || bs.tip == TIP_VERI) it->tip = TIP_VERI;
            else it->tip = TIP_SAYI;
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "süz")) {
            if (*sp < 3) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "süz icin 3 operand gerekli"); return -1; }
            SymItem n_it = stk[--(*sp)];
            SymItem b2 = stk[--(*sp)];
            SymItem b1 = stk[--(*sp)];
            d->kul_carp = 1;
            d->kul_bellek = 1;
            d->kul_bellek_tam = 1;
            tore_sb_fmt(d->aktif,
                   "    { int64_t n=s[--sp],b2=s[--sp],b1=s[--sp],tp=0; if(b1<0||b2<0||n<0||b1>TORE_B_CAP||b2>TORE_B_CAP||n>TORE_B_CAP-b1||n>TORE_B_CAP-b2) %s for(int64_t k=0;k<n;k++){ int64_t cp=0; if(tore_carp(bellek[b1+k],bellek[b2+k],&cp)!=0) %s if((cp>0&&tp>INT64_MAX-cp)||(cp<0&&tp<INT64_MIN-cp)) %s tp+=cp; } s[sp++]=tp; }\n",
                   tore_rt_hata_kodu(d), tore_rt_hata_kodu(d), tore_rt_hata_kodu(d));
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            if (d->bellek_sir_bulasti || b1.tip == TIP_SIR || b2.tip == TIP_SIR || n_it.tip == TIP_SIR) it->tip = TIP_SIR;
            else if (d->bellek_veri_bulasti || b1.tip == TIP_VERI || b2.tip == TIP_VERI || n_it.tip == TIP_VERI) it->tip = TIP_VERI;
            else it->tip = TIP_SAYI;
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "bayt_oku")) {
            if (!d->bayt_var) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_alan tanimlanmadan bayt_oku kullanilamaz"); return -1; }
            if (*sp < 1 || stk[*sp - 1].kind != SY_DEGER) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_oku indeks eksik"); return -1; }
            tore_sb_fmt(d->aktif,
                   "    { int64_t ix=s[--sp]; if(ix<0||(size_t)ix>=sizeof(tore_bayt)) %s s[sp++]=(int64_t)tore_bayt[ix]; }\n",
                   tore_rt_hata_kodu(d));
            stk[*sp - 1].tip = okuma_tip_uygula(stk[*sp - 1].tip, d->bayt_sir_bulasti, d->bayt_veri_bulasti);
            stk[*sp - 1].yapi_id = -1;
            stk[*sp - 1].sabit_mi = 0;
            i++; continue;
        }
        if (tore_tok_es(t, "bayt_yaz")) {
            if (!d->bayt_var) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_alan tanimlanmadan bayt_yaz kullanilamaz"); return -1; }
            if (*sp < 2 || stk[*sp - 1].kind != SY_DEGER || stk[*sp - 2].kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_yaz icin indeks ve bayt gerekli"); return -1;
            }
            SymItem vl = stk[--(*sp)];
            SymItem ix = stk[--(*sp)];
            taint_bayt_isaretle(d, vl.tip == TIP_SIR || ix.tip == TIP_SIR, vl.tip == TIP_VERI || ix.tip == TIP_VERI);
            tore_sb_fmt(d->aktif,
                   "    { int64_t vl=s[--sp], ix=s[--sp]; if(ix<0||(size_t)ix>=sizeof(tore_bayt)||vl<0||vl>255) %s tore_bayt[ix]=(uint8_t)vl; }\n",
                   tore_rt_hata_kodu(d));
            i++; continue;
        }
        if (tore_tok_es(t, "bayt_boy")) {
            if (!d->bayt_var) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "bayt_alan tanimlanmadan bayt_boy kullanilamaz"); return -1; }
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            tore_sb_ekle(d->aktif, "    s[sp++]=(int64_t)sizeof(tore_bayt);\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER; it->tip = TIP_SAYI; it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "yapı_kur")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_YAPI_AD) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yapı_kur oncesi tanimli yapi adi gerekli"); return -1;
            }
            SymItem ys = stk[--(*sp)];
            const ToreYapi *y = &d->yapilar[ys.yapi_id];
            int base = d->bellek_bump;
            if (base + (int)y->alan_say > TORE_BELLEK_BOY) {
                tore_tok_hata(d, TORE_HATA_SINIR, t, "yapi icin bellek havuzu doldu"); return -1;
            }
            for (size_t k = 0u; k < y->alan_say; k++) {
                if (y->alanlar[k].tip == TIP_SIR) {
                    if (d->bellek_sir_say >= TORE_MAX_YAPI_ORNEK) {
                        tore_tok_hata(d, TORE_HATA_SINIR, t, "yapi sir sifirlama yuvasi doldu");
                        return -1;
                    }
                    d->bellek_sir_yuva[d->bellek_sir_say++] = base + (int)k;
                }
            }
            d->kul_bellek = 1;
            d->kul_bellek_bump = 1;
            d->bellek_bump = base + (int)y->alan_say;
            tore_sb_fmt(d->aktif, "    s[sp++]=INT64_C(%d);\n", base);
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER; it->tip = TIP_SAYI; it->yapi_id = ys.yapi_id;
            i++; continue;
        }
        if (tore_tok_es(t, "alan_oku")) {
            if (*sp < 2 || stk[*sp - 1].kind != SY_ALAN_AD || stk[*sp - 2].kind != SY_DEGER || stk[*sp - 2].yapi_id < 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "alan_oku icin yapi ornegi ve alan adi gerekli"); return -1;
            }
            SymItem fl = stk[--(*sp)];
            SymItem bs = stk[--(*sp)];
            const ToreYapi *y = &d->yapilar[bs.yapi_id];
            int fidx = tore_alan_bul(y, fl.ad, strlen(fl.ad));
            if (fidx < 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yapi icinde '%s' alani yok", fl.ad); return -1;
            }
            d->kul_bellek = 1;
            tore_sb_fmt(d->aktif, "    { int64_t _bs=s[--sp]; if(_bs<0||_bs>TORE_B_CAP-1-INT64_C(%d)) %s s[sp++]=bellek[_bs+INT64_C(%d)]; }\n",
                   fidx, tore_rt_hata_kodu(d), fidx);
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            ToreTip res_tip = y->alanlar[fidx].tip;
            if (d->bellek_ham_sir_bulasti || bs.tip == TIP_SIR) res_tip = TIP_SIR;
            else if (res_tip != TIP_SIR && (d->bellek_ham_veri_bulasti || bs.tip == TIP_VERI)) res_tip = TIP_VERI;
            it->tip = res_tip;
            it->yapi_id = -1;
            i++; continue;
        }
        if (tore_tok_es(t, "alan_yaz")) {
            if (*sp < 3 || stk[*sp - 1].kind != SY_DEGER || stk[*sp - 2].kind != SY_ALAN_AD ||
                stk[*sp - 3].kind != SY_DEGER || stk[*sp - 3].yapi_id < 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "alan_yaz icin yapi, alan ve deger gerekli"); return -1;
            }
            SymItem vl = stk[--(*sp)];
            SymItem fl = stk[--(*sp)];
            SymItem bs = stk[--(*sp)];
            const ToreYapi *y = &d->yapilar[bs.yapi_id];
            int fidx = tore_alan_bul(y, fl.ad, strlen(fl.ad));
            if (fidx < 0) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "yapi icinde '%s' alani yok", fl.ad); return -1;
            }
            ToreTip ftip = y->alanlar[fidx].tip;
            if (vl.tip == TIP_SIR && ftip != TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "sır deger '%s' alanina yazilamaz", fl.ad); return -1;
            }
            if (vl.tip == TIP_VERI && ftip != TIP_VERI && ftip != TIP_SIR) {
                tore_tok_hata(d, TORE_HATA_VERI_EMIR, t, "onaysiz veri '%s' alanina yazilamaz", fl.ad); return -1;
            }
            taint_bellek_isaretle(d, vl.tip == TIP_SIR || bs.tip == TIP_SIR, vl.tip == TIP_VERI || bs.tip == TIP_VERI, 0);
            d->kul_bellek = 1;
            tore_sb_fmt(d->aktif, "    { int64_t vl=s[--sp]; int64_t _bs=s[--sp]; if(_bs<0||_bs>TORE_B_CAP-1-INT64_C(%d)) %s bellek[_bs+INT64_C(%d)]=vl; }\n",
                   fidx, tore_rt_hata_kodu(d), fidx);
            i++; continue;
        }
        if (tore_tok_es(t, "çağır")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_ISLEV_AD) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "çağır oncesi tanimli islev adi gerekli"); return -1;
            }
            SymItem fitem = stk[--(*sp)];
            const ToreIslev *fn = &d->islevler[fitem.ref_id];
            if (*sp < (int)fn->param_say) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'%s' islevi icin %u arguman gerekli", fn->ad, (unsigned)fn->param_say);
                return -1;
            }
            int any_sir = 0;
            int any_veri = 0;
            for (int k = (int)fn->param_say - 1; k >= 0; k--) {
                SymItem arg = stk[--(*sp)];
                if (arg.kind != SY_DEGER) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "islev argumani deger olmali"); return -1;
                }
                if (arg.tip == TIP_SIR) any_sir = 1;
                if (arg.tip == TIP_VERI) any_veri = 1;
                if (arg.tip == TIP_SIR && fn->param_tip[k] != TIP_SIR) {
                    tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "sır arguman yalniz 'sır' parametreye gecilebilir"); return -1;
                }
                if (arg.tip == TIP_VERI && fn->param_tip[k] != TIP_VERI && fn->param_tip[k] != TIP_SIR) {
                    tore_tok_hata(d, TORE_HATA_VERI_EMIR, t, "onaysiz veri yalniz 'veri' veya 'sır' parametreye gecilebilir"); return -1;
                }
            }
            genel_taint_ekle_aktif(d, &fn->yaz_taint);
            tore_sb_ekle(d->aktif, "    { ");
            for (int k = (int)fn->param_say - 1; k >= 0; k--) {
                tore_sb_fmt(d->aktif, "int64_t a%d=s[--sp]; ", k);
            }
            tore_sb_fmt(d->aktif, "int64_t r=tore_f%d(out,bellek", fitem.ref_id);
            for (size_t k = 0u; k < fn->param_say; k++) {
                tore_sb_fmt(d->aktif, ",a%u", (unsigned)k);
            }
            tore_sb_ekle(d->aktif, "); if(out->durum_kod) goto tore_hata_cikis; s[sp++]=r; }\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->yapi_id = -1;
            it->cagri_sonuc = 1;
            if (any_sir || fn->donus_sir || fn->donus_tip == TIP_SIR) it->tip = TIP_SIR;
            else if (any_veri || fn->donus_veri || fn->donus_tip == TIP_VERI) it->tip = TIP_VERI;
            else it->tip = fn->donus_tip;
            i++; continue;
        }
        if (tore_tok_es(t, "dış_çağır")) {
            if (*sp < 1 || stk[*sp - 1].kind != SY_DIS_AD) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dış_çağır oncesi tanimli dis islev adi gerekli"); return -1;
            }
            SymItem ditem = stk[--(*sp)];
            const ToreDis *ds = &d->disler[ditem.ref_id];
            if (*sp < (int)ds->param_say) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "'%s' dis islevi icin %u arguman gerekli", ds->ad, (unsigned)ds->param_say);
                return -1;
            }
            int arg_veri = 0;
            for (int k = (int)ds->param_say - 1; k >= 0; k--) {
                SymItem arg = stk[--(*sp)];
                if (arg.kind != SY_DEGER) {
                    tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "dis cagri argumani deger olmali"); return -1;
                }
                if (arg.tip == TIP_SIR) {
                    tore_tok_hata(d, TORE_HATA_SIR_SIZINTI, t, "maskesiz sır 'dış_çağır' ile disari verilemez"); return -1;
                }
                if (arg.tip == TIP_VERI) arg_veri = 1;
                if (ds->param_tip[k] == TIP_ONAYLI && arg.tip == TIP_VERI) {
                    tore_tok_hata(d, TORE_HATA_VERI_EMIR, t, "onaysiz veri 'onaylı' dis parametreye verilemez"); return -1;
                }
            }
            d->kul_dis[ditem.ref_id] = 1;
            tore_sb_ekle(d->aktif, "    { ");
            for (int k = (int)ds->param_say - 1; k >= 0; k--) {
                tore_sb_fmt(d->aktif, "int64_t a%d=s[--sp]; ", k);
            }
            tore_sb_fmt(d->aktif, "s[sp++]=%s(", ds->ad);
            for (size_t k = 0u; k < ds->param_say; k++) {
                if (k > 0u) tore_sb_ekle(d->aktif, ",");
                tore_sb_fmt(d->aktif, "a%u", (unsigned)k);
            }
            tore_sb_ekle(d->aktif, "); }\n");
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DEGER;
            it->tip = (arg_veri && ds->donus_tip != TIP_SIR) ? TIP_VERI : ds->donus_tip;
            it->yapi_id = -1;
            it->cagri_sonuc = 1;
            i++; continue;
        }

        /* Bağlamsal tanımlayıcılar: yapı adı, alan adı, işlev adı, dış işlev adı, değişken */
        if (i + 1u < son && tore_tok_es(&d->toklar[i + 1u], "yapı_kur")) {
            int yid = tore_yapi_bul(d, t->ptr, t->boy);
            if (yid < 0) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tanimsiz yapi adi"); return -1; }
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_YAPI_AD; it->yapi_id = yid;
            i++; continue;
        }
        if (i + 1u < son && tore_tok_es(&d->toklar[i + 1u], "çağır")) {
            int fid = tore_islev_bul(d, t->ptr, t->boy);
            if (fid < 0) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tanimsiz islev adi"); return -1; }
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_ISLEV_AD; it->ref_id = fid; it->yapi_id = -1;
            i++; continue;
        }
        if (i + 1u < son && tore_tok_es(&d->toklar[i + 1u], "dış_çağır")) {
            int did = tore_dis_bul(d, t->ptr, t->boy);
            if (did < 0) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tanimsiz dis islev adi"); return -1; }
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_DIS_AD; it->ref_id = did; it->yapi_id = -1;
            i++; continue;
        }
        if (alan_ad_olabilir_mi(d, i, son, stk, *sp)) {
            yigin_tasmaz(d, sp, t);
            if (d->hata_kod) return -1;
            SymItem *it = &stk[(*sp)++];
            memset(it, 0, sizeof(*it));
            it->kind = SY_ALAN_AD; it->yapi_id = -1;
            tore_ad_kopyala(it->ad, TORE_AD_BOY, t->ptr, t->boy);
            i++; continue;
        }

        int vix = tore_var_bul(d, t->ptr, t->boy);
        if (vix < 0) {
            char adbuf[TORE_AD_BOY];
            if (tore_ad_kopyala(adbuf, sizeof(adbuf), t->ptr, t->boy) != 0) strcpy(adbuf, "?");
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, t, "tanimsiz degisken veya islec: '%s'", adbuf);
            return -1;
        }
        yigin_tasmaz(d, sp, t);
        if (d->hata_kod) return -1;
        tore_sb_fmt(d->aktif, "    s[sp++]=v[%d];\n", vix);
        SymItem *it = &stk[(*sp)++];
        memset(it, 0, sizeof(*it));
        it->kind = SY_DEGER;
        it->tip = d->vars[vix].tip;
        it->yapi_id = d->vars[vix].yapi_id;
        it->var_slot_p1 = vix + 1;
        i++;
    }
    return 0;
}

/* ---------------- Deyim derleyicisi ---------------- */
static int deyim_derle(ToreDerleyici *d, size_t bas, size_t son) {
    if (bas >= son) return 0;
    const ToreTok *ilk = &d->toklar[bas];

    if (tore_tok_es(ilk, "bayt_alan")) return 0;

    if (tore_tok_es(ilk, "girdi")) {
        if (d->in_func || d->blok_say > 0u) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "girdi yalniz ust duzeyde tanimlanir"); return -1; }
        if (son - bas != 4u) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "girdi 'ad tip varsayilan' biciminde olmali"); return -1; }
        const ToreTok *ad = &d->toklar[bas + 1u];
        const ToreTok *tt = &d->toklar[bas + 2u];
        const ToreTok *tv = &d->toklar[bas + 3u];
        ToreTip tip = TIP_SAYI;
        if (ad->tur != TOK_ID || tore_tip_coz(tt, &tip) != 0 || tv->tur != TOK_SAYI) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "gecersiz girdi bildirimi"); return -1;
        }
        int slot = tore_var_ekle(d, ad, ad->ptr, ad->boy, tip, -1);
        if (slot < 0) return -1;
        int gi = d->girdi_say++;
        if (gi < (int)TORE_MAX_VAR) d->girdi_slot[gi] = slot;
        if (tv->sayi == INT64_MIN) tore_sb_fmt(d->aktif, "    if(!bas||bas_adet<=%du) v[%d]=INT64_MIN;\n", (unsigned)gi, slot);
        else tore_sb_fmt(d->aktif, "    if(!bas||bas_adet<=%du) v[%d]=INT64_C(%lld);\n", (unsigned)gi, slot, (long long)tv->sayi);
        return 0;
    }

    if (tore_tok_es(ilk, "yoksa") && son - bas == 1u) {
        if (d->blok_say == 0u || d->bloklar[d->blok_say - 1u].tur != BLOK_ISE) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "eslesmeyen 'yoksa'"); return -1;
        }
        ToreBlok *bl = &d->bloklar[d->blok_say - 1u];
        tore_taint_al(d, &bl->dal_then);
        tore_taint_yukle(d, &bl->giris);
        bl->tur = BLOK_YOKSA;
        tore_sb_ekle(d->aktif, "    } else {\n");
        return 0;
    }

    if (tore_tok_es(ilk, "engel") && son - bas == 1u) {
        tore_sb_ekle(d->aktif, "    { out->durum_kod=6; out->karar=-1; goto tore_hata_cikis; }\n");
        return 0;
    }

    if (tore_tok_es(ilk, "tuzak") && son - bas == 1u) {
        tore_sb_ekle(d->aktif, "    { out->durum_kod=7; out->karar=-1; goto tore_hata_cikis; }\n");
        return 0;
    }

    if (tore_tok_es(ilk, "yasa") && son - bas == 1u) {
        tore_sb_ekle(d->aktif, "    if(out->karar<0||out->durum_kod!=0) { out->durum_kod=6; out->karar=-1; goto tore_hata_cikis; }\n");
        return 0;
    }

    if (son - bas == 3u && tore_tok_es(&d->toklar[bas + 2u], "takas") &&
        d->toklar[bas].tur == TOK_ID && d->toklar[bas + 1u].tur == TOK_ID) {
        int va = tore_var_bul(d, d->toklar[bas].ptr, d->toklar[bas].boy);
        int vb = tore_var_bul(d, d->toklar[bas + 1u].ptr, d->toklar[bas + 1u].boy);
        if (va < 0 || vb < 0) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "takas icin tanimli iki degisken gerekli"); return -1;
        }
        tore_sb_fmt(d->aktif, "    { int64_t _tk=v[%d]; v[%d]=v[%d]; v[%d]=_tk; }\n", va, va, vb, vb);
        ToreTip tt = d->vars[va].tip;
        int ty = d->vars[va].yapi_id;
        d->vars[va].tip = d->vars[vb].tip;
        d->vars[va].yapi_id = d->vars[vb].yapi_id;
        d->vars[vb].tip = tt;
        d->vars[vb].yapi_id = ty;
        if (d->vars[va].tip == TIP_SIR || d->vars[vb].tip == TIP_SIR) {
            d->vars[va].sir_kullandi = 1;
            d->vars[vb].sir_kullandi = 1;
            d->slot_sir_kullandi[va] = 1u;
            d->slot_sir_kullandi[vb] = 1u;
        }
        return 0;
    }

    if (son - bas == 2u && tore_tok_es(&d->toklar[bas + 1u], "sıfırla") && ilk->tur == TOK_ID) {
        int vix = tore_var_bul(d, ilk->ptr, ilk->boy);
        if (vix < 0) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "sıfırla icin tanimli degisken gerekli"); return -1;
        }
        tore_sb_fmt(d->aktif, "    { volatile int64_t *vp=&v[%d]; *vp=0; }\n", vix);
        d->vars[vix].tip = TIP_SAYI;
        d->vars[vix].yapi_id = -1;
        return 0;
    }

    if (son - bas == 2u && tore_tok_es(&d->toklar[bas + 1u], "tut") && ilk->tur == TOK_ID) {
        int vix = tore_var_bul(d, ilk->ptr, ilk->boy);
        if (vix < 0) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "tut icin tanimli degisken gerekli"); return -1;
        }
        if (!d->cur_kul_tut) { tore_tok_hata(d, TORE_HATA_SINIR, ilk, "tut tamponu baslatilmadi"); return -1; }
        d->tut_var[vix] = 1u;
        if (d->vars[vix].tip == TIP_SIR) {
            d->tut_sir_bulasti = 1;
            d->tut_sir_var[vix] = 1u;
        } else if (d->vars[vix].tip == TIP_VERI) {
            d->tut_veri_bulasti = 1;
            d->tut_veri_var[vix] = 1u;
        }
        tore_sb_fmt(d->aktif, "    { if(tut_sp>=%uu) %s tut_slot[tut_sp]=%d; tut_val[tut_sp]=v[%d]; tut_sp++; }\n",
               (unsigned)TORE_TUT_MAX, tore_rt_hata_kodu(d), vix, vix);
        return 0;
    }

    if (tore_tok_es(ilk, "geri") && son - bas == 1u) {
        if (!d->cur_kul_tut) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "geri oncesi tut kullanilmali"); return -1; }
        tore_sb_fmt(d->aktif, "    { if(tut_sp==0u) %s tut_sp--; if(tut_slot[tut_sp]>=0) v[tut_slot[tut_sp]]=tut_val[tut_sp]; }\n",
               tore_rt_hata_kodu(d));
        for (size_t k = 0u; k < d->var_say; k++) {
            if (!d->vars[k].var) continue;
            if (d->tut_var[k]) d->vars[k].yapi_id = -1;
            if (d->tut_sir_var[k]) {
                d->vars[k].tip = TIP_SIR;
                d->vars[k].sir_kullandi = 1;
                d->slot_sir_kullandi[k] = 1u;
            } else if (d->tut_veri_var[k] && d->vars[k].tip != TIP_SIR) {
                d->vars[k].tip = TIP_VERI;
            }
        }
        return 0;
    }

    if (tore_tok_es(&d->toklar[son - 1u], "atla")) {
        int hedef = -1;
        for (int bi = (int)d->blok_say - 1; bi >= 0; bi--) {
            if (d->bloklar[bi].tur == BLOK_YINELE || d->bloklar[bi].tur == BLOK_IKEN) {
                hedef = bi;
                break;
            }
        }
        if (hedef < 0) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[son - 1u], "atla yalniz dongu icinde kullanilir");
            return -1;
        }
        if (son - bas > 1u) {
            SymItem stk[TORE_MAX_IFADE_YIG];
            int sp = 0;
            if (ifade_derle(d, bas, son - 1u, stk, &sp) != 0) return -1;
            if (sp != 1 || stk[0].kind != SY_DEGER) {
                tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "atla kosulu tek deger uretmeli");
                return -1;
            }
            tore_sb_ekle(d->aktif, "    if(s[--sp]!=0) continue;\n");
        } else {
            tore_sb_ekle(d->aktif, "    continue;\n");
        }
        ToreTaintSnap simdi;
        tore_taint_al(d, &simdi);
        if (!d->bloklar[hedef].atla_goruldu) {
            d->bloklar[hedef].atla_goruldu = 1;
            d->bloklar[hedef].atla_taint = simdi;
        } else {
            tore_taint_birles_snap(&d->bloklar[hedef].atla_taint, &d->bloklar[hedef].atla_taint, &simdi);
        }
        return 0;
    }

    if (tore_tok_es(ilk, "dur") && son - bas == 1u) {
        int hedef = -1;
        for (int bi = (int)d->blok_say - 1; bi >= 0; bi--) {
            if (d->bloklar[bi].tur == BLOK_YINELE || d->bloklar[bi].tur == BLOK_IKEN) {
                hedef = bi;
                break;
            }
        }
        if (hedef < 0) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "dur yalniz dongu icinde kullanilir");
            return -1;
        }
        ToreTaintSnap simdi;
        tore_taint_al(d, &simdi);
        if (!d->bloklar[hedef].dur_goruldu) {
            d->bloklar[hedef].dur_goruldu = 1;
            d->bloklar[hedef].dur_taint = simdi;
        } else {
            tore_taint_birles_snap(&d->bloklar[hedef].dur_taint, &d->bloklar[hedef].dur_taint, &simdi);
        }
        tore_sb_ekle(d->aktif, "    break;\n");
        return 0;
    }

    if (tore_tok_es(ilk, "bitir") && son - bas == 1u) {
        if (d->blok_say == 0u) return 1; /* Kapsam kapanışı */
        ToreBlok bl = d->bloklar[--d->blok_say];
        ToreTaintSnap cikis;
        tore_taint_al(d, &cikis);
        if (bl.tur == BLOK_ISE) {
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (cikis.vars[k].sir_kullandi) d->slot_sir_kullandi[k] = 1u;
            }
            tore_taint_birles(d, &bl.giris, &cikis);
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (!bl.giris.vars[k].var) {
                    d->vars[k].var = 0;
                    d->vars[k].yapi_id = -1;
                    d->vars[k].tip = TIP_SAYI;
                    d->vars[k].sir_kullandi = 0;
                }
            }
            tore_sb_ekle(d->aktif, "    }\n");
        } else if (bl.tur == BLOK_YOKSA) {
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (cikis.vars[k].sir_kullandi || bl.dal_then.vars[k].sir_kullandi) d->slot_sir_kullandi[k] = 1u;
            }
            tore_taint_birles(d, &bl.dal_then, &cikis);
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (bl.giris.vars[k].var) continue;
                d->vars[k].var = 0;
                d->vars[k].yapi_id = -1;
                d->vars[k].tip = TIP_SAYI;
                d->vars[k].sir_kullandi = 0;
            }
            for (size_t t = 0u; t < TORE_MAX_VAR; t++) {
                if (bl.giris.vars[t].var || !bl.dal_then.vars[t].var) continue;
                for (size_t e = 0u; e < TORE_MAX_VAR; e++) {
                    if (bl.giris.vars[e].var || !cikis.vars[e].var) continue;
                    if (strcmp(bl.dal_then.vars[t].ad, cikis.vars[e].ad) == 0) {
                        if (e != t) {
                            tore_sb_fmt(d->aktif, "    v[%u]=v[%u];\n", (unsigned)t, (unsigned)e);
                        }
                        d->vars[t] = bl.dal_then.vars[t];
                        d->vars[t].tip = tore_tip_birles(bl.dal_then.vars[t].tip, cikis.vars[e].tip);
                        d->vars[t].sir_kullandi = (bl.dal_then.vars[t].sir_kullandi || cikis.vars[e].sir_kullandi);
                        if (d->vars[t].sir_kullandi) {
                            d->slot_sir_kullandi[t] = 1u;
                            d->slot_sir_kullandi[e] = 1u;
                        }
                        if (bl.dal_then.vars[t].yapi_id != cikis.vars[e].yapi_id) {
                            d->vars[t].yapi_id = -1;
                        }
                        d->tut_var[t] = (uint8_t)(d->tut_var[t] || cikis.tut_var[e]);
                        d->tut_sir_var[t] = (uint8_t)(d->tut_sir_var[t] || cikis.tut_sir_var[e]);
                        d->tut_veri_var[t] = (uint8_t)(d->tut_veri_var[t] || cikis.tut_veri_var[e]);
                        break;
                    }
                }
            }
            tore_sb_ekle(d->aktif, "    }\n");
        } else if (bl.tur == BLOK_YINELE || bl.tur == BLOK_IKEN) {
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (cikis.vars[k].sir_kullandi) d->slot_sir_kullandi[k] = 1u;
            }
            ToreTaintSnap geri_kenar = cikis;
            if (bl.atla_goruldu) tore_taint_birles_snap(&geri_kenar, &geri_kenar, &bl.atla_taint);
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (!bl.giris.vars[k].var) {
                    geri_kenar.vars[k].var = 0;
                    geri_kenar.vars[k].yapi_id = -1;
                    geri_kenar.vars[k].tip = TIP_SAYI;
                    geri_kenar.vars[k].sir_kullandi = 0;
                }
            }
            ToreDonguKayit *dk = dongu_kayit_al(d, bl.dongu_tok_idx);
            if (!dk) return -1;
            ToreTaintSnap onceki = dk->dolu ? dk->snap : bl.giris;
            ToreTaintSnap yeni_giris;
            tore_taint_birles_snap(&yeni_giris, &onceki, &geri_kenar);
            if (dongu_snap_farkli_mi(&onceki, &yeni_giris)) {
                d->tekrar_degisti = 1;
            }
            dk->snap = yeni_giris;
            dk->dolu = 1;
            ToreTaintSnap birl;
            tore_taint_birles_snap(&birl, &bl.giris, &cikis);
            if (bl.dur_goruldu) tore_taint_birles_snap(&birl, &birl, &bl.dur_taint);
            if (bl.atla_goruldu) tore_taint_birles_snap(&birl, &birl, &bl.atla_taint);
            tore_taint_yukle(d, &birl);
            for (size_t k = 0u; k < TORE_MAX_VAR; k++) {
                if (!bl.giris.vars[k].var) {
                    d->vars[k].var = 0;
                    d->vars[k].yapi_id = -1;
                    d->vars[k].tip = TIP_SAYI;
                    d->vars[k].sir_kullandi = 0;
                }
            }
            tore_sb_ekle(d->aktif, (bl.tur == BLOK_IKEN) ? "    } }\n" : "    }\n");
        }
        return 0;
    }

    if (son - bas >= 2u && tore_tok_es(&d->toklar[son - 1u], "iken")) {
        if (d->blok_say >= TORE_MAX_BLOK) { tore_tok_hata(d, TORE_HATA_SINIR, ilk, "blok derinligi asildi"); return -1; }
        ToreDonguKayit *dk = dongu_kayit_al(d, bas);
        if (!dk) return -1;
        if (dk->dolu) dongu_giris_uygula(d, &dk->snap);
        ToreBlok *bl = &d->bloklar[d->blok_say++];
        memset(bl, 0, sizeof(*bl));
        bl->tur = BLOK_IKEN;
        bl->dongu_tok_idx = bas;
        tore_sb_ekle(d->aktif, "    { uint64_t _ik=0u; while(1) {\n");
        SymItem stk[TORE_MAX_IFADE_YIG];
        int sp = 0;
        if (ifade_derle(d, bas, son - 1u, stk, &sp) != 0) return -1;
        if (sp != 1 || stk[0].kind != SY_DEGER) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "iken kosulu tek deger uretmeli"); return -1;
        }
        tore_taint_al(d, &bl->giris);
        tore_sb_fmt(d->aktif, "    if(s[--sp]==0) break;\n    if(++_ik>%lluULL) %s\n",
               (unsigned long long)TORE_IKEN_MAX_ADIM, tore_rt_hata_kodu(d));
        return 0;
    }

    if (son - bas >= 2u && tore_tok_es(&d->toklar[son - 1u], "ise")) {
        if (d->blok_say >= TORE_MAX_BLOK) { tore_tok_hata(d, TORE_HATA_SINIR, ilk, "blok derinligi asildi"); return -1; }
        SymItem stk[TORE_MAX_IFADE_YIG];
        int sp = 0;
        if (ifade_derle(d, bas, son - 1u, stk, &sp) != 0) return -1;
        if (sp != 1 || stk[0].kind != SY_DEGER) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "ise kosulu tek deger uretmeli"); return -1;
        }
        ToreBlok *bl = &d->bloklar[d->blok_say++];
        memset(bl, 0, sizeof(*bl));
        bl->tur = BLOK_ISE;
        tore_taint_al(d, &bl->giris);
        tore_sb_ekle(d->aktif, "    if(s[--sp]!=0) {\n");
        return 0;
    }

    if (son - bas == 2u && tore_tok_es(&d->toklar[son - 1u], "yinele") && ilk->tur == TOK_ID) {
        if (d->blok_say >= TORE_MAX_BLOK) { tore_tok_hata(d, TORE_HATA_SINIR, ilk, "blok derinligi asildi"); return -1; }
        int vix = tore_var_bul(d, ilk->ptr, ilk->boy);
        if (vix < 0) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "yinele sayac degiskeni tanimsiz"); return -1; }
        ToreDonguKayit *dk = dongu_kayit_al(d, bas);
        if (!dk) return -1;
        if (dk->dolu) dongu_giris_uygula(d, &dk->snap);
        ToreBlok *bl = &d->bloklar[d->blok_say++];
        memset(bl, 0, sizeof(*bl));
        bl->tur = BLOK_YINELE;
        bl->dongu_tok_idx = bas;
        bl->yinele_slot = vix;
        tore_taint_al(d, &bl->giris);
        tore_sb_fmt(d->aktif, "    if(v[%d]>INT64_C(%lld)) %s\n    while(v[%d]>0){ v[%d]--;\n",
                    vix, (long long)TORE_YINELE_MAX_ADIM, tore_rt_hata_kodu(d), vix, vix);
        return 0;
    }

    if (tore_tok_es(&d->toklar[son - 1u], "dön")) {
        if (!d->in_func) { tore_tok_hata(d, TORE_HATA_SOZDIZIM, &d->toklar[son - 1u], "dön yalniz islev icinde kullanilir"); return -1; }
        SymItem stk[TORE_MAX_IFADE_YIG];
        int sp = 0;
        if (ifade_derle(d, bas, son - 1u, stk, &sp) != 0) return -1;
        if (sp != 1 || stk[0].kind != SY_DEGER) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "dön tek deger uretmeli"); return -1;
        }
        if (stk[0].tip == TIP_SIR && !d->islevler[d->cur_func_id].donus_sir) {
            d->islevler[d->cur_func_id].donus_sir = 1;
            d->tekrar_degisti = 1;
        }
        if (stk[0].tip == TIP_VERI && !d->islevler[d->cur_func_id].donus_veri) {
            d->islevler[d->cur_func_id].donus_veri = 1;
            d->tekrar_degisti = 1;
        }
        tore_sb_ekle(d->aktif, "    { int64_t _r=s[--sp];\n");
        sir_yerel_sifirla_yaz(d);
        tore_sb_ekle(d->aktif, "    return _r; }\n");
        return 0;
    }

    /* Atama: <ifade> -> <degisken> */
    if (son - bas >= 3u && d->toklar[son - 2u].tur == TOK_OK && d->toklar[son - 1u].tur == TOK_ID) {
        SymItem stk[TORE_MAX_IFADE_YIG];
        int sp = 0;
        if (ifade_derle(d, bas, son - 2u, stk, &sp) != 0) return -1;
        if (sp != 1 || stk[0].kind != SY_DEGER) {
            tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "atama sol tarafi tek deger uretmeli"); return -1;
        }
        const ToreTok *hedef = &d->toklar[son - 1u];
        int vix = tore_var_ekle(d, hedef, hedef->ptr, hedef->boy, stk[0].tip, stk[0].yapi_id);
        if (vix < 0) return -1;
        tore_sb_fmt(d->aktif, "    v[%d]=s[--sp];\n", vix);
        return 0;
    }

    /* Düz ifade deyimi (gönder, emir, harf_yaz, bellek_yaz, bayt_yaz, alan_yaz, durum_geç, çağır, dış_çağır) */
    SymItem stk[TORE_MAX_IFADE_YIG];
    int sp = 0;
    if (ifade_derle(d, bas, son, stk, &sp) != 0) return -1;
    if (sp == 1 && stk[0].kind == SY_DEGER && stk[0].cagri_sonuc) {
        tore_sb_ekle(d->aktif, "    sp--;\n");
        return 0;
    }
    if (sp != 0) {
        tore_tok_hata(d, TORE_HATA_SOZDIZIM, ilk, "ifadede kullanilmayan deger kaldi");
        return -1;
    }
    return 0;
}

/* ---------------- 2. Geçiş: işlevleri ve ana gövdeyi derle ---------------- */
static void gecis2_gecis_sifirla(ToreDerleyici *d) {
    d->ana_kod.boy = 0u;
    d->ana_kod.hata = 0;
    if (d->ana_kod.veri) d->ana_kod.veri[0] = '\0';
    d->islev_kod.boy = 0u;
    d->islev_kod.hata = 0;
    if (d->islev_kod.veri) d->islev_kod.veri[0] = '\0';
    d->aktif = NULL;
    d->pos = 0u;
    d->in_func = 0;
    d->cur_func_id = -1;
    d->cur_kul_tut = 0;
    d->cur_kul_yigin = 0;
    d->girdi_say = 0;
    d->var_say = 0u;
    memset(d->vars, 0, sizeof(d->vars));
    d->blok_say = 0u;
    memset(d->bloklar, 0, sizeof(d->bloklar));
    d->bellek_bump = d->bellek_bump_ilk;
    d->bellek_sir_say = 0u;
    d->bellek_sabit_max = 0;
    d->kul_bellek = 0;
    d->kul_bellek_tam = 0;
    d->kul_bellek_bump = 0;
    d->kul_ekle = 0;
    d->kul_eksilt = 0;
    d->kul_carp = 0;
    d->kul_bol = 0;
    d->kul_kalan = 0;
    d->kul_dizi_kiyas = 0;
    d->kul_tablo_bak = 0;
    d->kul_ozetle = 0;
    d->kul_trit5_kodla = 0;
    d->kul_trit5_coz = 0;
    d->kul_trit5_tart = 0;
    d->kul_girdi_oku = 0;
    memset(d->kul_dis, 0, sizeof(d->kul_dis));
    d->bayt_sir_bulasti = 0;
    d->bayt_veri_bulasti = 0;
    d->bellek_sir_bulasti = 0;
    d->bellek_veri_bulasti = 0;
    d->bellek_ham_sir_bulasti = 0;
    d->bellek_ham_veri_bulasti = 0;
    d->harf_sir_bulasti = 0;
    d->harf_veri_bulasti = 0;
    d->durum_veri_bulasti = 0;
    d->yigin_sir_bulasti = 0;
    d->yigin_veri_bulasti = 0;
    d->tut_sir_bulasti = 0;
    d->tut_veri_bulasti = 0;
    memset(d->tut_sir_var, 0, sizeof(d->tut_sir_var));
    memset(d->tut_veri_var, 0, sizeof(d->tut_veri_var));
    memset(d->tut_var, 0, sizeof(d->tut_var));
    memset(d->slot_sir_kullandi, 0, sizeof(d->slot_sir_kullandi));
    memset(d->girdi_slot, 0, sizeof(d->girdi_slot));
    d->ifade_derinlik = 0;
    memset(&d->fn_yaz_taint, 0, sizeof(d->fn_yaz_taint));
    d->tekrar_degisti = 0;
}

static int gecis2_derle_tek(ToreDerleyici *d) {
    /* İşlevleri derle */
    for (size_t fi = 0u; fi < d->islev_say; fi++) {
        ToreIslev *fn = &d->islevler[fi];
        d->in_func = 1;
        d->cur_func_id = (int)fi;
        d->var_say = 0u;
        d->blok_say = 0u;
        genel_taint_tohumla(d, &d->genel_taint);
        memset(&d->fn_yaz_taint, 0, sizeof(d->fn_yaz_taint));
        d->yigin_sir_bulasti = 0;
        d->yigin_veri_bulasti = 0;
        d->tut_sir_bulasti = 0;
        d->tut_veri_bulasti = 0;
        memset(d->tut_sir_var, 0, sizeof(d->tut_sir_var));
        memset(d->tut_veri_var, 0, sizeof(d->tut_veri_var));
        memset(d->tut_var, 0, sizeof(d->tut_var));
        memset(d->slot_sir_kullandi, 0, sizeof(d->slot_sir_kullandi));
        d->cur_kul_tut = kapsamda_komut_var(d, fn->bas_tok, fn->son_tok, "tut", "geri");
        d->cur_kul_yigin = kapsamda_komut_var(d, fn->bas_tok, fn->son_tok, "yığına_koy", "yığından_al");
        memset(d->vars, 0, sizeof(d->vars));
        StrBuf fn_govde;
        tore_sb_init(&fn_govde);
        d->aktif = &fn_govde;

        for (size_t p = 0u; p < fn->param_say; p++) {
            ToreTok sahte;
            memset(&sahte, 0, sizeof(sahte));
            sahte.satir = 1u; sahte.sutun = 1u;
            int vix = tore_var_ekle(d, &sahte, fn->param_ad[p], strlen(fn->param_ad[p]), fn->param_tip[p], -1);
            if (vix < 0) { tore_sb_free(&fn_govde); return -1; }
            tore_sb_fmt(d->aktif, "    v[%d]=p%u;\n", vix, (unsigned)p);
        }

        size_t p = fn->bas_tok;
        while (p < fn->son_tok) {
            while (p < fn->son_tok && d->toklar[p].tur == TOK_NL) p++;
            if (p >= fn->son_tok) break;
            size_t es = (size_t)satir_sonu_indeks(d, p);
            if (es > fn->son_tok) es = fn->son_tok;
            int rc = deyim_derle(d, p, es);
            if (rc < 0) { tore_sb_free(&fn_govde); return -1; }
            p = es + 1u;
        }
        if (d->blok_say != 0u) {
            tore_sb_free(&fn_govde);
            tore_hata_kur(d, TORE_HATA_SOZDIZIM, d->toklar[fn->son_tok].satir, 1u, "islev icinde kapanmamis blok");
            return -1;
        }
        if (genel_taint_birles(&fn->yaz_taint, &d->fn_yaz_taint)) d->tekrar_degisti = 1;
        if (genel_taint_birles(&d->genel_taint, &d->fn_yaz_taint)) d->tekrar_degisti = 1;
        tore_sb_ekle(d->aktif, "    if (out->durum_kod != 0) goto tore_hata_cikis;\n");
        sir_yerel_sifirla_yaz(d);
        tore_sb_ekle(d->aktif, "    return 0;\ntore_hata_cikis:\n");
        sir_yerel_sifirla_yaz(d);
        tore_sb_ekle(d->aktif, "    return 0;\n}\n\n");
        if (fn_govde.hata) d->islev_kod.hata = 1;

        size_t fvn = (d->var_say > 0u) ? d->var_say : 1u;
        d->aktif = &d->islev_kod;
        tore_sb_fmt(d->aktif, "static int64_t tore_f%u(ToreProgSonuc *out, int64_t *bellek", (unsigned)fi);
        for (size_t pp = 0u; pp < fn->param_say; pp++) {
            tore_sb_fmt(d->aktif, ", int64_t p%u", (unsigned)pp);
        }
        tore_sb_ekle(d->aktif, ") {\n");
        tore_sb_fmt(d->aktif, "    int64_t v[%u]; memset(v,0,sizeof(v));\n", (unsigned)fvn);
        tore_sb_ekle(d->aktif, "    int64_t s[64]; int sp=0;\n");
        if (d->cur_kul_yigin) {
            tore_sb_fmt(d->aktif, "    int64_t yigin[%u]; size_t ysp=0u; (void)yigin; (void)ysp;\n", (unsigned)TORE_YIGIN_BOY);
        }
        if (d->cur_kul_tut) {
            tore_sb_fmt(d->aktif, "    int64_t tut_val[%u]; int tut_slot[%u]; size_t tut_sp=0u; (void)tut_val; (void)tut_slot; (void)tut_sp;\n",
                   (unsigned)TORE_TUT_MAX, (unsigned)TORE_TUT_MAX);
        }
        tore_sb_ekle(d->aktif, "    (void)v; (void)s; (void)sp; (void)out; (void)bellek;\n");
        if (fn_govde.boy > 0u) tore_sb_ekle_n(d->aktif, fn_govde.veri, fn_govde.boy);
        tore_sb_free(&fn_govde);
    }

    /* Ana program gövdesini derle */
    d->in_func = 0;
    d->cur_func_id = -1;
    d->var_say = 0u;
    d->blok_say = 0u;
    d->girdi_say = 0;
    d->bayt_sir_bulasti = 0;
    d->bayt_veri_bulasti = 0;
    d->bellek_sir_bulasti = 0;
    d->bellek_veri_bulasti = 0;
    d->bellek_ham_sir_bulasti = 0;
    d->bellek_ham_veri_bulasti = 0;
    d->harf_sir_bulasti = 0;
    d->harf_veri_bulasti = 0;
    d->durum_veri_bulasti = 0;
    d->yigin_sir_bulasti = 0;
    d->yigin_veri_bulasti = 0;
    d->tut_sir_bulasti = 0;
    d->tut_veri_bulasti = 0;
    memset(d->tut_sir_var, 0, sizeof(d->tut_sir_var));
    memset(d->tut_veri_var, 0, sizeof(d->tut_veri_var));
    memset(d->tut_var, 0, sizeof(d->tut_var));
    memset(d->slot_sir_kullandi, 0, sizeof(d->slot_sir_kullandi));
    memset(d->girdi_slot, 0, sizeof(d->girdi_slot));
    d->cur_kul_tut = ana_govde_komut_var(d, "tut", "geri");
    d->cur_kul_yigin = ana_govde_komut_var(d, "yığına_koy", "yığından_al");
    memset(d->vars, 0, sizeof(d->vars));
    d->harf_veri_bulasti = 1; /* Dis 'gh' tamponu varsayilan guvenilmez veridir */
    d->aktif = &d->ana_kod;

    d->pos = 0u;
    tore_nl_atla(d);
    if (tore_tok_es(&d->toklar[d->pos], "töre")) d->pos++;
    if (d->toklar[d->pos].tur == TOK_SAYI) d->pos++;
    tore_nl_atla(d);

    while (d->pos < d->tok_say && d->toklar[d->pos].tur != TOK_EOF) {
        tore_nl_atla(d);
        ToreTok *t = &d->toklar[d->pos];
        if (t->tur == TOK_EOF) break;

        if (d->blok_say == 0u && tore_tok_es(t, "yapı")) {
            while (d->pos < d->tok_say && !tore_tok_es(&d->toklar[d->pos], "bitir")) d->pos++;
            if (d->pos < d->tok_say) d->pos++;
            continue;
        }
        if (d->blok_say == 0u && tore_tok_es(t, "dış")) {
            d->pos = (size_t)satir_sonu_indeks(d, d->pos);
            continue;
        }
        if (d->blok_say == 0u && tore_tok_es(t, "işlev")) {
            int fd = 1;
            d->pos++;
            while (d->pos < d->tok_say && fd > 0) {
                if (tore_tok_es(&d->toklar[d->pos], "ise") || tore_tok_es(&d->toklar[d->pos], "yinele") || tore_tok_es(&d->toklar[d->pos], "iken")) fd++;
                else if (tore_tok_es(&d->toklar[d->pos], "bitir")) fd--;
                d->pos++;
            }
            continue;
        }

        size_t es = (size_t)satir_sonu_indeks(d, d->pos);
        int rc = deyim_derle(d, d->pos, es);
        if (rc < 0) return -1;
        if (rc == 1) break; /* Program kapanış 'bitir' */
        d->pos = es + 1u;
    }
    if (d->blok_say != 0u) {
        tore_hata_kur(d, TORE_HATA_SOZDIZIM, 1u, 1u, "program icinde kapanmamis blok");
        return -1;
    }
    ToreGenelTaint ana_gt;
    aktif_genel_taint_al(d, &ana_gt);
    if (genel_taint_birles(&d->genel_taint, &ana_gt) && d->islev_say > 0u) d->tekrar_degisti = 1;
    return 0;
}

static int gecis2_derle(ToreDerleyici *d) {
    for (unsigned gecis = 0u; gecis < TORE_MAX_TAINT_GECIS; gecis++) {
        gecis2_gecis_sifirla(d);
        if (gecis2_derle_tek(d) != 0) return -1;
        if (!d->tekrar_degisti) return 0;
    }
    tore_hata_kur(d, TORE_HATA_SINIR, 1u, 1u, "etiket sabit noktasi tekrar sinirini asti");
    return -1;
}

static void c99_birlestir(ToreDerleyici *d, StrBuf *cikti) {
    int bellek_etkin = 0;
    if (d->kul_bellek) {
        if (d->kul_bellek_tam) {
            bellek_etkin = TORE_BELLEK_BOY;
        } else {
            int b_need = d->bellek_sabit_max;
            if (d->kul_bellek_bump && d->bellek_bump > b_need) b_need = d->bellek_bump;
            if (b_need < 1) b_need = 1;
            if (b_need > TORE_BELLEK_BOY) b_need = TORE_BELLEK_BOY;
            bellek_etkin = b_need;
        }
    }
    size_t main_vn = (d->var_say > 0u) ? d->var_say : 1u;

    tore_sb_fmt(cikti,
        "/* töre v0.2 deterministik ISO C99 ciktisi */\n"
        "#include <limits.h>\n"
        "#include <stddef.h>\n"
        "#include <stdint.h>\n"
        "#include <string.h>\n\n"
        "enum { TORE_B_CAP = %d };\n\n"
        "typedef struct {\n"
        "    int64_t koltuk[128];\n"
        "    int64_t gonder[256];\n"
        "    size_t gonder_adet;\n"
        "    int64_t emir[256];\n"
        "    size_t emir_adet;\n"
        "    uint8_t harf[65536];\n"
        "    size_t harf_boy;\n"
        "    int64_t durum_no;\n"
        "    int8_t karar;\n"
        "    int durum_kod;\n"
        "} ToreProgSonuc;\n\n",
        bellek_etkin > 0 ? bellek_etkin : 1);

    if (d->kul_ekle) {
        tore_sb_ekle(cikti,
            "static int tore_ekle(int64_t a, int64_t b, int64_t *o) {\n"
            "    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) return -1;\n"
            "    *o = a + b; return 0;\n}\n\n");
    }
    if (d->kul_eksilt) {
        tore_sb_ekle(cikti,
            "static int tore_eksilt(int64_t a, int64_t b, int64_t *o) {\n"
            "    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) return -1;\n"
            "    *o = a - b; return 0;\n}\n\n");
    }
    if (d->kul_carp) {
        tore_sb_ekle(cikti,
            "static int tore_carp(int64_t a, int64_t b, int64_t *o) {\n"
            "    if (a == 0 || b == 0) { *o = 0; return 0; }\n"
            "    if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN)) return -1;\n"
            "    if (a > 0) { if (b > 0) { if (a > INT64_MAX / b) return -1; } else { if (b < INT64_MIN / a) return -1; } }\n"
            "    else { if (b > 0) { if (a < INT64_MIN / b) return -1; } else { if (a < INT64_MAX / b) return -1; } }\n"
            "    *o = a * b; return 0;\n}\n\n");
    }
    if (d->kul_bol) {
        tore_sb_ekle(cikti,
            "static int tore_bol(int64_t a, int64_t b, int64_t *o) {\n"
            "    if (b == 0 || (a == INT64_MIN && b == -1)) return -1;\n"
            "    *o = a / b; return 0;\n}\n\n");
    }
    if (d->kul_kalan) {
        tore_sb_ekle(cikti,
            "static int tore_kalan(int64_t a, int64_t b, int64_t *o) {\n"
            "    if (b == 0 || (a == INT64_MIN && b == -1)) return -1;\n"
            "    *o = a % b; return 0;\n}\n\n");
    }
    if (d->kul_dizi_kiyas) {
        tore_sb_ekle(cikti,
            "static int tore_dizi_kiyas(const int64_t *bellek, int64_t b1, int64_t b2, int64_t n, int64_t *o) {\n"
            "    if (b1 < 0 || b2 < 0 || n < 0 || b1 > TORE_B_CAP || b2 > TORE_B_CAP || n > TORE_B_CAP - b1 || n > TORE_B_CAP - b2) return -1;\n"
            "    volatile uint64_t fark = 0u;\n"
            "    for (int64_t k = 0; k < n; k++) fark |= (uint64_t)(bellek[b1 + k] ^ bellek[b2 + k]);\n"
            "    *o = (fark == 0u) ? 1 : 0;\n"
            "    return 0;\n}\n\n");
    }
    if (d->kul_tablo_bak) {
        tore_sb_ekle(cikti, "static const uint8_t TORE_ASCII_KUCUK[256] = {\n");
        for (int ci = 0; ci < 256; ci++) {
            int val = (ci >= 'A' && ci <= 'Z') ? (ci + ('a' - 'A')) : ci;
            if (ci % 16 == 0) tore_sb_ekle(cikti, "    ");
            tore_sb_fmt(cikti, "%u%s", (unsigned)val, (ci == 255) ? "" : ",");
            if (ci % 16 == 15) tore_sb_ekle(cikti, "\n");
        }
        tore_sb_ekle(cikti, "};\n\n");
    }
    if (d->kul_trit5_kodla) {
        tore_sb_ekle(cikti,
            "static int tore_trit5_kodla(const int64_t *bellek, int64_t base, int64_t *o) {\n"
            "    if (base < 0 || base > TORE_B_CAP - 5) return -1;\n"
            "    int64_t acc = 0;\n"
            "    for (int k = 0; k < 5; k++) {\n"
            "        int64_t t = bellek[base + k];\n"
            "        if (t < -1 || t > 1) return -1;\n"
            "        acc = acc * 3 + (t + 1);\n"
            "    }\n"
            "    *o = acc;\n"
            "    return 0;\n}\n\n");
    }
    if (d->kul_trit5_coz) {
        tore_sb_ekle(cikti,
            "static int tore_trit5_coz(int64_t bayt, int64_t slot, int64_t *o) {\n"
            "    static const int64_t p3[5] = { 81, 27, 9, 3, 1 };\n"
            "    if (bayt < 0 || bayt >= 243 || slot < 0 || slot >= 5) return -1;\n"
            "    *o = ((bayt / p3[slot]) % 3) - 1;\n"
            "    return 0;\n}\n\n");
    }
    if (d->kul_trit5_tart) {
        tore_sb_ekle(cikti,
            "static int64_t tore_trit5_tart(int64_t bayt) {\n"
            "    if (bayt < 0 || bayt >= 243) return -1;\n"
            "    int64_t v = bayt, top = 0;\n"
            "    for (int k = 0; k < 5; k++) { top += (v % 3) - 1; v /= 3; }\n"
            "    return (top < 0) ? -1 : ((top > 0) ? 1 : 0);\n}\n\n");
    }
    if (d->kul_ozetle) {
        tore_sb_ekle(cikti,
            "static uint32_t tore_rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32u - n)); }\n"
            "typedef struct { uint32_t h[8]; uint8_t buf[64]; size_t buf_len; uint64_t total_bits; } ToreShaCtx;\n"
            "static const uint32_t TORE_SHA_K[64] = {\n"
            "    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,\n"
            "    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,\n"
            "    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,\n"
            "    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,\n"
            "    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,\n"
            "    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,\n"
            "    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,\n"
            "    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u\n"
            "};\n"
            "static void tore_sha_blok(ToreShaCtx *ctx, const uint8_t blok[64]) {\n"
            "    uint32_t w[64];\n"
            "    for (size_t i = 0u; i < 16u; i++)\n"
            "        w[i] = ((uint32_t)blok[i*4u]<<24)|((uint32_t)blok[i*4u+1u]<<16)|((uint32_t)blok[i*4u+2u]<<8)|((uint32_t)blok[i*4u+3u]);\n"
            "    for (size_t i = 16u; i < 64u; i++) {\n"
            "        uint32_t s0 = tore_rotr32(w[i-15u],7u)^tore_rotr32(w[i-15u],18u)^(w[i-15u]>>3);\n"
            "        uint32_t s1 = tore_rotr32(w[i-2u],17u)^tore_rotr32(w[i-2u],19u)^(w[i-2u]>>10);\n"
            "        w[i] = w[i-16u]+s0+w[i-7u]+s1;\n"
            "    }\n"
            "    uint32_t a=ctx->h[0],b=ctx->h[1],c=ctx->h[2],d=ctx->h[3],e=ctx->h[4],f=ctx->h[5],g=ctx->h[6],h=ctx->h[7];\n"
            "    for (size_t i = 0u; i < 64u; i++) {\n"
            "        uint32_t s1 = tore_rotr32(e,6u)^tore_rotr32(e,11u)^tore_rotr32(e,25u);\n"
            "        uint32_t ch = (e&f)^((~e)&g);\n"
            "        uint32_t t1 = h+s1+ch+TORE_SHA_K[i]+w[i];\n"
            "        uint32_t s0 = tore_rotr32(a,2u)^tore_rotr32(a,13u)^tore_rotr32(a,22u);\n"
            "        uint32_t mj = (a&b)^(a&c)^(b&c);\n"
            "        uint32_t t2 = s0+mj;\n"
            "        h=g; g=f; f=e; e=d+t1; d=c; c=b; b=a; a=t1+t2;\n"
            "    }\n"
            "    ctx->h[0]+=a; ctx->h[1]+=b; ctx->h[2]+=c; ctx->h[3]+=d;\n"
            "    ctx->h[4]+=e; ctx->h[5]+=f; ctx->h[6]+=g; ctx->h[7]+=h;\n"
            "}\n"
            "static int tore_sha256_64(const uint8_t *harf, size_t harf_boy, int64_t bas, int64_t uz, int64_t *out) {\n"
            "    if (!harf || !out || bas < 0 || uz < 0 || (size_t)bas > harf_boy || (size_t)uz > harf_boy - (size_t)bas) return -1;\n"
            "    ToreShaCtx ctx;\n"
            "    ctx.h[0]=0x6a09e667u; ctx.h[1]=0xbb67ae85u; ctx.h[2]=0x3c6ef372u; ctx.h[3]=0xa54ff53au;\n"
            "    ctx.h[4]=0x510e527fu; ctx.h[5]=0x9b05688cu; ctx.h[6]=0x1f83d9abu; ctx.h[7]=0x5be0cd19u;\n"
            "    ctx.buf_len=0u; ctx.total_bits=(uint64_t)(size_t)uz * 8u;\n"
            "    const uint8_t *veri = harf + (size_t)bas; size_t boy = (size_t)uz; size_t pos = 0u;\n"
            "    while (pos < boy) {\n"
            "        size_t yer = 64u - ctx.buf_len;\n"
            "        size_t ek = (boy - pos < yer) ? (boy - pos) : yer;\n"
            "        memcpy(ctx.buf + ctx.buf_len, veri + pos, ek);\n"
            "        ctx.buf_len += ek; pos += ek;\n"
            "        if (ctx.buf_len == 64u) { tore_sha_blok(&ctx, ctx.buf); ctx.buf_len = 0u; }\n"
            "    }\n"
            "    ctx.buf[ctx.buf_len++] = 0x80u;\n"
            "    if (ctx.buf_len > 56u) { while (ctx.buf_len < 64u) ctx.buf[ctx.buf_len++] = 0u; tore_sha_blok(&ctx, ctx.buf); ctx.buf_len = 0u; }\n"
            "    while (ctx.buf_len < 56u) ctx.buf[ctx.buf_len++] = 0u;\n"
            "    for (int i = 7; i >= 0; i--) ctx.buf[ctx.buf_len++] = (uint8_t)(ctx.total_bits >> (i * 8));\n"
            "    tore_sha_blok(&ctx, ctx.buf);\n"
            "    uint64_t u = ((uint64_t)ctx.h[0] << 32) | (uint64_t)ctx.h[1];\n"
            "    volatile uint8_t *vp = (volatile uint8_t *)&ctx;\n"
            "    for (size_t wi = 0u; wi < sizeof(ctx); wi++) vp[wi] = 0u;\n"
            "    *out = (int64_t)u;\n"
            "    return 0;\n}\n\n");
    }

    if (d->bayt_var) {
        tore_sb_fmt(cikti, "static uint8_t tore_bayt[%u];\n\n", (unsigned)d->bayt_boy);
    }

    for (size_t i = 0u; i < d->dis_say; i++) {
        if (!d->kul_dis[i]) continue;
        const ToreDis *ds = &d->disler[i];
        tore_sb_fmt(cikti, "extern int64_t %s(", ds->ad);
        for (size_t p = 0u; p < ds->param_say; p++) {
            if (p > 0u) tore_sb_ekle(cikti, ", ");
            tore_sb_fmt(cikti, "int64_t p%u", (unsigned)p);
        }
        tore_sb_ekle(cikti, ");\n");
    }
    if (d->dis_say > 0u) tore_sb_ekle(cikti, "\n");

    for (size_t i = 0u; i < d->islev_say; i++) {
        const ToreIslev *fn = &d->islevler[i];
        tore_sb_fmt(cikti, "static int64_t tore_f%u(ToreProgSonuc *out, int64_t *bellek", (unsigned)i);
        for (size_t p = 0u; p < fn->param_say; p++) {
            tore_sb_fmt(cikti, ", int64_t p%u", (unsigned)p);
        }
        tore_sb_ekle(cikti, ");\n");
    }
    if (d->islev_say > 0u) tore_sb_ekle(cikti, "\n");

    if (d->islev_kod.boy > 0u) tore_sb_ekle_n(cikti, d->islev_kod.veri, d->islev_kod.boy);

    tore_sb_fmt(cikti,
        "int tore_calistir_girdi(const int64_t *bas, size_t bas_adet, const uint8_t *gh, size_t gh_boy, ToreProgSonuc *out) {\n"
        "    if (!out) return 1;\n"
        "    out->gonder_adet = 0u;\n"
        "    out->emir_adet = 0u;\n"
        "    out->harf_boy = 0u;\n"
        "    out->durum_no = 0;\n"
        "    out->karar = 0;\n"
        "    out->durum_kod = 0;\n"
        "    int64_t v[%u]; memset(v, 0, sizeof(v));\n"
        "    int64_t s[64]; int sp = 0;\n",
        (unsigned)main_vn);
    if (bellek_etkin > 0) {
        tore_sb_ekle(cikti, "    int64_t bellek[TORE_B_CAP]; memset(bellek, 0, sizeof(bellek));\n");
    } else {
        tore_sb_ekle(cikti, "    int64_t *bellek = NULL;\n");
    }
    tore_sb_ekle(cikti, "    (void)v; (void)s; (void)sp; (void)bellek; (void)bas; (void)bas_adet;\n");
    if (d->cur_kul_yigin) {
        tore_sb_fmt(cikti, "    int64_t yigin[%u]; size_t ysp = 0u; (void)yigin; (void)ysp;\n", (unsigned)TORE_YIGIN_BOY);
    }
    if (d->cur_kul_tut) {
        tore_sb_fmt(cikti, "    int64_t tut_val[%u]; int tut_slot[%u]; size_t tut_sp = 0u; (void)tut_val; (void)tut_slot; (void)tut_sp;\n",
               (unsigned)TORE_TUT_MAX, (unsigned)TORE_TUT_MAX);
    }
    if (d->bayt_var) {
        tore_sb_ekle(cikti, "    memset(tore_bayt, 0, sizeof(tore_bayt));\n");
    }
    if (d->kul_girdi_oku) {
        tore_sb_fmt(cikti, "    size_t girdi_imlec = (size_t)%d;\n", d->girdi_say);
    }
    for (int gi = 0; gi < d->girdi_say && gi < (int)TORE_MAX_VAR; gi++) {
        tore_sb_fmt(cikti, "    if (bas && bas_adet > %uu) v[%d] = bas[%u];\n",
                    (unsigned)gi, d->girdi_slot[gi], (unsigned)gi);
    }
    tore_sb_ekle(cikti,
        "    if (gh && gh_boy > 0u) {\n"
        "        if (gh_boy > 65536u) { out->durum_kod = 6; out->karar = -1; goto tore_hata_cikis; }\n"
        "        memcpy(out->harf, gh, gh_boy);\n"
        "        out->harf_boy = gh_boy;\n"
        "    }\n");

    if (d->ana_kod.boy > 0u) tore_sb_ekle_n(cikti, d->ana_kod.veri, d->ana_kod.boy);

    for (size_t i = 0u; i < d->var_say; i++) {
        if ((d->vars[i].var && d->vars[i].sir_kullandi) || d->slot_sir_kullandi[i]) {
            tore_sb_fmt(cikti, "    { volatile int64_t *vp=&v[%u]; *vp=0; }\n", (unsigned)i);
        }
    }
    if (d->bellek_sir_bulasti || d->genel_taint.bellek_sir) {
        tore_sb_fmt(cikti, "    { for(size_t bi=0u;bi<%uu;bi++) ((volatile int64_t*)bellek)[bi]=0; }\n", (unsigned)bellek_etkin);
    } else {
        for (size_t i = 0u; i < d->bellek_sir_say; i++) {
            tore_sb_fmt(cikti, "    { int zx = %d; volatile int64_t *vp=&bellek[zx]; *vp=0; }\n", d->bellek_sir_yuva[i]);
        }
    }
    if (d->bayt_var && (d->bayt_sir_bulasti || d->genel_taint.bayt_sir)) {
        tore_sb_ekle(cikti, "    { for(size_t bi=0u;bi<sizeof(tore_bayt);bi++) ((volatile uint8_t*)tore_bayt)[bi]=0u; }\n");
    }
    if (d->cur_kul_yigin && d->yigin_sir_bulasti) {
        tore_sb_fmt(cikti, "    { for(size_t yi=0u;yi<%uu;yi++) ((volatile int64_t*)yigin)[yi]=0; }\n", (unsigned)TORE_YIGIN_BOY);
    }
    if (d->cur_kul_tut && d->tut_sir_bulasti) {
        tore_sb_fmt(cikti, "    { for(size_t ti=0u;ti<%uu;ti++) ((volatile int64_t*)tut_val)[ti]=0; }\n", (unsigned)TORE_TUT_MAX);
    }
    if (d->harf_sir_bulasti || d->genel_taint.harf_sir) {
        tore_sb_ekle(cikti, "    { for(size_t hi=0u;hi<sizeof(out->harf);hi++) ((volatile uint8_t*)out->harf)[hi]=0u; out->harf_boy=0u; }\n");
    }
    tore_sb_ekle(cikti, "    { for(size_t si=0u;si<64u;si++) ((volatile int64_t*)s)[si]=0; }\n");

    tore_sb_ekle(cikti, "    memcpy(out->koltuk, v, sizeof(v));\n");
    if (main_vn < 128u) {
        tore_sb_fmt(cikti, "    memset(out->koltuk + %uu, 0, (%uu - %uu) * sizeof(int64_t));\n",
                    (unsigned)main_vn, 128u, (unsigned)main_vn);
    }
    tore_sb_ekle(cikti,
        "    if (out->karar == 0) out->karar = 1;\n"
        "    if (out->durum_kod != 0) goto tore_hata_cikis;\n"
        "    return 0;\n"
        "tore_hata_cikis:\n");
    for (size_t i = 0u; i < d->var_say; i++) {
        if ((d->vars[i].var && d->vars[i].sir_kullandi) || d->slot_sir_kullandi[i]) {
            tore_sb_fmt(cikti, "    { volatile int64_t *vp=&v[%u]; *vp=0; }\n", (unsigned)i);
        }
    }
    if (d->bellek_sir_bulasti || d->genel_taint.bellek_sir) {
        tore_sb_fmt(cikti, "    { for(size_t bi=0u;bi<%uu;bi++) ((volatile int64_t*)bellek)[bi]=0; }\n", (unsigned)bellek_etkin);
    } else {
        for (size_t i = 0u; i < d->bellek_sir_say; i++) {
            tore_sb_fmt(cikti, "    { int zx = %d; volatile int64_t *vp=&bellek[zx]; *vp=0; }\n", d->bellek_sir_yuva[i]);
        }
    }
    if (d->bayt_var) {
        tore_sb_ekle(cikti, "    { for(size_t bi=0u;bi<sizeof(tore_bayt);bi++) ((volatile uint8_t*)tore_bayt)[bi]=0u; }\n");
    }
    if (d->cur_kul_yigin && d->yigin_sir_bulasti) {
        tore_sb_fmt(cikti, "    { for(size_t yi=0u;yi<%uu;yi++) ((volatile int64_t*)yigin)[yi]=0; }\n", (unsigned)TORE_YIGIN_BOY);
    }
    if (d->cur_kul_tut && d->tut_sir_bulasti) {
        tore_sb_fmt(cikti, "    { for(size_t ti=0u;ti<%uu;ti++) ((volatile int64_t*)tut_val)[ti]=0; }\n", (unsigned)TORE_TUT_MAX);
    }
    if (d->harf_sir_bulasti || d->genel_taint.harf_sir) {
        tore_sb_ekle(cikti, "    { for(size_t hi=0u;hi<sizeof(out->harf);hi++) ((volatile uint8_t*)out->harf)[hi]=0u; out->harf_boy=0u; }\n");
    }
    tore_sb_ekle(cikti,
        "    { for(size_t si=0u;si<64u;si++) ((volatile int64_t*)s)[si]=0; }\n"
        "    memset(out->koltuk, 0, sizeof(out->koltuk));\n"
        "    return out->durum_kod ? out->durum_kod : 6;\n"
        "}\n\n"
        "int tore_calistir(const int64_t *bas, size_t bas_adet, ToreProgSonuc *out) {\n"
        "    return tore_calistir_girdi(bas, bas_adet, NULL, 0u, out);\n"
        "}\n");
}

int tore_derle_metin(const char *kaynak, size_t boy, ToreDerleSonuc *out) {
    if (!out) return TORE_HATA_SINIR;
    memset(out, 0, sizeof(*out));
    if (!kaynak || boy == 0u || boy > TORE_MAX_KAYNAK) {
        out->hata_kod = TORE_HATA_SINIR;
        out->hata_satir = 1u;
        out->hata_sutun = 1u;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "gecersiz veya cok buyuk kaynak");
        return out->hata_kod;
    }

    ToreDerleyici *d = (ToreDerleyici *)calloc(1u, sizeof(ToreDerleyici));
    if (!d) {
        out->hata_kod = TORE_HATA_SINIR;
        out->hata_satir = 1u;
        out->hata_sutun = 1u;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "bellek yetersiz");
        return out->hata_kod;
    }
    d->kaynak = kaynak;
    d->kaynak_boy = boy;
    d->bellek_bump = TORE_BELLEK_BUMP_ILK;
    tore_sb_init(&d->ana_kod);
    tore_sb_init(&d->islev_kod);

    StrBuf cikti;
    tore_sb_init(&cikti);

    if (tore_sozcukle(d) == 0 && tore_gecis1_tara(d) == 0) {
        int ham_bellek = 0;
        for (size_t ti = 0u; ti < d->tok_say; ti++) {
            const ToreTok *tk = &d->toklar[ti];
            if (tore_tok_es(tk, "bellek_oku") || tore_tok_es(tk, "bellek_yaz") ||
                tore_tok_es(tk, "süz") || tore_tok_es(tk, "dizi_kıyas") ||
                tore_tok_es(tk, "trit5_kodla")) {
                ham_bellek = 1;
                break;
            }
        }
        d->bellek_bump_ilk = ham_bellek ? TORE_BELLEK_BUMP_ILK : 0;
        d->bellek_bump = d->bellek_bump_ilk;
        if (gecis2_derle(d) == 0) {
            c99_birlestir(d, &cikti);
            if (d->ana_kod.hata || d->islev_kod.hata || cikti.hata) {
                tore_hata_kur(d, TORE_HATA_SINIR, 1u, 1u, "cikti tampon siniri asildi");
            }
        }
    }

    if (d->hata_kod == 0) {
        out->c99 = cikti.veri;
        out->c99_boy = cikti.boy;
        cikti.veri = NULL;
        cikti.boy = 0u;
    } else {
        out->hata_kod = d->hata_kod;
        out->hata_satir = d->hata_satir;
        out->hata_sutun = d->hata_sutun;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "%s", d->hata_mesaj);
    }

    tore_sb_free(&cikti);
    tore_sb_free(&d->ana_kod);
    tore_sb_free(&d->islev_kod);
    free(d->dongu_kayitlar);
    free(d->toklar);
    free(d);
    return out->hata_kod;
}

void tore_derle_serbest(ToreDerleSonuc *out) {
    if (!out) return;
    free(out->c99);
    out->c99 = NULL;
    out->c99_boy = 0u;
}

