/* töre v0.2 öz-derleyici kabuğu (saf ISO C99, bağımsız) */
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef OZ_GEN1_STAGE
typedef struct {
    int64_t koltuk[128];
    int64_t gonder[256];
    size_t gonder_adet;
    int64_t emir[256];
    size_t emir_adet;
    uint8_t harf[65536];
    size_t harf_boy;
    int64_t durum_no;
    int8_t karar;
    int durum_kod;
} ToreProgSonuc;
int tore_calistir_girdi(const int64_t *bas, size_t bas_adet,
                        const uint8_t *gh, size_t gh_boy, ToreProgSonuc *out);
#else
#define OZ_KABUK_ONLY
#include "oz_rt.h"
#endif

static char *oz_dosya_oku(const char *yol, size_t *boy_out) {
    FILE *fp = fopen(yol, "rb");
    if (!fp) return NULL;
    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }
    long sz = ftell(fp);
    if (sz < 0 || sz > 32768L) {
        fclose(fp);
        return NULL;
    }
    rewind(fp);
    char *buf = (char *)calloc(1u, (size_t)sz + 1u);
    if (!buf) {
        fclose(fp);
        return NULL;
    }
    size_t n = (sz > 0) ? fread(buf, 1u, (size_t)sz, fp) : 0u;
    fclose(fp);
    if (n != (size_t)sz) {
        free(buf);
        return NULL;
    }
    buf[n] = '\0';
    if (boy_out) *boy_out = n;
    return buf;
}

static const char *oz_hata_adi(int64_t kod) {
    if (kod == 3) return "TORE_SIR_SIZINTI";
    if (kod == 4) return "TORE_VERI_EMIR";
    return "TORE_SOZDIZIM";
}

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "Kullanim: %s --c99|--denetle <dosya.töre>\n", argv[0]);
        return 2;
    }
    int c99_mod = (strcmp(argv[1], "--c99") == 0);
    int denetle_mod = (strcmp(argv[1], "--denetle") == 0);
    if (!c99_mod && !denetle_mod) {
        fprintf(stderr, "hata: gecersiz secenek: %s\n", argv[1]);
        return 2;
    }

    size_t boy = 0u;
    char *kaynak = oz_dosya_oku(argv[2], &boy);
    if (!kaynak) {
        fprintf(stderr, "hata: dosya okunamadi veya 32768B sinirini asti: %s\n", argv[2]);
        return 1;
    }

#ifdef OZ_GEN1_STAGE
    ToreProgSonuc *out = (ToreProgSonuc *)calloc(1u, sizeof(ToreProgSonuc));
    if (!out) {
        free(kaynak);
        return 1;
    }
    int rc = tore_calistir_girdi(NULL, 0u, (const uint8_t *)kaynak, boy, out);
#else
    ToreSonuc *out = (ToreSonuc *)calloc(1u, sizeof(ToreSonuc));
    if (!out) {
        free(kaynak);
        return 1;
    }
    ToreGirdi g;
    memset(&g, 0, sizeof(g));
    g.girdi_harf = (const uint8_t *)kaynak;
    g.girdi_harf_boy = boy;
    int rc = tore_cekirdek_calistir(&g, out);
#endif
    free(kaynak);

    if (rc != 0) {
        fprintf(stderr, "TORE_SINIR_HATA: kod=%d karar=%d\n", rc, (int)out->karar);
        free(out);
        return 6;
    }
    if (out->durum_no != 0) {
        fprintf(stderr, "%s: %s (kod=%lld)\n",
                oz_hata_adi(out->durum_no), argv[2], (long long)out->durum_no);
        int dkod = (int)out->durum_no;
        free(out);
        return dkod;
    }
    if (out->harf_boy == 0u) {
        fprintf(stderr, "TORE_SOZDIZIM: bos cikti: %s\n", argv[2]);
        free(out);
        return 1;
    }

    if (denetle_mod) {
        printf("TORE_OK: %s (%uB C99)\n", argv[2], (unsigned)out->harf_boy);
    } else {
        size_t w = fwrite(out->harf, 1u, out->harf_boy, stdout);
        if (w != out->harf_boy) {
            free(out);
            return 1;
        }
    }
    free(out);
    return 0;
}
