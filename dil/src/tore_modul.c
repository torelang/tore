/* töre v0.2 — Güvenli modül önişleyicisi (kullan "goreli/yol.töre") */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L
#include "tore_ic.h"

#include <ctype.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* ---------------- Guvenli modul onisleyici (kullan "goreli/yol.töre") ---------------- */
typedef struct {
    dev_t dev;
    ino_t ino;
} ModKimlik;

typedef struct {
    char eklenen[TORE_MAX_MODUL][TORE_YOL_BOY];
    ModKimlik eklenen_id[TORE_MAX_MODUL];
    size_t eklenen_say;
    char aktif[TORE_MAX_MODUL_DERIN][TORE_YOL_BOY];
    ModKimlik aktif_id[TORE_MAX_MODUL_DERIN];
    size_t aktif_say;
    int hata_kod;
    size_t hata_satir;
    char hata_mesaj[256];
} ModulDurum;

static void mod_hata(ModulDurum *m, int kod, size_t satir, const char *fmt, ...) {
    if (m->hata_kod != 0) return;
    m->hata_kod = kod;
    m->hata_satir = satir ? satir : 1u;
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(m->hata_mesaj, sizeof(m->hata_mesaj), fmt, ap);
    va_end(ap);
}

static int guvenli_ac_fd(const char *taban_dir, const char *goreli_opt, const char *tam_yol, int *fd_out, ModKimlik *id_out) {
    struct stat st;
    int fd = -1;
    if (!goreli_opt) {
        fd = open(tam_yol, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
        if (fd < 0) return -1;
    } else {
        int dir_fd = open(taban_dir, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
        if (dir_fd < 0) return -1;
        const char *p = goreli_opt;
        while (*p != '\0') {
            const char *slash = strchr(p, '/');
            if (!slash) {
                fd = openat(dir_fd, p, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
                close(dir_fd);
                if (fd < 0) return -1;
                break;
            }
            size_t len = (size_t)(slash - p);
            if (len == 0u || len >= TORE_YOL_BOY) { close(dir_fd); return -1; }
            char seg[TORE_YOL_BOY];
            memcpy(seg, p, len);
            seg[len] = '\0';
            int alt_fd = openat(dir_fd, seg, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
            close(dir_fd);
            if (alt_fd < 0) return -1;
            dir_fd = alt_fd;
            p = slash + 1;
        }
        if (fd < 0) { close(dir_fd); return -1; }
    }
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0 || (uint64_t)st.st_size > TORE_MAX_KAYNAK) {
        close(fd);
        return -1;
    }
    *fd_out = fd;
    if (id_out) { id_out->dev = st.st_dev; id_out->ino = st.st_ino; }
    return 0;
}

static char *mod_fd_oku(int fd, size_t *boy_out) {
    struct stat st;
    if (fstat(fd, &st) != 0 || st.st_size < 0 || (uint64_t)st.st_size > TORE_MAX_KAYNAK) {
        close(fd);
        return NULL;
    }
    size_t sz = (size_t)st.st_size;
    char *buf = (char *)calloc(1u, sz + 1u);
    if (!buf) {
        close(fd);
        return NULL;
    }
    size_t top = 0u;
    while (top < sz) {
        ssize_t n = read(fd, buf + top, sz - top);
        if (n <= 0) break;
        top += (size_t)n;
    }
    close(fd);
    if (top != sz) {
        free(buf);
        return NULL;
    }
    buf[top] = '\0';
    if (boy_out) *boy_out = top;
    return buf;
}

static int guvenli_goreli_modul_yolu(const char *yol) {
    size_t len = strlen(yol);
    const char *uzanti = ".töre";
    size_t ulen = strlen(uzanti);
    if (len == 0u || len >= TORE_YOL_BOY) return 0;
    if (yol[0] == '/' || yol[0] == '\\') return 0;
    if (len <= ulen || strcmp(yol + len - ulen, uzanti) != 0) return 0;
    for (size_t i = 0u; i < len; i++) {
        unsigned char c = (unsigned char)yol[i];
        if (c == '\\' || c < 0x20u || c == 0x7fu) return 0;
        if (c == 0xC2u && (unsigned char)yol[i + 1u] >= 0x80u && (unsigned char)yol[i + 1u] <= 0x9Fu) return 0;
    }
    size_t i = 0u;
    while (i < len) {
        size_t bas = i;
        while (i < len && yol[i] != '/') i++;
        size_t plen = i - bas;
        if (plen == 0u) return 0;
        if (plen == 2u && yol[bas] == '.' && yol[bas + 1u] == '.') return 0;
        if (i < len && yol[i] == '/') i++;
    }
    return 1;
}

static int dizin_ayir(const char *yol, char *out, size_t kap) {
    const char *son = strrchr(yol, '/');
    if (!son) {
        if (kap < 2u) return -1;
        strcpy(out, ".");
        return 0;
    }
    size_t len = (size_t)(son - yol);
    if (len == 0u) {
        if (kap < 2u) return -1;
        strcpy(out, "/");
        return 0;
    }
    if (len >= kap) return -1;
    memcpy(out, yol, len);
    out[len] = '\0';
    return 0;
}

static int yol_norm_birlestir(const char *taban_dir, const char *goreli, char *out, size_t kap) {
    char ham[TORE_YOL_BOY * 2];
    int n;
    if (strcmp(taban_dir, ".") == 0) n = snprintf(ham, sizeof(ham), "%s", goreli);
    else if (strcmp(taban_dir, "/") == 0) n = snprintf(ham, sizeof(ham), "/%s", goreli);
    else n = snprintf(ham, sizeof(ham), "%s/%s", taban_dir, goreli);
    if (n <= 0 || (size_t)n >= sizeof(ham)) return -1;
    int mutlak = (ham[0] == '/');
    const char *parcalar[64];
    size_t plen[64];
    size_t psay = 0u;
    size_t i = 0u;
    while (ham[i] != '\0') {
        while (ham[i] == '/') i++;
        if (ham[i] == '\0') break;
        size_t bas = i;
        while (ham[i] != '\0' && ham[i] != '/') i++;
        size_t l = i - bas;
        if (l == 1u && ham[bas] == '.') continue;
        if (l == 2u && ham[bas] == '.' && ham[bas + 1u] == '.') {
            if (psay > 0u) psay--;
            continue;
        }
        if (psay >= 64u) return -1;
        parcalar[psay] = ham + bas;
        plen[psay] = l;
        psay++;
    }
    size_t pos = 0u;
    if (mutlak) {
        if (pos + 1u >= kap) return -1;
        out[pos++] = '/';
    }
    for (size_t k = 0u; k < psay; k++) {
        if (k > 0u) {
            if (pos + 1u >= kap) return -1;
            out[pos++] = '/';
        }
        if (pos + plen[k] >= kap) return -1;
        memcpy(out + pos, parcalar[k], plen[k]);
        pos += plen[k];
    }
    out[pos] = '\0';
    return (pos > 0u) ? 0 : -1;
}

static int mod_kimlik_es(ModKimlik a, ModKimlik b) {
    return (a.dev == b.dev && a.ino == b.ino);
}

static int mod_aktif_mi(const ModulDurum *m, const char *yol, ModKimlik id) {
    for (size_t i = 0u; i < m->aktif_say; i++) {
        if (strcmp(m->aktif[i], yol) == 0 || mod_kimlik_es(m->aktif_id[i], id)) return 1;
    }
    return 0;
}

static int mod_eklendi_mi(const ModulDurum *m, const char *yol, ModKimlik id) {
    for (size_t i = 0u; i < m->eklenen_say; i++) {
        if (strcmp(m->eklenen[i], yol) == 0 || mod_kimlik_es(m->eklenen_id[i], id)) return 1;
    }
    return 0;
}

static int satir_blok_delta(const char *s, size_t len) {
    int delta = 0;
    size_t i = 0u;
    int ic_dizge = 0;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        if (ic_dizge) {
            if (c == '\\' && i + 1u < len) { i += 2u; continue; }
            if (c == '"') ic_dizge = 0;
            i++;
            continue;
        }
        if (c == '#') break;
        if (c == '"') { ic_dizge = 1; i++; continue; }
        if (isalpha(c) || c == '_' || c >= 0x80u) {
            size_t bas = i;
            while (i < len && (isalnum((unsigned char)s[i]) || s[i] == '_' || (unsigned char)s[i] >= 0x80u)) i++;
            size_t wl = i - bas;
            if ((wl == 3u && memcmp(s + bas, "ise", 3u) == 0) ||
                (wl == 6u && memcmp(s + bas, "yinele", 6u) == 0) ||
                (wl == 4u && memcmp(s + bas, "iken", 4u) == 0) ||
                (wl == strlen("yapı") && memcmp(s + bas, "yapı", strlen("yapı")) == 0) ||
                (wl == strlen("işlev") && memcmp(s + bas, "işlev", strlen("işlev")) == 0)) {
                delta++;
            } else if (wl == 5u && memcmp(s + bas, "bitir", 5u) == 0) {
                delta--;
            }
            continue;
        }
        i++;
    }
    return delta;
}

static int kullan_satiri_coz(const char *satir, size_t len, char *yol_out, size_t kap, int *bulundu) {
    *bulundu = 0;
    if (memchr(satir, '\0', len) != NULL) return -1;
    size_t i = 0u;
    while (i < len && (satir[i] == ' ' || satir[i] == '\t')) i++;
    if (i >= len || satir[i] == '#') return 0;
    const char *kw = "kullan";
    size_t kwlen = strlen(kw);
    if (len - i < kwlen || memcmp(satir + i, kw, kwlen) != 0) return 0;
    if (i + kwlen >= len || (satir[i + kwlen] != ' ' && satir[i + kwlen] != '\t')) return 0;
    *bulundu = 1;
    i += kwlen;
    while (i < len && (satir[i] == ' ' || satir[i] == '\t')) i++;
    if (i >= len || satir[i] != '"') return -1;
    i++;
    size_t bas = i;
    while (i < len && satir[i] != '"') i++;
    if (i >= len || satir[i] != '"') return -1;
    size_t ylen = i - bas;
    if (ylen == 0u || ylen >= kap) return -1;
    memcpy(yol_out, satir + bas, ylen);
    yol_out[ylen] = '\0';
    i++;
    while (i < len && (satir[i] == ' ' || satir[i] == '\t' || satir[i] == '\r')) i++;
    if (i < len && satir[i] != '#') return -1;
    return 0;
}

static int satir_bos_veya_yorum(const char *s, size_t len) {
    size_t i = 0u;
    while (i < len && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
    return (i >= len || s[i] == '#');
}

static int satir_tore_baslik_mi(const char *s, size_t len) {
    size_t i = 0u;
    while (i < len && (s[i] == ' ' || s[i] == '\t')) i++;
    const char *kw = "töre";
    size_t kwlen = strlen(kw);
    if (len - i < kwlen || memcmp(s + i, kw, kwlen) != 0) return 0;
    i += kwlen;
    while (i < len && (s[i] == ' ' || s[i] == '\t')) i++;
    while (i < len && isdigit((unsigned char)s[i])) i++;
    while (i < len && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
    return (i >= len || s[i] == '#');
}

static int satir_yalniz_bitir_mi(const char *s, size_t len) {
    size_t i = 0u;
    while (i < len && (s[i] == ' ' || s[i] == '\t')) i++;
    const char *kw = "bitir";
    size_t kwlen = strlen(kw);
    if (len - i < kwlen || memcmp(s + i, kw, kwlen) != 0) return 0;
    i += kwlen;
    while (i < len && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r')) i++;
    return (i >= len || s[i] == '#');
}

static int modul_genislet(ModulDurum *m, const char *ust_taban, const char *goreli_opt, const char *dosya_yol, int kok_mu, StrBuf *out) {
    if (m->aktif_say >= TORE_MAX_MODUL_DERIN) {
        mod_hata(m, TORE_HATA_SINIR, 1u, "kullan derinlik siniri asildi (%u)", (unsigned)TORE_MAX_MODUL_DERIN);
        return -1;
    }
    int fd = -1;
    ModKimlik kimlik;
    memset(&kimlik, 0, sizeof(kimlik));
    if (guvenli_ac_fd(ust_taban, goreli_opt, dosya_yol, &fd, &kimlik) != 0) {
        mod_hata(m, TORE_HATA_SINIR, 1u, "dosya guvenli acilamadi (yok, sembolik bag veya duzenli dosya degil): %s", dosya_yol);
        return -1;
    }
    if (mod_aktif_mi(m, dosya_yol, kimlik)) {
        close(fd);
        mod_hata(m, TORE_HATA_SINIR, 1u, "dongusel kullan modulu: %s", dosya_yol);
        return -1;
    }
    if (!kok_mu && mod_eklendi_mi(m, dosya_yol, kimlik)) {
        close(fd);
        return 0;
    }
    if (m->eklenen_say >= TORE_MAX_MODUL) {
        close(fd);
        mod_hata(m, TORE_HATA_SINIR, 1u, "toplam modul siniri asildi (%u)", (unsigned)TORE_MAX_MODUL);
        return -1;
    }

    size_t boy = 0u;
    char *icerik = mod_fd_oku(fd, &boy);
    if (!icerik) {
        mod_hata(m, TORE_HATA_SINIR, 1u, "dosya okunamadi: %s", dosya_yol);
        return -1;
    }

    char taban_dir[TORE_YOL_BOY];
    if (dizin_ayir(dosya_yol, taban_dir, sizeof(taban_dir)) != 0) {
        free(icerik);
        mod_hata(m, TORE_HATA_SINIR, 1u, "gecersiz dosya yolu");
        return -1;
    }
    if (kok_mu) {
        char *gercek = realpath(taban_dir, NULL);
        if (gercek) {
            if (strlen(gercek) < sizeof(taban_dir)) {
                snprintf(taban_dir, sizeof(taban_dir), "%s", gercek);
            }
            free(gercek);
        }
    }

    m->aktif_id[m->aktif_say] = kimlik;
    snprintf(m->aktif[m->aktif_say++], TORE_YOL_BOY, "%s", dosya_yol);
    m->eklenen_id[m->eklenen_say] = kimlik;
    snprintf(m->eklenen[m->eklenen_say++], TORE_YOL_BOY, "%s", dosya_yol);

    size_t satir_say = 0u;
    size_t cap = 64u;
    size_t *baslar = (size_t *)malloc(cap * sizeof(size_t));
    size_t *uzunlar = (size_t *)malloc(cap * sizeof(size_t));
    if (!baslar || !uzunlar) {
        free(baslar); free(uzunlar); free(icerik);
        mod_hata(m, TORE_HATA_SINIR, 1u, "bellek yetersiz");
        return -1;
    }

    size_t pos = 0u;
    while (pos <= boy) {
        size_t son = pos;
        while (son < boy && icerik[son] != '\n') son++;
        if (satir_say >= cap) {
            cap *= 2u;
            size_t *nb = (size_t *)realloc(baslar, cap * sizeof(size_t));
            size_t *nu = (size_t *)realloc(uzunlar, cap * sizeof(size_t));
            if (!nb || !nu) {
                free(nb ? nb : baslar); free(nu ? nu : uzunlar); free(icerik);
                mod_hata(m, TORE_HATA_SINIR, 1u, "bellek yetersiz");
                return -1;
            }
            baslar = nb; uzunlar = nu;
        }
        baslar[satir_say] = pos;
        uzunlar[satir_say] = son - pos;
        satir_say++;
        if (son >= boy) break;
        pos = son + 1u;
    }

    size_t ilk_anlamli = satir_say;
    size_t son_anlamli = satir_say;
    int mod_derin = 0;
    int baslik_atildi = 0;
    if (!kok_mu) {
        for (size_t i = 0u; i < satir_say; i++) {
            if (!satir_bos_veya_yorum(icerik + baslar[i], uzunlar[i])) {
                ilk_anlamli = i;
                break;
            }
        }
        for (size_t i = satir_say; i > 0u; i--) {
            if (!satir_bos_veya_yorum(icerik + baslar[i - 1u], uzunlar[i - 1u])) {
                son_anlamli = i - 1u;
                break;
            }
        }
        if (ilk_anlamli < satir_say && satir_tore_baslik_mi(icerik + baslar[ilk_anlamli], uzunlar[ilk_anlamli])) {
            baslik_atildi = 1;
        }
    }

    for (size_t i = 0u; i < satir_say; i++) {
        const char *s = icerik + baslar[i];
        size_t len = uzunlar[i];
        if (!kok_mu) {
            if (i == ilk_anlamli && baslik_atildi) continue;
            if (baslik_atildi && i == son_anlamli && satir_yalniz_bitir_mi(s, len)) continue;
        }
        if (memchr(s, '\0', len) != NULL) {
            mod_hata(m, TORE_HATA_SOZDIZIM, i + 1u, "kaynakta gecersiz NUL bayti");
            break;
        }
        char mod_goreli[TORE_YOL_BOY];
        int bulundu = 0;
        if (kullan_satiri_coz(s, len, mod_goreli, sizeof(mod_goreli), &bulundu) != 0) {
            mod_hata(m, TORE_HATA_SOZDIZIM, i + 1u, "gecersiz kullan bildirimi");
            break;
        }
        if (bulundu) {
            if (mod_derin != 0) {
                mod_hata(m, TORE_HATA_SOZDIZIM, i + 1u, "kullan yalniz ust duzeyde kullanilabilir");
                break;
            }
            if (!guvenli_goreli_modul_yolu(mod_goreli)) {
                mod_hata(m, TORE_HATA_SINIR, i + 1u, "guvensiz kullan yolu: %s", mod_goreli);
                break;
            }
            char tam_mod[TORE_YOL_BOY];
            if (yol_norm_birlestir(taban_dir, mod_goreli, tam_mod, sizeof(tam_mod)) != 0) {
                mod_hata(m, TORE_HATA_SINIR, i + 1u, "modul yolu cok uzun: %s", mod_goreli);
                break;
            }
            if (modul_genislet(m, taban_dir, mod_goreli, tam_mod, 0, out) != 0) break;
            if (out->boy + 1u > TORE_MAX_KAYNAK || out->hata) {
                mod_hata(m, TORE_HATA_SINIR, i + 1u, "birlesik kaynak siniri asildi");
                break;
            }
            tore_sb_ekle(out, "\n");
            continue;
        }
        if (!kok_mu) {
            mod_derin += satir_blok_delta(s, len);
            if (mod_derin < 0) {
                mod_hata(m, TORE_HATA_SOZDIZIM, i + 1u, "modul icinde fazladan 'bitir'");
                break;
            }
        } else {
            mod_derin += satir_blok_delta(s, len);
        }
        if (out->boy + len + 1u > TORE_MAX_KAYNAK) {
            mod_hata(m, TORE_HATA_SINIR, i + 1u, "birlesik kaynak siniri asildi");
            break;
        }
        tore_sb_ekle_n(out, s, len);
        tore_sb_ekle(out, "\n");
    }
    if (!kok_mu && m->hata_kod == 0 && mod_derin != 0) {
        mod_hata(m, TORE_HATA_SOZDIZIM, 1u, "modul icinde dengesiz blok/bitir");
    }

    free(baslar);
    free(uzunlar);
    free(icerik);
    m->aktif_say--;
    return (m->hata_kod == 0) ? 0 : -1;
}

int tore_derle_dosya(const char *yol, ToreDerleSonuc *out) {
    if (!out) return TORE_HATA_SINIR;
    memset(out, 0, sizeof(*out));
    if (!yol || yol[0] == '\0' || strlen(yol) >= TORE_YOL_BOY) {
        out->hata_kod = TORE_HATA_SINIR;
        out->hata_satir = 1u;
        out->hata_sutun = 1u;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "gecersiz dosya yolu");
        return out->hata_kod;
    }

    ModulDurum *m = (ModulDurum *)calloc(1u, sizeof(ModulDurum));
    if (!m) {
        out->hata_kod = TORE_HATA_SINIR;
        out->hata_satir = 1u;
        out->hata_sutun = 1u;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "bellek yetersiz");
        return out->hata_kod;
    }
    StrBuf birlesik;
    tore_sb_init(&birlesik);

    int mrc = modul_genislet(m, NULL, NULL, yol, 1, &birlesik);
    if (mrc != 0 || m->hata_kod != 0 || !birlesik.veri || birlesik.boy == 0u) {
        out->hata_kod = m->hata_kod ? m->hata_kod : TORE_HATA_SINIR;
        out->hata_satir = m->hata_satir ? m->hata_satir : 1u;
        out->hata_sutun = 1u;
        snprintf(out->hata_mesaj, sizeof(out->hata_mesaj), "%s",
                 m->hata_mesaj[0] ? m->hata_mesaj : "dosya okunamadi");
        tore_sb_free(&birlesik);
        free(m);
        return out->hata_kod;
    }

    int rc = tore_derle_metin(birlesik.veri, birlesik.boy, out);
    tore_sb_free(&birlesik);
    free(m);
    return rc;
}
