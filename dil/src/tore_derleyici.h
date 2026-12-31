/* töre v0.2 — Deterministik ISO C99 derleyici arayüzü (sıfır dış bağımlılık) */
#ifndef TORE_DERLEYICI_H
#define TORE_DERLEYICI_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TORE_HATA_YOK = 0,
    TORE_HATA_SOZDIZIM = 1,
    TORE_HATA_SINIR = 2,
    TORE_HATA_SIR_SIZINTI = 3,
    TORE_HATA_VERI_EMIR = 4
} ToreHataKod;

typedef struct {
    char *c99;           /* Çağıran tore_derle_serbest() ile serbest bırakır */
    size_t c99_boy;
    int hata_kod;        /* 0: temiz, 1: sözdizim, 2: sınır, 3: sır, 4: veri->emir */
    size_t hata_satir;   /* 1 tabanlı satır numarası */
    size_t hata_sutun;   /* 1 tabanlı sütun numarası */
    char hata_mesaj[256];
} ToreDerleSonuc;

int tore_derle_metin(const char *kaynak, size_t boy, ToreDerleSonuc *out);
int tore_derle_dosya(const char *yol, ToreDerleSonuc *out);
void tore_derle_serbest(ToreDerleSonuc *out);
const char *tore_hata_adi(int kod);

#ifdef __cplusplus
}
#endif

#endif /* TORE_DERLEYICI_H */
