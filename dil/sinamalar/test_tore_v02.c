#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L
#include "tore_derleyici.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static int derle_kontrol(const char *kod, int bek_durum, ToreDerleSonuc *out_opt) {
    ToreDerleSonuc r;
    int rc = tore_derle_metin(kod, strlen(kod), &r);
    int ok = (rc == bek_durum && r.hata_kod == bek_durum);
    if (ok && bek_durum == 0) ok = (r.c99 != NULL && r.c99_boy > 0u);
    if (ok && bek_durum != 0) ok = (r.c99 == NULL && r.hata_satir >= 1u && r.hata_sutun >= 1u);
    if (!ok) {
        fprintf(stderr, "FAIL derle: rc=%d (bek=%d) sat=%u sut=%u msg=%s\n",
                rc, bek_durum, (unsigned)r.hata_satir, (unsigned)r.hata_sutun, r.hata_mesaj);
        tore_derle_serbest(&r);
        return 0;
    }
    if (out_opt) *out_opt = r;
    else tore_derle_serbest(&r);
    return 1;
}

static int proc_calistir(char *const argv[]) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    int st = 0;
    if (waitpid(pid, &st, 0) < 0) return -1;
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : -1;
}

static int calistir_c99(const char *kod, const char *ana_govde) {
    ToreDerleSonuc r;
    if (!derle_kontrol(kod, 0, &r)) return 0;
    FILE *fp = fopen("/tmp/tore_v01_gen.c", "wb");
    if (!fp) { tore_derle_serbest(&r); return 0; }
    fwrite(r.c99, 1u, r.c99_boy, fp);
    fputs("\n", fp);
    fputs(ana_govde, fp);
    fclose(fp);
    tore_derle_serbest(&r);

    char *cc_args[] = { "cc", "-std=c99", "-O2", "-Wall", "-Wextra", "-Werror",
                        "-o", "/tmp/tore_v01_gen", "/tmp/tore_v01_gen.c", NULL };
    char *run_args[] = { "/tmp/tore_v01_gen", NULL };
    int ok = (proc_calistir(cc_args) == 0 && proc_calistir(run_args) == 0);
    remove("/tmp/tore_v01_gen.c");
    remove("/tmp/tore_v01_gen");
    return ok;
}

static char *dosya_oku_tam(const char *yol) {
    FILE *fp = fopen(yol, "rb");
    if (!fp) return NULL;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    if (sz < 0) { fclose(fp); return NULL; }
    rewind(fp);
    char *b = (char *)calloc(1u, (size_t)sz + 1u);
    if (!b) { fclose(fp); return NULL; }
    if (sz > 0) {
        size_t okunan = fread(b, 1u, (size_t)sz, fp);
        if (okunan != (size_t)sz) { free(b); fclose(fp); return NULL; }
    }
    fclose(fp);
    return b;
}

int main(void) {
    /* 1. Bilesik aritmetik ve parantez */
    const char *t1 = "töre\n(((3 5 ekle) 4 çarp) 2 eksilt) -> r\nr gönder\nbitir\n";
    if (!calistir_c99(t1,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==1&&p->gonder[0]==30);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 1\n"); return 1;
    }
    printf("PASS 1: Bilesik aritmetik\n");

    /* 2. ise / yoksa */
    const char *t2 = "töre\ngirdi x sayı 5\n(x 3 büyük) ise\n  11 gönder\nyoksa\n  22 gönder\nbitir\nbitir\n";
    if (!calistir_c99(t2,
        "#include <stdlib.h>\nint main(void){int64_t b[1]={2};ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder[0]==11&&tore_calistir(b,1,p)==0&&p->gonder[0]==22);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 2\n"); return 2;
    }
    printf("PASS 2: ise/yoksa\n");

    /* 3. yinele */
    const char *t3 = "töre\n0 -> t\n6 -> n\nn yinele\n  (t n ekle) -> t\nbitir\nt gönder\nbitir\n";
    if (!calistir_c99(t3,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==1&&p->gonder[0]==15);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 3\n"); return 3;
    }
    printf("PASS 3: yinele dongusu\n");

    /* 4. Ozyinelemeli islev */
    const char *t4 =
        "töre\nişlev fakt(n: sayı) -> sayı\n  (n 2 küçük) ise\n    1 dön\n  bitir\n"
        "  (n ((n 1 eksilt) fakt çağır) çarp) dön\nbitir\n5 fakt çağır -> r\nr gönder\nbitir\n";
    if (!calistir_c99(t4,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==1&&p->gonder[0]==120);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 4\n"); return 4;
    }
    printf("PASS 4: Ozyinelemeli fakt(5)=120\n");

    /* 5. UTF-8 metin ve suz */
    const char *t5 =
        "töre\n\"töre\" -> m\nboy_oku -> mb\nmb gönder\n"
        "[2, 3, 4] -> d1\n[5, 6, 7] -> d2\nd1 d2 3 süz -> ic\nic gönder\nbitir\n";
    if (!calistir_c99(t5,
        "#include <stdlib.h>\n#include <string.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==5&&p->gonder[1]==56&&p->harf_boy==5&&memcmp(p->harf,\"töre\",5)==0);"
        "free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 5\n"); return 5;
    }
    printf("PASS 5: UTF-8 metin ve suz=56\n");

    /* 6. maskele/onayla ve otomatik sir sifirlama */
    const char *t6 =
        "töre\ngirdi s sır 42\ngirdi v veri 10\ns maskele -> ms\nms gönder\n"
        "v onayla -> ov\nov emir\n7 durum_geç\nbitir\n";
    if (!calistir_c99(t6,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->durum_no==7&&p->gonder_adet==1&&p->gonder[0]==0&&p->emir_adet==1&&p->emir[0]==10&&p->koltuk[0]==0);"
        "free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 6\n"); return 6;
    }
    printf("PASS 6: maskele/onayla ve sir sifirlama\n");

    /* 7..11 Guvenlik redleri */
    if (!derle_kontrol("töre\ngirdi s sır 7\ns gönder\nbitir\n", 3, NULL)) return 7;
    printf("PASS 7: Maskesiz sir -> gonder (3)\n");
    if (!derle_kontrol("töre\ngirdi v veri 7\nv emir\nbitir\n", 4, NULL)) return 8;
    printf("PASS 8: Onaysiz veri -> emir (4)\n");
    if (!derle_kontrol("töre\ngirdi s sır 7\ngirdi k sayı 1\n(k 1 eş) ise\n  s maskele -> s\nbitir\ns gönder\nbitir\n", 3, NULL)) return 9;
    printf("PASS 9: Dal ici maskeleme yalitimi (3)\n");
    if (!derle_kontrol("töre\nişlev f(a: sayı) -> sayı\n  a dön\nbitir\ngirdi s sır 9\ns f çağır -> x\nx gönder\nbitir\n", 3, NULL)) return 10;
    printf("PASS 10: Islev uzerinden sir bulasmasi (3)\n");
    if (!derle_kontrol("töre\ngirdi s sır 65\n0 s harf_yaz\n0 harf_oku -> x\nx gönder\nbitir\n", 3, NULL)) return 11;
    printf("PASS 11: harf tamponu sir bulasmasi (3)\n");

    /* 12. Determinizm */
    ToreDerleSonuc a, b;
    if (!derle_kontrol(t6, 0, &a) || !derle_kontrol(t6, 0, &b) ||
        a.c99_boy != b.c99_boy || memcmp(a.c99, b.c99, a.c99_boy) != 0) {
        tore_derle_serbest(&a); tore_derle_serbest(&b); return 12;
    }
    tore_derle_serbest(&a); tore_derle_serbest(&b);
    printf("PASS 12: Deterministik cift derleme\n");

    /* 13. yapi + sir alan sifirlama */
    const char *t13 =
        "töre\nyapı Kayıt\n  sayı_alan: sayı\n  mahrem_alan: sır\nbitir\n"
        "girdi gs sır 42\nKayıt yapı_kur -> k\n"
        "k sayı_alan 19 alan_yaz\nk mahrem_alan gs alan_yaz\n"
        "k sayı_alan alan_oku -> x\nx gönder\n(k mahrem_alan alan_oku) maskele -> mx\nmx gönder\nbitir\n";
    ToreDerleSonuc o13;
    if (!derle_kontrol(t13, 0, &o13) || strstr(o13.c99, "((volatile int64_t*)bellek)[bi]=0;") == NULL) {
        tore_derle_serbest(&o13); return 13;
    }
    tore_derle_serbest(&o13);
    if (!calistir_c99(t13,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==19&&p->gonder[1]==0);free(p);return ok?0:1;}\n")) {
        return 13;
    }
    printf("PASS 13: yapi + sir alan sifirlama\n");

    /* 14. yapi IFC redleri */
    if (!derle_kontrol("töre\nyapı Kayıt\n  acik: sayı\nbitir\ngirdi s sır 9\nKayıt yapı_kur -> k\nk acik s alan_yaz\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre\nyapı Kayıt\n  mahrem: sır\nbitir\ngirdi s sır 9\nKayıt yapı_kur -> k\nk mahrem s alan_yaz\n(k mahrem alan_oku) gönder\nbitir\n", 3, NULL)) {
        return 14;
    }
    printf("PASS 14: yapi IFC redleri (3)\n");

    /* 15. bayt_alan 65536 B */
    const char *t15 =
        "töre\nbayt_alan 65536\n50000 77 bayt_yaz\n50000 bayt_oku -> b\nb gönder\nbayt_boy -> n\nn gönder\nbitir\n";
    if (!calistir_c99(t15,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==77&&p->gonder[1]==65536);free(p);return ok?0:1;}\n")) {
        return 15;
    }
    printf("PASS 15: bayt_alan 65536 B\n");

    /* 16. bayt_alan sir bulasmasi ve volatile sifirlama */
    ToreDerleSonuc o16;
    if (!derle_kontrol("töre\nbayt_alan 65536\ngirdi s sır 55\n100 s bayt_yaz\n100 bayt_oku -> x\nx gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre\nbayt_alan 65536\ngirdi s sır 55\n100 s bayt_yaz\n(100 bayt_oku) maskele -> mx\nmx gönder\nbitir\n", 0, &o16) ||
        strstr(o16.c99, "((volatile uint8_t*)tore_bayt)[bi]=0u") == NULL) {
        return 16;
    }
    tore_derle_serbest(&o16);
    printf("PASS 16: bayt_alan sir engeli ve volatile sifirlama\n");

    /* 17. FFI */
    const char *t17 =
        "töre\ndış c_topla(a: sayı, b: sayı) -> sayı\ndış c_onay_ekle(x: onaylı) -> sayı\n"
        "girdi v veri 10\nv onayla -> ov\n1 2 c_topla dış_çağır\n14 28 c_topla dış_çağır -> t\nt gönder\n"
        "ov c_onay_ekle dış_çağır -> u\nu gönder\nbitir\n";
    if (!calistir_c99(t17,
        "#include <stdlib.h>\nint64_t c_topla(int64_t a,int64_t b){return a+b;}\n"
        "int64_t c_onay_ekle(int64_t x){return x+5;}\n"
        "int main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==42&&p->gonder[1]==15);free(p);return ok?0:1;}\n")) {
        return 17;
    }
    printf("PASS 17: Guvenli C99 FFI\n");

    /* 18. FFI IFC redleri */
    if (!derle_kontrol("töre\ndış c_al(a: sayı) -> sayı\ngirdi s sır 7\ns c_al dış_çağır -> x\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre\ndış c_onay(x: onaylı) -> sayı\ngirdi v veri 7\nv c_onay dış_çağır -> x\nbitir\n", 4, NULL)) {
        return 18;
    }
    printf("PASS 18: FFI IFC redleri (3, 4)\n");

    /* 19. Kesin satir:sutun raporlamasi */
    ToreDerleSonuc e1, e2;
    if (!derle_kontrol("töre\n\ngirdi s sır 1\n   s gönder\nbitir\n", 3, &e1) || e1.hata_satir != 4u || e1.hata_sutun != 6u) {
        fprintf(stderr, "FAIL 19a: sat=%u sut=%u\n", (unsigned)e1.hata_satir, (unsigned)e1.hata_sutun);
        return 19;
    }
    if (!derle_kontrol("töre\ngirdi v veri 5\nv emir\nbitir\n", 4, &e2) || e2.hata_satir != 3u || e2.hata_sutun != 3u) {
        fprintf(stderr, "FAIL 19b: sat=%u sut=%u\n", (unsigned)e2.hata_satir, (unsigned)e2.hata_sutun);
        return 19;
    }
    printf("PASS 19: Kesin satir:sutun tanisi (4:6, 3:3)\n");

    /* 20. ajan_koruma.töre uctan uca */
    char *ajan = dosya_oku_tam("ornekler/ajan_koruma.töre");
    if (!ajan || !calistir_c99(ajan,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->durum_no==1&&p->gonder_adet==1&&p->gonder[0]==0&&"
        "p->emir_adet==1&&p->emir[0]==2026&&p->koltuk[0]==0);free(p);return ok?0:1;}\n")) {
        free(ajan);
        fprintf(stderr, "FAIL 20\n"); return 20;
    }
    free(ajan);
    printf("PASS 20: ajan_koruma.töre uctan uca\n");

    /* 21. yapi_ve_ffi.töre uctan uca */
    char *yapi = dosya_oku_tam("ornekler/yapi_ve_ffi.töre");
    if (!yapi || !calistir_c99(yapi,
        "#include <stdlib.h>\nint64_t c_kontrol(int64_t a,int64_t b){return a+b;}\n"
        "int main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->durum_no==1&&p->gonder[0]==193&&p->gonder[1]==128&&p->emir[0]==7);"
        "free(p);return ok?0:1;}\n")) {
        free(yapi);
        fprintf(stderr, "FAIL 21\n"); return 21;
    }
    free(yapi);
    printf("PASS 21: yapi_ve_ffi.töre uctan uca\n");

    /* 22. CLI --denetle ve --ikili duman testi */
    char *cli_den[] = { "./tore", "--denetle", "ornekler/guvenlik_tam.töre", NULL };
    char *cli_iki[] = { "./tore", "--ikili", "ornekler/faktoriyel.töre", "/tmp/tore_v01_cli_fakt", NULL };
    char *cli_run[] = { "/tmp/tore_v01_cli_fakt", NULL };
    if (proc_calistir(cli_den) != 0 || proc_calistir(cli_iki) != 0 || proc_calistir(cli_run) != 0) {
        remove("/tmp/tore_v01_cli_fakt");
        fprintf(stderr, "FAIL 22\n"); return 22;
    }
    remove("/tmp/tore_v01_cli_fakt");
    printf("PASS 22: CLI --denetle ve --ikili (execvp)\n");

    /* 23. coklu_ajan_ifc.töre uctan uca */
    char *cifc = dosya_oku_tam("ornekler/coklu_ajan_ifc.töre");
    if (!cifc || !calistir_c99(cifc,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->durum_no==1&&p->gonder_adet==3&&"
        "p->gonder[0]==3&&p->gonder[1]==1&&p->gonder[2]==0&&"
        "p->emir_adet==1&&p->emir[0]==404&&p->koltuk[0]==0);free(p);return ok?0:1;}\n")) {
        free(cifc);
        fprintf(stderr, "FAIL 23\n"); return 23;
    }
    free(cifc);
    printf("PASS 23: coklu_ajan_ifc.töre uctan uca\n");

    /* 24. Coklu-ajan IFC negatif derleme redleri */
    if (!derle_kontrol(
            "töre 2\nyapı Z\n  komut: onaylı\nbitir\ngirdi v veri 5\nZ yapı_kur -> z\nz komut v alan_yaz\nbitir\n", 4, NULL) ||
        !derle_kontrol(
            "töre 2\nişlev kapi(komut: onaylı) -> sayı\n  komut dön\nbitir\ngirdi v veri 5\nv kapi çağır -> x\nbitir\n", 4, NULL) ||
        !derle_kontrol(
            "töre 2\nyapı Z\n  acik: sayı\n  anahtar: sır\nbitir\ngirdi s sır 9\nZ yapı_kur -> z\nz acik s alan_yaz\nbitir\n", 3, NULL) ||
        !derle_kontrol(
            "töre 2\nyapı Z\n  anahtar: sır\nbitir\ngirdi s sır 9\nZ yapı_kur -> z\nz anahtar s alan_yaz\n(z anahtar alan_oku) gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 24\n"); return 24;
    }
    printf("PASS 24: Coklu-ajan IFC negatif redleri (3, 4)\n");

    /* 25. politika_kirasi.töre uctan uca */
    char *pkira = dosya_oku_tam("ornekler/politika_kirasi.töre");
    if (!pkira || !calistir_c99(pkira,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "const int64_t bek[7]={1,0,2,2,2,2,0};int ok=(tore_calistir(0,0,p)==0&&p->durum_no==1&&p->gonder_adet==7);"
        "for(size_t i=0;ok&&i<7;i++){if(p->gonder[i]!=bek[i])ok=0;}free(p);return ok?0:1;}\n")) {
        free(pkira);
        fprintf(stderr, "FAIL 25\n"); return 25;
    }
    free(pkira);
    printf("PASS 25: politika_kirasi.töre uctan uca (7/7)\n");

    /* 26. Yeni ornekler CLI --denetle */
    char *cli_cifc[] = { "./tore", "--denetle", "ornekler/coklu_ajan_ifc.töre", NULL };
    char *cli_kira[] = { "./tore", "--denetle", "ornekler/politika_kirasi.töre", NULL };
    if (proc_calistir(cli_cifc) != 0 || proc_calistir(cli_kira) != 0) {
        fprintf(stderr, "FAIL 26\n"); return 26;
    }
    printf("PASS 26: Yeni ornekler CLI --denetle\n");

    /* 27. daralt / genislet / tart / esik / sec + IFC sir reddi */
    const char *t27 =
        "töre 2\n"
        "9 4 daralt -> d1\n"
        "9 4 genişlet -> d2\n"
        "4 9 tart -> d3\n"
        "3 5 eşik -> d4\n"
        "8 5 eşik -> d5\n"
        "1 11 22 seç -> d6\n"
        "0 11 22 seç -> d7\n"
        "d1 gönder\nd2 gönder\nd3 gönder\nd4 gönder\nd5 gönder\nd6 gönder\nd7 gönder\n"
        "bitir\n";
    if (!calistir_c99(t27,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "const int64_t bek[7]={4,9,-1,0,8,11,22};int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==7);"
        "for(size_t i=0;ok&&i<7;i++){if(p->gonder[i]!=bek[i])ok=0;}free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 27a\n"); return 27;
    }
    if (!derle_kontrol("töre 2\ngirdi s sır 9\n1 s 2 seç -> x\nx gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 27b\n"); return 27;
    }
    printf("PASS 27: daralt/genislet/tart/esik/sec ve sec IFC (3)\n");

    /* 28. iken + dur + dal yalitimi + dongu disi dur reddi */
    const char *t28 =
        "töre 2\n"
        "0 -> say\n"
        "0 -> toplam\n"
        "(say 10 küçük) iken\n"
        "  (say 1 ekle) -> say\n"
        "  (toplam say ekle) -> toplam\n"
        "  (say 5 eş) ise\n"
        "    dur\n"
        "  bitir\n"
        "bitir\n"
        "toplam gönder\nsay gönder\n"
        "bitir\n";
    if (!calistir_c99(t28,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==15&&p->gonder[1]==5);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 28a\n"); return 28;
    }
    if (!derle_kontrol("töre 2\ngirdi s sır 7\n1 -> k\n(k 1 eş) iken\n  s maskele -> s\n  dur\nbitir\ns gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ndur\nbitir\n", 1, NULL)) {
        fprintf(stderr, "FAIL 28b\n"); return 28;
    }
    printf("PASS 28: iken/dur, IFC yalitimi (3) ve dongu disi dur reddi (1)\n");

    /* 29. kullan coklu dosya + tekillestirme + dongusel + yol kacisi redleri */
    {
        FILE *fm;
        fm = fopen("/tmp/tore_v02_mod_a.töre", "wb");
        if (!fm) return 29;
        fputs("töre 2\nişlev mod_carp(x: sayı) -> sayı\n  (x 3 çarp) dön\nbitir\nbitir\n", fm);
        fclose(fm);

        fm = fopen("/tmp/tore_v02_mod_main.töre", "wb");
        if (!fm) return 29;
        fputs("töre 2\nkullan \"tore_v02_mod_a.töre\"\nkullan \"tore_v02_mod_a.töre\"\n7 mod_carp çağır -> r\nr gönder\nbitir\n", fm);
        fclose(fm);

        fm = fopen("/tmp/tore_v02_mod_cyc1.töre", "wb");
        if (!fm) return 29;
        fputs("töre 2\nkullan \"tore_v02_mod_cyc2.töre\"\nbitir\n", fm);
        fclose(fm);

        fm = fopen("/tmp/tore_v02_mod_cyc2.töre", "wb");
        if (!fm) return 29;
        fputs("töre 2\nkullan \"tore_v02_mod_cyc1.töre\"\nbitir\n", fm);
        fclose(fm);

        fm = fopen("/tmp/tore_v02_mod_esc.töre", "wb");
        if (!fm) return 29;
        fputs("töre 2\nkullan \"../gizli.töre\"\nbitir\n", fm);
        fclose(fm);

        ToreDerleSonuc rm = {0}, rc1 = {0}, re1 = {0};
        int ok = (tore_derle_dosya("/tmp/tore_v02_mod_main.töre", &rm) == 0 &&
                  tore_derle_dosya("/tmp/tore_v02_mod_cyc1.töre", &rc1) == TORE_HATA_SINIR &&
                  tore_derle_dosya("/tmp/tore_v02_mod_esc.töre", &re1) == TORE_HATA_SINIR);
        tore_derle_serbest(&rm);
        tore_derle_serbest(&rc1);
        tore_derle_serbest(&re1);
        remove("/tmp/tore_v02_mod_a.töre");
        remove("/tmp/tore_v02_mod_main.töre");
        remove("/tmp/tore_v02_mod_cyc1.töre");
        remove("/tmp/tore_v02_mod_cyc2.töre");
        remove("/tmp/tore_v02_mod_esc.töre");
        if (!ok) {
            fprintf(stderr, "FAIL 29\n"); return 29;
        }
    }
    printf("PASS 29: kullan modul, tekillestirme, dongu ve ../ redleri (2)\n");

    /* 30. fabrika_nabiz.töre --calistir --std uctan uca */
    char *cli_fab[] = { "./tore", "--calistir", "ornekler/fabrika_nabiz.töre", "--std", NULL };
    if (proc_calistir(cli_fab) != 0) {
        fprintf(stderr, "FAIL 30\n"); return 30;
    }
    printf("PASS 30: fabrika_nabiz.töre --calistir --std (yerel standart kopru)\n");

    /* 31. trit5_kodla / trit5_coz / trit5_tuzak / trit5_tart */
    const char *t31 =
        "töre 2\n"
        "[1, 0, -1, 0, 1] -> p1\n"
        "p1 trit5_kodla -> b1\n"
        "b1 gönder\n"
        "(b1 0 trit5_çöz) gönder\n"
        "(b1 2 trit5_çöz) gönder\n"
        "(b1 4 trit5_çöz) gönder\n"
        "(b1 trit5_tuzak) gönder\n"
        "(243 trit5_tuzak) gönder\n"
        "(b1 trit5_tart) gönder\n"
        "(0 trit5_tart) gönder\n"
        "(121 trit5_tart) gönder\n"
        "(242 trit5_tart) gönder\n"
        "(243 trit5_tart) gönder\n"
        "bitir\n";
    if (!calistir_c99(t31,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "const int64_t bek[11]={194,1,-1,1,0,1,1,-1,0,1,-1};"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==11);"
        "for(size_t i=0;ok&&i<11;i++){if(p->gonder[i]!=bek[i])ok=0;}free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 31a\n"); return 31;
    }
    if (!calistir_c99("töre 2\n(243 0 trit5_çöz) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6&&p->karar==-1);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 31b\n"); return 31;
    }
    printf("PASS 31: trit5_kodla/coz/tuzak/tart ve tuzak reddi\n");

    /* 32. ozetle (SHA-256 NIST vektorleri) + dizi_kiyas + IFC sir reddi */
    const char *t32 =
        "töre 2\n"
        "\"abc\" -> met\n"
        "(0 0 özetle) gönder\n"
        "(met 3 özetle) gönder\n"
        "[10, 20, 30] -> a1\n"
        "[10, 20, 30] -> a2\n"
        "[10, 99, 30] -> a3\n"
        "(a1 a2 3 dizi_kıyas) gönder\n"
        "(a1 a3 3 dizi_kıyas) gönder\n"
        "bitir\n";
    if (!calistir_c99(t32,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int64_t h0=(int64_t)UINT64_C(0xe3b0c44298fc1c14);"
        "int64_t h1=(int64_t)UINT64_C(0xba7816bf8f01cfea);"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==4&&p->gonder[0]==h0&&p->gonder[1]==h1&&p->gonder[2]==1&&p->gonder[3]==0);"
        "free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 32a\n"); return 32;
    }
    if (!derle_kontrol("töre 2\ngirdi s sır 5\n[s, 1] -> d1\n[5, 1] -> d2\n(d1 d2 2 dizi_kıyas) gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 5\n0 s harf_yaz\n(0 1 özetle) gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 32b\n"); return 32;
    }
    printf("PASS 32: ozetle (SHA-256), dizi_kiyas ve IFC sir reddi (3)\n");

    /* 33. engel / tuzak / yasa / olc / uzlas */
    if (!calistir_c99("töre 2\nyasa\n1 -> ok\nok gönder\nengel\n2 gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6&&p->karar==-1&&p->gonder_adet==1&&p->gonder[0]==1);"
        "free(p);return ok?0:1;}\n") ||
        !calistir_c99("töre 2\ntuzak\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==7&&p->durum_kod==7&&p->karar==-1);"
        "free(p);return ok?0:1;}\n") ||
        !calistir_c99("töre 2\ngirdi s sır 1\ngirdi v veri 2\n5 -> n\n(v onayla) -> o\n"
                      "(n n ölç) gönder\n(n o ölç) gönder\n(n v ölç) gönder\n(n s ölç) gönder\n"
                      "(9 4 uzlaş) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "const int64_t bek[5]={0,1,2,3,4};int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==5);"
        "for(size_t i=0;ok&&i<5;i++){if(p->gonder[i]!=bek[i])ok=0;}free(p);return ok?0:1;}\n") ||
        !derle_kontrol("töre 2\ngirdi s sır 1\n(s 2 uzlaş) gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 33\n"); return 33;
    }
    printf("PASS 33: engel/tuzak/yasa/olc/uzlas ve uzlas IFC (3)\n");

    /* 34. yukle / kopyala / takas / sifirla ve dal yalitimi */
    if (!calistir_c99("töre 2\n10 yükle -> a\n20 kopyala -> b\na b takas\na gönder\nb gönder\na sıfırla\na gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==3&&p->gonder[0]==20&&p->gonder[1]==10&&p->gonder[2]==0);"
        "free(p);return ok?0:1;}\n") ||
        !derle_kontrol("töre 2\ngirdi s sır 9\n1 -> a\ns a takas\na gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 9\n1 ise\n  s sıfırla\nbitir\ns gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 34\n"); return 34;
    }
    printf("PASS 34: yukle/kopyala/takas/sifirla ve IFC dal yalitimi (3)\n");

    /* 35. tut / geri ve sir geri-donus reddi */
    if (!calistir_c99("töre 2\n42 -> x\nx tut\n99 -> x\nx gönder\ngeri\nx gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==99&&p->gonder[1]==42);"
        "free(p);return ok?0:1;}\n") ||
        !derle_kontrol("töre 2\ngirdi s sır 7\ns tut\n0 -> s\ngeri\ns gönder\nbitir\n", 3, NULL) ||
        !calistir_c99("töre 2\n5 -> x\nx tut\ngeri\ngeri\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 35\n"); return 35;
    }
    printf("PASS 35: tut/geri, alt-tasma trap ve sir geri-donus reddi (3)\n");

    /* 36. yigina_koy / yigindan_al ve sir bulasmasi */
    if (!calistir_c99("töre 2\n11 yığına_koy\n22 yığına_koy\nyığından_al gönder\nyığından_al gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==2&&p->gonder[0]==22&&p->gonder[1]==11);"
        "free(p);return ok?0:1;}\n") ||
        !calistir_c99("töre 2\nyığından_al gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6);free(p);return ok?0:1;}\n") ||
        !derle_kontrol("töre 2\ngirdi s sır 9\ns yığına_koy\nyığından_al gönder\nbitir\n", 3, NULL)) {
        fprintf(stderr, "FAIL 36\n"); return 36;
    }
    printf("PASS 36: yigina_koy/yigindan_al LIFO, trap ve sir reddi (3)\n");

    /* 37. birlestir / tablo_bak ve sinir trap */
    if (!calistir_c99("töre 2\n65 birleştir\n(66 tablo_bak) birleştir -> boy\nboy gönder\n(0 harf_oku) gönder\n(1 harf_oku) gönder\n(65 tablo_bak) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==4&&p->gonder[0]==2&&p->gonder[1]==65&&p->gonder[2]==98&&p->gonder[3]==97);"
        "free(p);return ok?0:1;}\n") ||
        !calistir_c99("töre 2\n(256 tablo_bak) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 37\n"); return 37;
    }
    printf("PASS 37: birlestir/tablo_bak ve sinir trap\n");

    /* 38. atla (kosullu/yalin) + taint birlesimi + girdi_oku */
    const char *t38 =
        "töre 2\n"
        "0 -> say\n"
        "0 -> top\n"
        "(say 5 küçük) iken\n"
        "  (say 1 ekle) -> say\n"
        "  (say 3 eş) atla\n"
        "  (top say ekle) -> top\n"
        "bitir\n"
        "top gönder\n"
        "girdi_oku -> g1\n"
        "g1 onayla -> og1\n"
        "og1 emir\n"
        "bitir\n";
    if (!calistir_c99(t38,
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "const int64_t gi[1]={77};int ok=(tore_calistir(gi,1,p)==0&&p->gonder[0]==12&&p->emir[0]==77);"
        "free(p);return ok?0:1;}\n") ||
        !derle_kontrol("töre 2\natla\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 5\n1 -> k\n(k 1 eş) iken\n  s maskele -> s\n  atla\nbitir\ns gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ngirdi_oku -> v\nv emir\nbitir\n", 4, NULL)) {
        fprintf(stderr, "FAIL 38\n"); return 38;
    }
    printf("PASS 38: atla, taint birlesimi (3), girdi_oku ve veri->emir (4)\n");

    /* 39. maskele iki farkli sir icin ayni sabit 0 ciktisini verir */
    if (!calistir_c99("töre 2\ngirdi s sır 7\n(s maskele) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){int64_t a[1]={7},b[1]={918273};"
        "ToreProgSonuc *p1=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "ToreProgSonuc *p2=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(a,1,p1)==0&&tore_calistir(b,1,p2)==0&&"
        "p1->gonder_adet==1&&p2->gonder_adet==1&&p1->gonder[0]==0&&p2->gonder[0]==0);"
        "free(p1);free(p2);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 39\n"); return 39;
    }
    printf("PASS 39: maskele sabit 0 ve ayirt edilemezlik\n");

    /* 40. dilimle ve metin_isle taint yayilimi */
    if (!derle_kontrol("töre 2\ngirdi s sır 2\n\"abcd\" -> m\n0 s dilimle -> dl\nboy_oku gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ngirdi v veri 2\n\"abcd\" -> m\n0 v dilimle -> dl\nboy_oku emir\nbitir\n", 4, NULL) ||
        !derle_kontrol("töre 2\ngirdi v veri 65\n0 v harf_yaz\n\"x\" -> m\nm emir\nbitir\n", 4, NULL)) {
        fprintf(stderr, "FAIL 40\n"); return 40;
    }
    printf("PASS 40: dilimle ve metin_isle IFC redleri (3, 4)\n");

    /* 41. ham bellek_yaz -> alan_oku taint yayilimi ve temiz yapi ikizi */
    if (!derle_kontrol("töre 2\nyapı Z\n  g: sır\n  n: sayı\nbitir\ngirdi s sır 7\nZ yapı_kur -> z\nz s bellek_yaz\n(z n alan_oku) gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\n  n: sayı\nbitir\ngirdi v veri 7\nZ yapı_kur -> z\nz v bellek_yaz\n(z n alan_oku) emir\nbitir\n", 4, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\n  n: sayı\nbitir\ngirdi s sır 7\nZ yapı_kur -> z\nz g s alan_yaz\nz n 5 alan_yaz\n(z n alan_oku) gönder\nbitir\n", 0, NULL)) {
        fprintf(stderr, "FAIL 41\n"); return 41;
    }
    printf("PASS 41: ham bellek_yaz -> alan_oku IFC redleri ve temiz yapi ikizi\n");

    /* 42. dongu, islevler arasi bellek, yapi ve siki parametre denetimi */
    if (!derle_kontrol("töre 2\ngirdi s sır 7\n0 -> a\n0 -> b\n0 -> c\n5 -> n\nn yinele\n  c gönder\n  b -> c\n  a -> b\n  s -> a\nbitir\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nişlev f(i: sayı) -> sayı\n  (i bellek_oku) gönder\n  0 dön\nbitir\ngirdi s sır 7\n40 s bellek_yaz\n40 f çağır -> x\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\n  n: sayı\nbitir\ngirdi v veri 7\nZ yapı_kur -> z\nz n v alan_yaz\n(z n alan_oku) emir\nbitir\n", 4, NULL) ||
        !derle_kontrol("töre 2\nişlev g(a: sayı) -> sayı\n  a emir\n  0 dön\nbitir\nişlev f(a: veri) -> sayı\n  (a g çağır) dön\nbitir\ngirdi v veri 7\nv f çağır -> x\nbitir\n", 4, NULL)) {
        fprintf(stderr, "FAIL 42\n"); return 42;
    }
    printf("PASS 42: dongu sabit noktasi, islevler arasi bellek, yapi ve siki parametre\n");

    /* 43. Tekli isleclerde yapi_id temizleme ve (x degil) tut yuva guvenligi */
    if (!derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\nZ yapı_kur -> z\nz g s alan_yaz\n((z bit_ters) g alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\nZ yapı_kur -> z\nz g s alan_yaz\n((z işaret_çevir) g alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\nZ yapı_kur -> z\nz g s alan_yaz\n((z değil) g alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\nZ yapı_kur -> z\nz g s alan_yaz\n((z onayla) g alan_oku) gönder\nbitir\n", 1, NULL)) {
        fprintf(stderr, "FAIL 43a\n"); return 43;
    }
    if (!calistir_c99("töre 2\n99 -> x\n(x değil) tut -> y\n77 -> x\ngeri\nx gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder_adet==1&&p->gonder[0]==77);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 43b\n"); return 43;
    }
    printf("PASS 43: tekli islec yapi_id temizleme ve (x degil) tut guvenligi\n");

    /* 44. geri yapi_id temizleme, blok kapsami, bos yoksa ve cift yuva */
    if (!derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\nZ yapı_kur -> z\nz g s alan_yaz\nz tut\ngeri\n(z g alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 42\ns tut\n0 -> s\ngeri\ns gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  a: sayı\nbitir\n0 ise\n  Z yapı_kur -> w\nbitir\n(w a alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 42\n0 -> x\n1 ise\n  s -> x\nyoksa\nbitir\nx gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 42\n0 -> a\n1 ise\n  1 -> a\nyoksa\n  s -> a\nbitir\na gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\ngirdi s sır 42\n0 -> x\n1 ise\n  Z yapı_kur -> x\nyoksa\n  0 -> x\nbitir\n(x g alan_oku) gönder\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ngirdi s sır 42\n1 ise\n  1 -> r\nyoksa\n  s -> r\nbitir\nr gönder\nbitir\n", 3, NULL) ||
        !derle_kontrol("töre 2\nyapı Z\n  g: sır\nbitir\n1 ise\n  Z yapı_kur -> r\nyoksa\n  0 -> r\nbitir\n(r g alan_oku) gönder\nbitir\n", 1, NULL)) {
        fprintf(stderr, "FAIL 44\n"); return 44;
    }
    if (!calistir_c99("töre 2\ngirdi x sayı 0\n(x 1 eş) ise\n  11 -> r\nyoksa\n  22 -> r\nbitir\nr gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){int64_t b1[1]={1},b0[1]={0};ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(b1,1,p)==0&&p->gonder_adet==1&&p->gonder[0]==11&&"
        "tore_calistir(b0,1,p)==0&&p->gonder_adet==1&&p->gonder[0]==22);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 44b\n"); return 44;
    }
    printf("PASS 44: geri yapi_id temizleme, blok kapsami, bos yoksa ve cift yuva\n");

    /* 45. dis_cagir veri bulasmasi, yasak C sembolleri ve ayrilmis anahtar sozcukler */
    if (!derle_kontrol("töre 2\ndış c_id(a: veri) -> sayı\ngirdi v veri 5\n(v c_id dış_çağır) emir\nbitir\n", 4, NULL) ||
        !derle_kontrol("töre 2\ndış system(a: sayı) -> sayı\n1 system dış_çağır\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ndış kill(a: sayı) -> sayı\n1 kill dış_çağır\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\ndış float(a: sayı) -> sayı\n1 float dış_çağır\nbitir\n", 1, NULL) ||
        !derle_kontrol("töre 2\nişlev f(ise: sayı) -> sayı\n  ise dön\nbitir\n1 f çağır\nbitir\n", 1, NULL)) {
        fprintf(stderr, "FAIL 45\n"); return 45;
    }
    printf("PASS 45: dis_cagir veri bulasmasi, yasak C sembolleri ve ayrilmis sozcukler\n");

    /* 46. suz tasma tuzagi, derin ozyineleme siniri (2) ve bitir sonrasi artik kod (1) */
    if (!calistir_c99("töre 2\n(9223372036854775807 0 1 süz) gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->durum_kod==6&&p->karar==-1);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 46a\n"); return 46;
    }
    {
        char derin_p[256];
        char derin_d[256];
        size_t op = 0u, od = 0u;
        op += (size_t)snprintf(derin_p + op, sizeof(derin_p) - op, "töre 2\n");
        od += (size_t)snprintf(derin_d + od, sizeof(derin_d) - od, "töre 2\n");
        for (int k = 0; k < 70; k++) { derin_p[op++] = '('; derin_d[od++] = '['; }
        derin_p[op++] = '1'; derin_d[od++] = '1';
        for (int k = 0; k < 70; k++) { derin_p[op++] = ')'; derin_d[od++] = ']'; }
        op += (size_t)snprintf(derin_p + op, sizeof(derin_p) - op, " gönder\nbitir\n");
        od += (size_t)snprintf(derin_d + od, sizeof(derin_d) - od, " gönder\nbitir\n");
        if (!derle_kontrol(derin_p, 2, NULL) || !derle_kontrol(derin_d, 2, NULL)) {
            fprintf(stderr, "FAIL 46b\n"); return 46;
        }
    }
    if (!derle_kontrol("töre 2\n1 gönder\nbitir\n2 gönder\n", 1, NULL)) {
        fprintf(stderr, "FAIL 46c\n"); return 46;
    }
    printf("PASS 46: suz tasma tuzagi, derin ozyineleme siniri ve artik kod reddi\n");

    /* 47. girdi_slot eslemesi, tore_bayt yalitimi, gh veri bulasmasi ve hata yolu sir sifirlama */
    if (!calistir_c99("töre 2\n0 -> x\ngirdi a sayı 10\na gönder\nx gönder\nbitir\n",
        "#include <stdlib.h>\nint main(void){int64_t b[1]={77};ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(b,1,p)==0&&p->gonder_adet==2&&p->gonder[0]==77&&p->gonder[1]==0);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 47a\n"); return 47;
    }
    if (!calistir_c99("töre 2\nbayt_alan 16\n0 bayt_oku -> ilk\nilk gönder\n0 99 bayt_yaz\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==0&&p->gonder[0]==0&&tore_calistir(0,0,p)==0&&p->gonder[0]==0);free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 47b\n"); return 47;
    }
    if (!derle_kontrol("töre 2\n(0 harf_oku) emir\nbitir\n", 4, NULL) ||
        !derle_kontrol("töre 2\nboy_oku emir\nbitir\n", 4, NULL)) {
        fprintf(stderr, "FAIL 47c\n"); return 47;
    }
    if (!calistir_c99("töre 2\ngirdi s sır 65\n0 s harf_yaz\nengel\nbitir\n",
        "#include <stdlib.h>\nint main(void){ToreProgSonuc *p=(ToreProgSonuc*)calloc(1,sizeof(ToreProgSonuc));"
        "int ok=(tore_calistir(0,0,p)==6&&p->harf_boy==0u);for(size_t i=0;ok&&i<16u;i++){if(p->harf[i]!=0u)ok=0;}"
        "free(p);return ok?0:1;}\n")) {
        fprintf(stderr, "FAIL 47d\n"); return 47;
    }
    printf("PASS 47: girdi_slot, tore_bayt yalitimi, gh veri reddi ve hata yolu sir sifirlama\n");

    /* 48. tore_modul sertlestirmesi: sembolik bag, FIFO, fazla bitir ve oz-dongu */
    {
        char sablon[] = "/tmp/tore_mod_test_XXXXXX";
        char *td = mkdtemp(sablon);
        if (!td) { fprintf(stderr, "FAIL 48 mkdtemp\n"); return 48; }
        char p_ana[256], p_hedef[256], p_bag[256], p_fifo[256], p_mod[256];
        snprintf(p_ana, sizeof(p_ana), "%s/ana.töre", td);
        snprintf(p_hedef, sizeof(p_hedef), "%s/hedef.töre", td);
        snprintf(p_bag, sizeof(p_bag), "%s/bag.töre", td);
        snprintf(p_fifo, sizeof(p_fifo), "%s/fifo.töre", td);
        snprintf(p_mod, sizeof(p_mod), "%s/bozuk.töre", td);
        int ok48 = 1;
        FILE *fp = NULL;
        ToreDerleSonuc mr = {0};

        fp = fopen(p_hedef, "wb"); if (fp) { fputs("işlev h() -> sayı\n  1 dön\nbitir\n", fp); fclose(fp); }
        if (symlink(p_hedef, p_bag) != 0) ok48 = 0;
        fp = fopen(p_ana, "wb"); if (fp) { fputs("töre 2\nkullan \"bag.töre\"\n1 gönder\nbitir\n", fp); fclose(fp); }
        if (ok48 && tore_derle_dosya(p_ana, &mr) == 0) { ok48 = 0; tore_derle_serbest(&mr); } else tore_derle_serbest(&mr);

        if (mkfifo(p_fifo, 0600) != 0) ok48 = 0;
        fp = fopen(p_ana, "wb"); if (fp) { fputs("töre 2\nkullan \"fifo.töre\"\n1 gönder\nbitir\n", fp); fclose(fp); }
        if (ok48 && tore_derle_dosya(p_ana, &mr) == 0) { ok48 = 0; tore_derle_serbest(&mr); } else tore_derle_serbest(&mr);

        fp = fopen(p_mod, "wb"); if (fp) { fputs("işlev b() -> sayı\n  1 dön\nbitir\nbitir\n", fp); fclose(fp); }
        fp = fopen(p_ana, "wb"); if (fp) { fputs("töre 2\nkullan \"bozuk.töre\"\n1 gönder\nbitir\n", fp); fclose(fp); }
        if (ok48 && tore_derle_dosya(p_ana, &mr) == 0) { ok48 = 0; tore_derle_serbest(&mr); } else tore_derle_serbest(&mr);

        fp = fopen(p_ana, "wb"); if (fp) { fputs("töre 2\nkullan \"./ana.töre\"\n1 gönder\nbitir\n", fp); fclose(fp); }
        if (ok48 && tore_derle_dosya(p_ana, &mr) == 0) { ok48 = 0; tore_derle_serbest(&mr); } else tore_derle_serbest(&mr);

        unlink(p_ana); unlink(p_bag); unlink(p_hedef); unlink(p_fifo); unlink(p_mod); rmdir(td);
        if (!ok48) { fprintf(stderr, "FAIL 48\n"); return 48; }
    }
    printf("PASS 48: tore_modul sembolik bag, FIFO, fazla bitir ve oz-dongu reddi\n");

    printf("TORE_V02_TEST: PASS (48/48)\n");
    return 0;
}
