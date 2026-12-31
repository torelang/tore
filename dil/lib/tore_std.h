/* töre v0.2 standart ajan ve zihin motoru köprüsü (saf ISO C99, sifir kayan nokta, kabuksuz) */
#ifndef TORE_STD_H
#define TORE_STD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

int64_t tore_std_zaman_utc(void);
int64_t tore_std_zaman_adim(int64_t sifirla);
int64_t tore_std_zaman_kalan(void);
int64_t tore_std_bellek_ekle(int64_t sabit, int64_t onem, int64_t kanit_kod);
int64_t tore_std_kanit_durum(int64_t kaynak_var, int64_t mis_duyum);
int64_t tore_std_hash64(int64_t a, int64_t b);
int64_t tore_std_yaz_satir(int64_t etiket, int64_t deger);

#ifdef __cplusplus
}
#endif

#endif /* TORE_STD_H */
