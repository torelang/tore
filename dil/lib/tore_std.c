/* töre v0.2 standart yerel kopru (saf ISO C99, sifir kayan nokta, sifir malloc, kabuksuz) */
#include "tore_std.h"

#include <stdio.h>
#include <time.h>

#define TORE_STD_PENCERE_TAVAN  13u
#define TORE_STD_DONGU_DONEM    29u
#define TORE_STD_BELLEK_MAX     29u

typedef struct {
    uint32_t toplam_adim;
    uint32_t pencere_adim;
    uint8_t onay_bekliyor;
    uint8_t durum; /* 0=akis, 1=durak_13, 2=donem_29 */
} ToreStdSaat;

typedef struct {
    uint8_t dolu;
    uint8_t sabit;
    uint32_t adim_no;
    uint32_t onem;
    int64_t kanit_kod;
} ToreStdKayit;

static ToreStdSaat g_saat;
static int g_saat_hazir = 0;

static ToreStdKayit g_bellek[TORE_STD_BELLEK_MAX];
static int g_bellek_hazir = 0;

static void saat_sifirla_ic(void) {
    g_saat.toplam_adim = 0u;
    g_saat.pencere_adim = 0u;
    g_saat.onay_bekliyor = 0u;
    g_saat.durum = 0u;
    g_saat_hazir = 1;
}

static void saat_hazirla(void) {
    if (!g_saat_hazir) {
        saat_sifirla_ic();
    }
}

static void bellek_hazirla(void) {
    if (!g_bellek_hazir) {
        for (size_t i = 0; i < TORE_STD_BELLEK_MAX; i++) {
            g_bellek[i].dolu = 0u;
            g_bellek[i].sabit = 0u;
            g_bellek[i].adim_no = 0u;
            g_bellek[i].onem = 0u;
            g_bellek[i].kanit_kod = 0;
        }
        g_bellek_hazir = 1;
    }
}

static uint32_t kalan_ic(void) {
    if (g_saat.onay_bekliyor || g_saat.pencere_adim >= TORE_STD_PENCERE_TAVAN) {
        return 0u;
    }
    return TORE_STD_PENCERE_TAVAN - g_saat.pencere_adim;
}

int64_t tore_std_zaman_utc(void) {
    return (int64_t)time(NULL);
}

int64_t tore_std_zaman_adim(int64_t sifirla) {
    saat_hazirla();
    if (sifirla == 1) {
        saat_sifirla_ic();
        return 0;
    }
    if (sifirla == 2) {
        if (g_saat.onay_bekliyor) {
            g_saat.pencere_adim = 0u;
            g_saat.onay_bekliyor = 0u;
            g_saat.durum = 0u;
        }
        return (int64_t)kalan_ic();
    }
    if (g_saat.onay_bekliyor || g_saat.pencere_adim >= TORE_STD_PENCERE_TAVAN) {
        g_saat.onay_bekliyor = 1u;
        g_saat.durum = 1u;
        return 1;
    }
    g_saat.toplam_adim += 1u;
    g_saat.pencere_adim += 1u;
    if (g_saat.pencere_adim >= TORE_STD_PENCERE_TAVAN) {
        g_saat.onay_bekliyor = 1u;
        g_saat.durum = 1u;
        return 1;
    }
    if (g_saat.toplam_adim % TORE_STD_DONGU_DONEM == 0u) {
        g_saat.durum = 2u;
        return 2;
    }
    g_saat.durum = 0u;
    return 0;
}

int64_t tore_std_zaman_kalan(void) {
    saat_hazirla();
    return (int64_t)kalan_ic();
}

int64_t tore_std_bellek_ekle(int64_t sabit, int64_t onem, int64_t kanit_kod) {
    bellek_hazirla();
    saat_hazirla();
    int64_t norm_kanit = 0;
    if (kanit_kod == 1) norm_kanit = 1;
    else if (kanit_kod == 2) norm_kanit = 2;
    uint32_t norm_onem = (onem <= 0)
        ? 1u
        : (((uint64_t)onem > (uint64_t)UINT32_MAX) ? UINT32_MAX : (uint32_t)onem);
    uint8_t sabit_b = (sabit != 0) ? 1u : 0u;

    size_t hedef = TORE_STD_BELLEK_MAX;
    for (size_t i = 0; i < TORE_STD_BELLEK_MAX; i++) {
        if (!g_bellek[i].dolu) {
            hedef = i;
            break;
        }
    }
    if (hedef == TORE_STD_BELLEK_MAX) {
        uint32_t en_dusuk = UINT32_MAX;
        for (size_t i = 0; i < TORE_STD_BELLEK_MAX; i++) {
            if (!g_bellek[i].sabit && g_bellek[i].onem <= en_dusuk) {
                en_dusuk = g_bellek[i].onem;
                hedef = i;
            }
        }
        if (hedef == TORE_STD_BELLEK_MAX) {
            return -1;
        }
    }

    g_bellek[hedef].dolu = 1u;
    g_bellek[hedef].sabit = sabit_b;
    g_bellek[hedef].adim_no = g_saat.toplam_adim;
    g_bellek[hedef].onem = norm_onem;
    g_bellek[hedef].kanit_kod = norm_kanit;

    int64_t dolu_say = 0;
    for (size_t i = 0; i < TORE_STD_BELLEK_MAX; i++) {
        if (g_bellek[i].dolu) dolu_say++;
    }
    return dolu_say;
}

int64_t tore_std_kanit_durum(int64_t kaynak_var, int64_t mis_duyum) {
    if (kaynak_var == 0) return 0; /* desteksiz */
    if (mis_duyum != 0) return 1;  /* duyum / tahmin */
    return 2;                      /* kaynakli */
}

int64_t tore_std_hash64(int64_t a, int64_t b) {
    uint64_t h = UINT64_C(14695981039346656037);
    uint64_t prime = UINT64_C(1099511628211);
    uint64_t ua = (uint64_t)a;
    uint64_t ub = (uint64_t)b;
    for (int i = 0; i < 8; i++) {
        h ^= (ua >> (unsigned)(i * 8)) & 0xFFu;
        h *= prime;
    }
    for (int i = 0; i < 8; i++) {
        h ^= (ub >> (unsigned)(i * 8)) & 0xFFu;
        h *= prime;
    }
    return (int64_t)(h & UINT64_C(0x7FFFFFFFFFFFFFFF));
}

int64_t tore_std_yaz_satir(int64_t etiket, int64_t deger) {
    printf("TORE_STD: etiket=%lld deger=%lld\n", (long long)etiket, (long long)deger);
    return 0;
}
