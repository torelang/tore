/* töre v0.2 komut satırı aracı (saf ISO C99 + POSIX execvp, kabuksuz) */
#if defined(__APPLE__) && !defined(_DARWIN_C_SOURCE)
#define _DARWIN_C_SOURCE
#endif
#define _POSIX_C_SOURCE 200809L

#include "tore_derleyici.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_EK_BAGLA 16
#define MAX_CC_ARG   48

static int guvenli_yol_mu(const char *yol) {
    if (!yol || yol[0] == '\0' || yol[0] == '-' || yol[0] == '@') return 0;
    for (size_t i = 0u; yol[i] != '\0'; i++) {
        unsigned char c = (unsigned char)yol[i];
        if (c < 0x20u || c == 0x7fu) return 0;
        if (c == 0xC2u && (unsigned char)yol[i + 1u] >= 0x80u && (unsigned char)yol[i + 1u] <= 0x9Fu) {
            return 0;
        }
    }
    return 1;
}

static int v02_kok_bul(const char *argv0, char *out, size_t kap) {
    const char *env_kok = getenv("TORE_V02_KOK");
    if (env_kok && env_kok[0] != '\0') {
        if (!guvenli_yol_mu(env_kok)) return -1;
        int n = snprintf(out, kap, "%s", env_kok);
        if (n > 0 && (size_t)n < kap) return 0;
        return -1;
    }
    if (argv0) {
        const char *son = strrchr(argv0, '/');
        if (son) {
            size_t len = (size_t)(son - argv0);
            if (len == 0u) {
                if (kap < 2u) return -1;
                strcpy(out, "/");
                return 0;
            }
            if (len >= kap) return -1;
            memcpy(out, argv0, len);
            out[len] = '\0';
            return 0;
        }
    }
    int n = snprintf(out, kap, ".");
    return (n > 0 && (size_t)n < kap) ? 0 : -1;
}

static int proc_calistir(char *const args[]) {
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execvp(args[0], args);
        _exit(127);
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) {
        if (errno != EINTR) return -1;
    }
    if (WIFEXITED(st)) return WEXITSTATUS(st);
    return 128;
}

static int c99_derle_calistir(
    const char *argv0,
    const char *c_yol,
    const char *cikti_yol,
    int kullan_std,
    char *const ek_dosyalar[],
    int ek_say
) {
    char kok[512];
    char inc_lib[640];
    char std_c[640];
    char arg_inc_lib[650];

    char *args[MAX_CC_ARG];
    int n = 0;
    args[n++] = "cc";
    args[n++] = "-std=c99";
    args[n++] = "-O2";
    args[n++] = "-Wall";
    args[n++] = "-Wextra";
    args[n++] = "-Werror";

    if (kullan_std) {
        if (v02_kok_bul(argv0, kok, sizeof(kok)) != 0) return -1;
        snprintf(inc_lib, sizeof(inc_lib), "%s/lib", kok);
        snprintf(std_c, sizeof(std_c), "%s/lib/tore_std.c", kok);
        snprintf(arg_inc_lib, sizeof(arg_inc_lib), "-I%s", inc_lib);
        args[n++] = arg_inc_lib;
    }

    args[n++] = "-o";
    args[n++] = (char *)cikti_yol;
    args[n++] = (char *)c_yol;

    if (kullan_std) {
        args[n++] = std_c;
    }
    for (int i = 0; i < ek_say; i++) {
        if (n + 1 >= MAX_CC_ARG) return -1;
        args[n++] = ek_dosyalar[i];
    }
    args[n] = NULL;
    return (proc_calistir(args) == 0) ? 0 : -1;
}

static int c_surucu_yaz(const char *tmp_c, const ToreDerleSonuc *res) {
    int fd = open(tmp_c, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    if (fd < 0) return -1;
    FILE *fp = fdopen(fd, "wb");
    if (!fp) { close(fd); unlink(tmp_c); return -1; }
    size_t w = fwrite(res->c99, 1u, res->c99_boy, fp);
    fputs(
        "\n#include <stdio.h>\n"
        "#include <stdlib.h>\n"
        "int main(void) {\n"
        "    ToreProgSonuc *p = (ToreProgSonuc *)calloc(1u, sizeof(ToreProgSonuc));\n"
        "    if (!p) return 1;\n"
        "    int rc = tore_calistir(NULL, 0u, p);\n"
        "    if (rc != 0) {\n"
        "        fprintf(stderr, \"TORE_CALISMA_HATA: kod=%d\\n\", rc);\n"
        "        free(p);\n"
        "        return rc;\n"
        "    }\n"
        "    printf(\"TORE_CIKTI: durum=%lld gonder=%u emir=%u\",\n"
        "           (long long)p->durum_no, (unsigned)p->gonder_adet, (unsigned)p->emir_adet);\n"
        "    if (p->gonder_adet > 0u) printf(\" | gonder[0]=%lld\", (long long)p->gonder[0]);\n"
        "    if (p->emir_adet > 0u) printf(\" emir[0]=%lld\", (long long)p->emir[0]);\n"
        "    printf(\"\\n\");\n"
        "    free(p);\n"
        "    return 0;\n"
        "}\n",
        fp
    );
    int ferr = ferror(fp);
    int crc = fclose(fp);
    if (w != res->c99_boy || ferr != 0 || crc != 0) {
        unlink(tmp_c);
        return -1;
    }
    return 0;
}

static const char *hata_yardim(int rc, const char *mesaj) {
    switch (rc) {
    case TORE_HATA_SIR_SIZINTI:
        return "Sir (gizli) deger maskelenmeden dis kanala veya sir-disi hedefe cikamaz; cikis oncesi 'maskele' kullanin.";
    case TORE_HATA_VERI_EMIR:
        return "Dis kaynakli 'veri' degeri onaylanmadan 'emir' kanalina gecemez; kontrol sonrasi 'onayla' kullanin.";
    case TORE_HATA_SINIR:
        if (mesaj && (strstr(mesaj, "kullan") || strstr(mesaj, "modul"))) {
            return "Moduller yalniz goreli .töre yollarindan yuklenir; '/', '..', '\\\\' ve dongusel kullanim reddedilir.";
        }
        return "Sabit derleyici/bellek siniri asildi veya dosya okunamadi; girdi boyutunu ve dosya yolunu denetleyin.";
    case TORE_HATA_SOZDIZIM:
        return "Program 'töre' veya 'töre 2' ile baslayip 'bitir' ile kapanmalidir; blok/ifade sozdizimini denetleyin.";
    default:
        return NULL;
    }
}

static int derle_raporla(const char *yol, ToreDerleSonuc *res) {
    int rc = tore_derle_dosya(yol, res);
    if (rc != 0) {
        fprintf(stderr, "hata: %s:%u:%u: %s: %s\n",
                yol, (unsigned)res->hata_satir, (unsigned)res->hata_sutun,
                tore_hata_adi(rc), res->hata_mesaj);
        const char *y = hata_yardim(rc, res->hata_mesaj);
        if (y) {
            fprintf(stderr, "  yardim: %s\n", y);
        }
        return rc;
    }
    return 0;
}

static void kullanim_yaz(const char *prog) {
    printf("töre 0.2.0 — Moduler, derleme-zamani bilgi akisi guvenlikli dil derleyicisi\n"
           "Kullanim / Usage:\n"
           "  %s --denetle <dosya.töre>\n"
           "  %s --c99 <dosya.töre>\n"
           "  %s --ikili <dosya.töre> <cikti> [--std] [--bagla <ek.c> ...]\n"
           "  %s --calistir <dosya.töre> [--std] [--bagla <ek.c> ...]\n"
           "  %s --surum\n"
           "  %s --yardim\n",
           prog, prog, prog, prog, prog, prog);
}

static int ek_bayraklari_coz(int argc, char **argv, int bas, int *kullan_std, char *ek[], int *ek_say) {
    *kullan_std = 0;
    *ek_say = 0;
    for (int i = bas; i < argc; i++) {
        if (strcmp(argv[i], "--std") == 0) {
            *kullan_std = 1;
        } else if (strcmp(argv[i], "--bagla") == 0) {
            if (i + 1 >= argc) return -1;
            if (*ek_say >= MAX_EK_BAGLA) return -1;
            if (!guvenli_yol_mu(argv[i + 1])) return -1;
            ek[(*ek_say)++] = argv[++i];
        } else {
            return -1;
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 1 || !argv || !argv[0]) return 2;
    const char *prog = argv[0];
    if (argc == 2 && (strcmp(argv[1], "--surum") == 0 || strcmp(argv[1], "-v") == 0)) {
        printf("töre 0.2.0 (ISO C99, 0 bagimlilik)\n");
        return 0;
    }
    if (argc == 2 && (strcmp(argv[1], "--yardim") == 0 || strcmp(argv[1], "-h") == 0)) {
        kullanim_yaz(prog);
        return 0;
    }
    if (argc == 3 && (strcmp(argv[1], "--denetle") == 0 || strcmp(argv[1], "--c99") == 0)) {
        if (!guvenli_yol_mu(argv[2])) {
            fprintf(stderr, "hata: guvensiz girdi yolu\n");
            return 2;
        }
        ToreDerleSonuc res;
        int rc = derle_raporla(argv[2], &res);
        if (rc != 0) {
            tore_derle_serbest(&res);
            return (rc > 0) ? rc : 1;
        }
        if (strcmp(argv[1], "--c99") == 0) {
            size_t bek = res.c99_boy;
            size_t w = fwrite(res.c99, 1u, bek, stdout);
            tore_derle_serbest(&res);
            return (w == bek) ? 0 : 1;
        }
        printf("TORE_OK: %s (%uB C99)\n", argv[2], (unsigned)res.c99_boy);
        tore_derle_serbest(&res);
        return 0;
    }
    if (argc >= 4 && strcmp(argv[1], "--ikili") == 0) {
        if (!guvenli_yol_mu(argv[2]) || !guvenli_yol_mu(argv[3])) {
            fprintf(stderr, "hata: guvensiz girdi veya cikti yolu\n");
            return 2;
        }
        int kullan_std = 0;
        char *ek[MAX_EK_BAGLA];
        int ek_say = 0;
        if (ek_bayraklari_coz(argc, argv, 4, &kullan_std, ek, &ek_say) != 0) {
            kullanim_yaz(prog);
            return 2;
        }
        ToreDerleSonuc res;
        int rc = derle_raporla(argv[2], &res);
        if (rc != 0) {
            tore_derle_serbest(&res);
            return (rc > 0) ? rc : 1;
        }
        char tmp_dir[] = "/tmp/tore_v02_XXXXXX";
        if (!mkdtemp(tmp_dir)) {
            tore_derle_serbest(&res);
            fprintf(stderr, "hata: gecici dizin acilamadi\n");
            return 1;
        }
        (void)chmod(tmp_dir, 0700);
        char tmp_c[128];
        snprintf(tmp_c, sizeof(tmp_c), "%s/gen.c", tmp_dir);
        int wrc = c_surucu_yaz(tmp_c, &res);
        tore_derle_serbest(&res);
        if (wrc != 0) {
            unlink(tmp_c);
            rmdir(tmp_dir);
            fprintf(stderr, "hata: gecici dosya yazilamadi\n");
            return 1;
        }
        int cc_rc = c99_derle_calistir(prog, tmp_c, argv[3], kullan_std, ek, ek_say);
        unlink(tmp_c);
        rmdir(tmp_dir);
        if (cc_rc != 0) {
            fprintf(stderr, "hata: C99 derlemesi basarisiz\n");
            return 1;
        }
        printf("TORE_IKILI_OK: %s\n", argv[3]);
        return 0;
    }
    if (argc >= 3 && strcmp(argv[1], "--calistir") == 0) {
        if (!guvenli_yol_mu(argv[2])) {
            fprintf(stderr, "hata: guvensiz girdi yolu\n");
            return 2;
        }
        int kullan_std = 0;
        char *ek[MAX_EK_BAGLA];
        int ek_say = 0;
        if (ek_bayraklari_coz(argc, argv, 3, &kullan_std, ek, &ek_say) != 0) {
            kullanim_yaz(prog);
            return 2;
        }
        ToreDerleSonuc res;
        int rc = derle_raporla(argv[2], &res);
        if (rc != 0) {
            tore_derle_serbest(&res);
            return (rc > 0) ? rc : 1;
        }
        char tmp_dir[] = "/tmp/tore_v02_XXXXXX";
        if (!mkdtemp(tmp_dir)) {
            tore_derle_serbest(&res);
            fprintf(stderr, "hata: gecici dizin acilamadi\n");
            return 1;
        }
        (void)chmod(tmp_dir, 0700);
        char tmp_c[128];
        char tmp_bin[128];
        snprintf(tmp_c, sizeof(tmp_c), "%s/gen.c", tmp_dir);
        snprintf(tmp_bin, sizeof(tmp_bin), "%s/run", tmp_dir);
        int wrc = c_surucu_yaz(tmp_c, &res);
        tore_derle_serbest(&res);
        if (wrc != 0) {
            unlink(tmp_c);
            rmdir(tmp_dir);
            fprintf(stderr, "hata: gecici dosya yazilamadi\n");
            return 1;
        }
        int cc_rc = c99_derle_calistir(prog, tmp_c, tmp_bin, kullan_std, ek, ek_say);
        unlink(tmp_c);
        if (cc_rc != 0) {
            unlink(tmp_bin);
            rmdir(tmp_dir);
            fprintf(stderr, "hata: C99 derlemesi basarisiz\n");
            return 1;
        }
        char *run_args[] = { tmp_bin, NULL };
        int run_rc = proc_calistir(run_args);
        unlink(tmp_bin);
        rmdir(tmp_dir);
        return run_rc;
    }
    kullanim_yaz(prog);
    return 2;
}
