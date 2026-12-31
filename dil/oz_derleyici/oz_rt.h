/* töre v0.2 öz-derleyici çalışma zamanı başlığı (saf ISO C99, bağımsız) */
#ifndef OZ_RT_H
#define OZ_RT_H

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct {
    int64_t koltuk[128];
    int64_t gonder[256];
    size_t gonder_adet;
    int64_t emir[256];
    size_t emir_adet;
    uint8_t son_ozet[32];
    uint8_t harf[65536];
    size_t harf_boy;
    int64_t durum_no;
    int8_t karar;
    int durum_kod;
} ToreSonuc;

typedef struct {
    const int64_t *baslangic;
    size_t baslangic_adet;
    const int64_t *girdi;
    size_t girdi_adet;
    const int64_t *lut;
    size_t lut_adet;
    const uint8_t *girdi_harf;
    size_t girdi_harf_boy;
} ToreGirdi;

int tore_cekirdek_calistir(const ToreGirdi *in, ToreSonuc *out);
int tore_calistir(const int64_t *baslangic, size_t baslangic_adet, ToreSonuc *out);

#ifndef OZ_KABUK_ONLY
typedef int64_t K;
typedef ToreSonuc O;

static K _ek(K a, K b, O *o) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) { o->durum_kod = 6; return 0; }
    return a + b;
}
static K _ex(K a, K b, O *o) {
    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) { o->durum_kod = 6; return 0; }
    return a - b;
}
static K _cp(K a, K b, O *o) {
    if (!a || !b) return 0;
    if ((a == -1 && b == INT64_MIN) || (b == -1 && a == INT64_MIN)) { o->durum_kod = 6; return 0; }
    if (a > 0 ? (b > 0 ? a > INT64_MAX / b : b < INT64_MIN / a)
              : (b > 0 ? a < INT64_MIN / b : a < INT64_MAX / b)) { o->durum_kod = 6; return 0; }
    return a * b;
}
static K _bl(K a, K b, O *o) {
    if (!b || (a == INT64_MIN && b == -1)) { o->durum_kod = 6; return 0; }
    return a / b;
}
static K _kl(K a, K b, O *o) {
    if (!b || (a == INT64_MIN && b == -1)) { o->durum_kod = 6; return 0; }
    return a % b;
}
static K _br(const K *m, K i, O *o) {
    if (i < 0 || i >= 16384) { o->durum_kod = 6; return 0; }
    return m[i];
}
static void _bw(K *m, K i, K x, O *o) {
    if (i < 0 || i >= 16384) { o->durum_kod = 6; return; }
    m[i] = x;
}
static K _hr(O *o, K i) {
    if (i < 0 || (size_t)i >= o->harf_boy) { o->durum_kod = 6; return 0; }
    return (K)o->harf[i];
}
static void _hw(O *o, K i, K c) {
    if (i < 0 || i >= 65536 || c < 0 || c > 255) { o->durum_kod = 6; return; }
    if ((size_t)i > o->harf_boy) memset(o->harf + o->harf_boy, 0, (size_t)i - o->harf_boy);
    o->harf[i] = (uint8_t)c;
    if ((size_t)i + 1u > o->harf_boy) o->harf_boy = (size_t)i + 1u;
}
static K _dl(O *o, K b, K l) {
    if (b < 0 || l < 0 || (size_t)b > o->harf_boy || (size_t)l > o->harf_boy - (size_t)b) {
        o->durum_kod = 6;
        return 0;
    }
    memmove(o->harf, o->harf + b, (size_t)l);
    o->harf_boy = (size_t)l;
    return l;
}
static void _go(O *o, K x) {
    if (o->gonder_adet >= 256u) { o->durum_kod = 6; return; }
    o->gonder[o->gonder_adet++] = x;
}
static void _em(O *o, K x) {
    if (o->emir_adet >= 256u) { o->durum_kod = 6; return; }
    o->emir[o->emir_adet++] = x;
}
static K _sl(K a, K b) { return (b >= 0 && b < 64) ? (K)((uint64_t)a << (int)b) : 0; }
static K _sr(K a, K b) { return (b >= 0 && b < 64) ? (K)((uint64_t)a >> (int)b) : 0; }

#define P(x) s[sp++] = (K)(x);
#define B(e) { K b = s[--sp], a = s[--sp]; s[sp++] = (e); }
#define E if (o->durum_kod) { o->karar = -1; return 6; }
#define F if (o->durum_kod) { o->karar = -1; return 0; }
#define O1 B(_ek(a,b,o))
#define O2 B(_ex(a,b,o))
#define O3 B(_cp(a,b,o))
#define O4 B(_bl(a,b,o))
#define O5 B(_kl(a,b,o))
#define O6 s[sp-1]=-s[sp-1];
#define O7 B(a==b)
#define O8 B(a<b)
#define O9 B(a>b)
#define OA B(a&&b)
#define OB B(a||b)
#define OC s[sp-1]=!s[sp-1];
#define OD B(a&b)
#define OE B(a|b)
#define OF B(a^b)
#define OG s[sp-1]=~s[sp-1];
#define OH B(_sl(a,b))
#define OI B(_sr(a,b))
#define OJ s[sp-1]=INT64_C(0);
#define OK s[sp-1]=_br(m,s[sp-1],o);
#define OL {K x=s[--sp],i=s[--sp];_bw(m,i,x,o);}
#define OM s[sp-1]=_hr(o,s[sp-1]);
#define ON {K c=s[--sp],i=s[--sp];_hw(o,i,c);}
#define OO P(o->harf_boy)
#define OP B(_dl(o,a,b))
#define OQ P(o->durum_no)
#define OR o->durum_no=s[--sp];
#define OS _go(o,s[--sp]);
#define OT _em(o,s[--sp]);
#define OU B(a<b?a:b)
#define OV B(a>b?a:b)
#define OW B(a<b?-1:(a>b?1:0))
#define OX B(a<b?0:a)
#define OY B(a<b?a:b)
#define OZ {K y=s[--sp],d=s[--sp],k=s[--sp];s[sp++]=k?d:y;}
#define K30 o->durum_kod=6;o->karar=-1;return 6;
#define K31 o->durum_kod=6;o->karar=-1;return 0;
#define K43 ){K v[128]={0},s[64]={0};int sp=0;(void)v;(void)s;(void)sp;(void)m;(void)o;
#define K73 sp--;
#define K77 return 0;}
#define K62 {K _r=s[--sp];
#define K63 return _r;}
#define K53 if(s[--sp]){
#define K54 }else{
#define K72 );}
#define K44 );
#define _FH(n) static K _f##n(O*o,K*m
#define _PR(n) ,K p##n
#define _PL(n) v[n]=p##n;
#define _VR(n) P(v[n])
#define _VW(n) v[n]=s[--sp];
#define _VA(n) K a##n=s[--sp];
#define _FC(n) s[sp++]=_f##n(o,m
#define _FA(n) ,a##n
#define _LP(n) while(v[n]>0){v[n]--;
#define _GI(n) if(!bas||bn<=n)
#define _ZR(n) v[n]=0;

#define OZ_ANA_AC \
int tore_cekirdek_calistir(const ToreGirdi *in, O *o) { \
    if (!o) return 1; \
    o->gonder_adet = 0u; \
    o->emir_adet = 0u; \
    o->harf_boy = 0u; \
    o->durum_no = 0; \
    o->karar = 0; \
    o->durum_kod = 0; \
    K v[128] = {0}, s[64] = {0}, m[16384] = {0}; \
    int sp = 0; \
    const K *bas = in ? in->baslangic : 0; \
    size_t bn = in ? in->baslangic_adet : 0; \
    if (bas) { size_t n = bn < 128u ? bn : 128u; for (size_t i = 0; i < n; i++) v[i] = bas[i]; } \
    if (in && in->girdi_harf && in->girdi_harf_boy) { \
        if (in->girdi_harf_boy > 65536u) { o->durum_kod = 6; o->karar = -1; return 6; } \
        memcpy(o->harf, in->girdi_harf, in->girdi_harf_boy); \
        o->harf_boy = in->girdi_harf_boy; \
    } \
    (void)v; (void)s; (void)sp; (void)m; (void)bas; (void)bn; \
    (void)_ek; (void)_ex; (void)_cp; (void)_bl; (void)_kl; (void)_br; (void)_bw; \
    (void)_hr; (void)_hw; (void)_dl; (void)_go; (void)_em; (void)_sl; (void)_sr;

#define OZ_ANA_KAPA \
    o->karar = 1; \
    return 0; \
} \
int tore_calistir(const K *b, size_t n, O *o) { \
    ToreGirdi g; \
    memset(&g, 0, sizeof(g)); \
    g.baslangic = b; \
    g.baslangic_adet = n; \
    return tore_cekirdek_calistir(&g, o); \
}

#endif /* OZ_KABUK_ONLY */

#endif /* OZ_RT_H */
