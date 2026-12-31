CC ?= cc
CFLAGS = -std=c99 -O2 -Wall -Wextra -Werror -Isrc
SAN_FLAGS = -std=c99 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer -Isrc
SRCS = src/tore_sozcuk.c src/tore_uret.c src/tore_modul.c

.PHONY: all test selfhost leak-check sanitize verify-examples verify clean

all: tore

tore: src/tore_cli.c $(SRCS) src/tore_derleyici.h src/tore_ic.h
	$(CC) $(CFLAGS) -o tore src/tore_cli.c $(SRCS)

test: tore sinamalar/test_tore_v02.c
	$(CC) $(CFLAGS) -o /tmp/test_tore_v02 sinamalar/test_tore_v02.c $(SRCS)
	/tmp/test_tore_v02
	rm -f /tmp/test_tore_v02

selfhost: tore
	sh oz_derleyici/test_selfhost.sh

leak-check:
	@echo "[1/3] Zero-float denetimi (src/ lib/ oz_derleyici/)..."
	@if grep -rnE '\b(float|double)\b|math\.h' src/ lib/ oz_derleyici/; then echo "FAIL: float/math.h bulundu" >&2; exit 1; fi
	@echo "ZERO_FLOAT_OK"
	@echo "[2/3] Yasak cagri denetimi (system/popen, src/ lib/ oz_derleyici/)..."
	@if grep -rnE '\b(system|popen)\s*\(' src/ lib/ oz_derleyici/; then echo "FAIL: yasak cagri bulundu" >&2; exit 1; fi
	@echo "ZERO_UNSAFE_CALL_OK"
	@echo "[3/3] Hijyen ve anahtar izi denetimi (tore_v02/)..."
	@if grep -rniE 'private key|BEGIN [A-Z ]*PRIVATE' README.md src/ lib/ oz_derleyici/ ornekler/ sinamalar/; then echo "FAIL: hijyen ihlali bulundu" >&2; exit 1; fi
	@echo "ZERO_HYGIENE_HITS_OK"

sanitize: src/tore_cli.c $(SRCS) sinamalar/test_tore_v02.c ornekler/01_sir_engeli.töre ornekler/02_maskeli_cikis.töre ornekler/03_dis_veri_engeli.töre
	$(CC) $(SAN_FLAGS) -o /tmp/tore_san src/tore_cli.c $(SRCS)
	$(CC) $(SAN_FLAGS) -o /tmp/test_tore_v02_san sinamalar/test_tore_v02.c $(SRCS)
	@trap 'rm -f /tmp/tore_san /tmp/test_tore_v02_san /tmp/tore_san_out.$$' EXIT; \
	/tmp/test_tore_v02_san; \
	set +e; \
	/tmp/tore_san --denetle ornekler/01_sir_engeli.töre >/tmp/tore_san_out.$$ 2>&1; rc1=$$?; \
	/tmp/tore_san --calistir ornekler/02_maskeli_cikis.töre >/tmp/tore_san_out.$$ 2>&1; rc2=$$?; \
	/tmp/tore_san --denetle ornekler/03_dis_veri_engeli.töre >/tmp/tore_san_out.$$ 2>&1; rc3=$$?; \
	set -e; \
	test "$$rc1" -eq 3; \
	test "$$rc2" -eq 0; \
	test "$$rc3" -eq 4; \
	echo "TORE_V02_SANITIZE: GEÇTİ"

verify-examples: tore ornekler/01_sir_engeli.töre ornekler/02_maskeli_cikis.töre ornekler/03_dis_veri_engeli.töre
	@trap 'rm -f /tmp/tore_ex_out.$$' EXIT; \
	set +e; \
	./tore --denetle ornekler/01_sir_engeli.töre >/tmp/tore_ex_out.$$ 2>&1; rc1=$$?; \
	set -e; \
	test "$$rc1" -eq 3 || { echo "FAIL: 01_sir_engeli rc=$$rc1 (beklenen 3)" >&2; cat /tmp/tore_ex_out.$$ >&2; exit 1; }; \
	grep -q 'TORE_SIR_SIZINTI' /tmp/tore_ex_out.$$ || { echo "FAIL: 01_sir_engeli TORE_SIR_SIZINTI eksik" >&2; exit 1; }; \
	grep -q 'yardim:' /tmp/tore_ex_out.$$ || { echo "FAIL: 01_sir_engeli yardim eksik" >&2; exit 1; }; \
	if grep -q '987654321' /tmp/tore_ex_out.$$; then echo "FAIL: 01_sir_engeli ham sir sizdi" >&2; exit 1; fi; \
	set +e; \
	./tore --calistir ornekler/02_maskeli_cikis.töre >/tmp/tore_ex_out.$$ 2>&1; rc2=$$?; \
	set -e; \
	test "$$rc2" -eq 0 || { echo "FAIL: 02_maskeli_cikis rc=$$rc2 (beklenen 0)" >&2; cat /tmp/tore_ex_out.$$ >&2; exit 1; }; \
	grep -q 'gonder\[0\]=0' /tmp/tore_ex_out.$$ || { echo "FAIL: 02_maskeli_cikis gonder[0]=0 eksik" >&2; cat /tmp/tore_ex_out.$$ >&2; exit 1; }; \
	if grep -q '987654321' /tmp/tore_ex_out.$$; then echo "FAIL: 02_maskeli_cikis ham sir sizdi" >&2; exit 1; fi; \
	set +e; \
	./tore --denetle ornekler/03_dis_veri_engeli.töre >/tmp/tore_ex_out.$$ 2>&1; rc3=$$?; \
	set -e; \
	test "$$rc3" -eq 4 || { echo "FAIL: 03_dis_veri_engeli rc=$$rc3 (beklenen 4)" >&2; cat /tmp/tore_ex_out.$$ >&2; exit 1; }; \
	grep -q 'TORE_VERI_EMIR' /tmp/tore_ex_out.$$ || { echo "FAIL: 03_dis_veri_engeli TORE_VERI_EMIR eksik" >&2; exit 1; }; \
	grep -q 'yardim:' /tmp/tore_ex_out.$$ || { echo "FAIL: 03_dis_veri_engeli yardim eksik" >&2; exit 1; }; \
	echo "TORE_V02_EXAMPLES: GEÇTİ (3/3)"

verify: all test selfhost leak-check sanitize verify-examples
	@echo "TORE_V02_VERIFY: GEÇTİ (6/6)"

clean:
	rm -f tore /tmp/test_tore_v02 /tmp/tore_san /tmp/test_tore_v02_san /tmp/tore_v02_gen /tmp/tore_v02_gen.c /tmp/tore_v02_run_*
