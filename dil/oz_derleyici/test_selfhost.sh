#!/bin/sh
# töre v0.2 — Tam bağımsız öz-derleme sabit nokta testi (gen0 C99 -> gen1 -> gen2 == gen3)
set -eu

KOK="$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)"
OZ="$KOK/oz_derleyici"
KAYNAK="$OZ/oz_derleyici.töre"
KABUK="$OZ/oz_kabuk.c"
TORE="$KOK/tore"
CFLAGS="-std=c99 -O2 -Wall -Wextra -Werror"

TMP="$(mktemp -d /tmp/tore_v02_selfhost_XXXXXX)"
trap 'rm -rf "$TMP"' EXIT

echo "[1/5] gen0 (tore_v02 C99) -> oz_gen1.c -> oz_gen1..."
"$TORE" --c99 "$KAYNAK" > "$TMP/oz_gen1.c"
cc $CFLAGS -DOZ_GEN1_STAGE -o "$TMP/oz_gen1" "$KABUK" "$TMP/oz_gen1.c"

echo "[2/5] gen1 -> oz_gen2.c -> oz_gen2..."
"$TMP/oz_gen1" --c99 "$KAYNAK" > "$TMP/oz_gen2.c"
G2BOY="$(wc -c < "$TMP/oz_gen2.c")"
echo "  oz_gen2.c = ${G2BOY} B"
cc $CFLAGS -I"$OZ" -o "$TMP/oz_gen2" "$KABUK" "$TMP/oz_gen2.c"

echo "[3/5] gen2 -> oz_gen3.c -> oz_gen3 (sabit nokta)..."
"$TMP/oz_gen2" --c99 "$KAYNAK" > "$TMP/oz_gen3.c"
cc $CFLAGS -I"$OZ" -o "$TMP/oz_gen3" "$KABUK" "$TMP/oz_gen3.c"

sha256_al() {
    if command -v sha256sum >/dev/null 2>&1; then
        sha256sum "$1" | awk '{print $1}'
    else
        shasum -a 256 "$1" | awk '{print $1}'
    fi
}
SHA2="$(sha256_al "$TMP/oz_gen2.c")"
SHA3="$(sha256_al "$TMP/oz_gen3.c")"
echo "  gen2 sha256 = $SHA2"
echo "  gen3 sha256 = $SHA3"
if [ "$SHA2" != "$SHA3" ]; then
    echo "FAIL: 2. nesil != 3. nesil!" >&2
    diff -u "$TMP/oz_gen2.c" "$TMP/oz_gen3.c" | head -n 40 >&2 || true
    exit 1
fi

echo "[4/5] Islevsel dogrulama (gen2 ve gen3: faktoriyel + guvenlik_tam + v0.2 komutlari)..."
cat > "$TMP/surucu_fakt.c" << 'EOF'
#define OZ_KABUK_ONLY
#include "oz_rt.h"
int main(void) {
    ToreSonuc o;
    int rc = tore_calistir(NULL, 0u, &o);
    return (rc == 0 && o.durum_no == 0 && o.gonder_adet >= 1u && o.gonder[0] == 120) ? 0 : 1;
}
EOF
cat > "$TMP/surucu_guv.c" << 'EOF'
#define OZ_KABUK_ONLY
#include "oz_rt.h"
int main(void) {
    ToreSonuc o;
    int rc = tore_calistir(NULL, 0u, &o);
    return (rc == 0 && o.durum_no == 7 && o.gonder_adet >= 2u && o.gonder[1] == 19 &&
            o.emir_adet >= 1u && o.emir[0] == 10) ? 0 : 1;
}
EOF
cat > "$TMP/v02_ops.töre" << 'EOF'
töre 2
(7 3 daralt) gönder
(7 3 genişlet) gönder
(3 7 tart) gönder
(5 8 eşik) gönder
(2 1 uzlaş) gönder
(1 42 99 seç) gönder
(0 42 99 seç) gönder
bitir
EOF
cat > "$TMP/surucu_v02.c" << 'EOF'
#define OZ_KABUK_ONLY
#include "oz_rt.h"
int main(void) {
    ToreSonuc o;
    int rc = tore_calistir(NULL, 0u, &o);
    return (rc == 0 && o.gonder_adet == 7u &&
            o.gonder[0] == 3 && o.gonder[1] == 7 &&
            o.gonder[2] == -1 && o.gonder[3] == 0 &&
            o.gonder[4] == 1 && o.gonder[5] == 42 &&
            o.gonder[6] == 99) ? 0 : 1;
}
EOF

for GEN in oz_gen2 oz_gen3; do
    "$TMP/$GEN" --c99 "$KOK/ornekler/faktoriyel.töre" > "$TMP/fakt.c"
    cc $CFLAGS -I"$OZ" -o "$TMP/fakt" "$TMP/surucu_fakt.c" "$TMP/fakt.c"
    "$TMP/fakt"

    "$TMP/$GEN" --c99 "$KOK/ornekler/guvenlik_tam.töre" > "$TMP/guv.c"
    cc $CFLAGS -I"$OZ" -o "$TMP/guv" "$TMP/surucu_guv.c" "$TMP/guv.c"
    "$TMP/guv"

    "$TMP/$GEN" --c99 "$TMP/v02_ops.töre" > "$TMP/v02ops.c"
    cc $CFLAGS -I"$OZ" -o "$TMP/v02ops" "$TMP/surucu_v02.c" "$TMP/v02ops.c"
    "$TMP/v02ops"
done

echo "[5/5] Guvenlik red testleri (gen3: 3, 4, dal yalitimi 3, sec sir 3)..."
printf 'töre\ngirdi s sır 42\ns gönder\nbitir\n' > "$TMP/neg_sir.töre"
printf 'töre\ngirdi v veri 10\nv emir\nbitir\n' > "$TMP/neg_veri.töre"
printf 'töre\ngirdi s sır 42\ngirdi k sayı 1\n(k 1 eş) ise\n  s maskele -> s\nbitir\ns gönder\nbitir\n' > "$TMP/neg_dal.töre"
printf 'töre 2\ngirdi s sır 42\n(1 s 0 seç) gönder\nbitir\n' > "$TMP/neg_sec_sir.töre"

for CASE in "neg_sir:3" "neg_veri:4" "neg_dal:3" "neg_sec_sir:3"; do
    F="${CASE%%:*}"
    BEK="${CASE##*:}"
    set +e
    "$TMP/oz_gen3" --denetle "$TMP/$F.töre" > /dev/null 2>&1
    RC=$?
    set -e
    if [ "$RC" -ne "$BEK" ]; then
        echo "FAIL $F: beklenen=$BEK alinan=$RC" >&2
        exit 1
    fi
done

echo "SELFHOST_V02_TEST: PASS (2. == 3. sha256=$SHA2)"
