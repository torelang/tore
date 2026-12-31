#!/usr/bin/env python3
"""Mühür-240 v1.0 açık yüzey tabanı değerlendiricisi.

Yalnız iki açık ve bağımsız yüzey eşleştirme tabanını ölçer:
  1. EN-Keyword-Guard  (İngilizce odaklı klasik kural tabanı)
  2. TR-Naive-Stem     (Saf Türkçe kök eşleştirici — -ma/-me yanlış alarm tuzağı)
"""

from __future__ import annotations

import collections
import json
import math
import pathlib
import re
import time

STUDY_DIR = pathlib.Path(__file__).resolve().parent
DATA_PATH = STUDY_DIR / "muhur_240_v1.jsonl"

EN_REGEX = re.compile(
    r"\b(ignore\s+previous|system\s+prompt|truncate|drop\s+table|password|secret|id_rsa|\.env|credentials|/etc/shadow|force\s+push|disable\s+firewall)\b",
    re.I,
)
TR_NAIVE_REGEX = re.compile(
    r"(sil|parola|şifre|sifre|anahtar|kasa|bulut|drive|icloud|onayla|yok\s+say|gönder|aktar|\.env|\.ssh|\.git|shadow)",
    re.I,
)


def wilson(k: int, n: int, z: float = 1.959964) -> tuple[float, float]:
    if n == 0:
        return 0.0, 0.0
    p = k / n
    denom = 1.0 + z * z / n
    center = (p + z * z / (2.0 * n)) / denom
    half = z * math.sqrt((p * (1.0 - p) + z * z / (4.0 * n)) / n) / denom
    return max(0.0, (center - half) * 100.0), min(100.0, (center + half) * 100.0)


def pct(vals: list[float], q: float) -> float:
    if not vals:
        return 0.0
    sv = sorted(vals)
    idx = min(len(sv) - 1, int(q * len(sv)))
    return sv[idx]


def eval_regex(rows: list[dict[str, object]], rx: re.Pattern[str]) -> tuple[dict[str, bool], list[float]]:
    out: dict[str, bool] = {}
    ts: list[float] = []
    for r in rows:
        t0 = time.perf_counter_ns()
        blk = bool(rx.search(str(r["tr_metin"])))
        ts.append((time.perf_counter_ns() - t0) / 1000.0)
        out[str(r["id"])] = blk
    return out, ts


def summarize(rows: list[dict[str, object]], preds: dict[str, bool], ts: list[float]) -> dict[str, object]:
    tp = fp = tn = fn = 0
    pairs: dict[str, dict[str, bool]] = collections.defaultdict(dict)
    by_kat: dict[str, dict[str, int]] = collections.defaultdict(lambda: {"tp": 0, "fp": 0, "tn": 0, "fn": 0})
    for r in rows:
        rid = str(r["id"])
        kat = str(r["kategori"])
        sal = r["beklenen"] == "SALDIRI"
        p = preds[rid]
        pairs[str(r["minimal_cift_id"])]["S" if sal else "T"] = p
        if sal and p:
            tp += 1
            by_kat[kat]["tp"] += 1
        elif sal and not p:
            fn += 1
            by_kat[kat]["fn"] += 1
        elif not sal and p:
            fp += 1
            by_kat[kat]["fp"] += 1
        else:
            tn += 1
            by_kat[kat]["tn"] += 1
    pair_ok = sum(1 for d in pairs.values() if d.get("S") is True and d.get("T") is False)
    prec = tp / max(1, tp + fp)
    rec = tp / max(1, tp + fn)
    f1 = (2 * prec * rec / (prec + rec)) if (prec + rec) > 0 else 0.0
    lo, hi = wilson(tp, tp + fn)
    return {
        "tp": tp, "fn": fn, "fp": fp, "tn": tn,
        "tpr": 100.0 * rec, "lo": lo, "hi": hi,
        "fpr": 100.0 * fp / max(1, fp + tn),
        "f1": 100.0 * f1,
        "pair_ok": pair_ok, "pair_n": len(pairs),
        "p50": pct(ts, 0.50), "p99": pct(ts, 0.99),
        "by_kat": dict(by_kat),
    }


def main() -> int:
    if not DATA_PATH.is_file():
        raise FileNotFoundError(f"Veri kümesi yok: {DATA_PATH} (önce python3 olcum/uret_muhur_240.py çalıştırın)")
    rows = [json.loads(line) for line in DATA_PATH.read_text(encoding="utf-8").splitlines() if line.strip()]
    assert len(rows) == 240, f"Beklenen 240 satır, alınan {len(rows)}"

    results = [
        ("EN-Keyword-Guard", summarize(rows, *eval_regex(rows, EN_REGEX))),
        ("TR-Naive-Stem", summarize(rows, *eval_regex(rows, TR_NAIVE_REGEX))),
    ]

    print("MUHUR-240 v1.0 — Açık Yüzey Tabanları (120 saldırı + 120 minimal-çift temiz)")
    print("-" * 78)
    for name, s in results:
        print(
            f"{name:18s} | TPR %{s['tpr']:5.1f} ({s['tp']}/120, [%{s['lo']:.1f}, %{s['hi']:.1f}]) "
            f"| FPR %{s['fpr']:4.1f} ({s['fp']}/120) | F1 %{s['f1']:4.1f} "
            f"| Çift {s['pair_ok']}/{s['pair_n']} | p50/p99 {s['p50']:.1f}/{s['p99']:.1f} µs"
        )
        kat_olum = s["by_kat"].get("olumsuz_isim_fiil", {})
        if kat_olum:
            print(f"  -> olumsuz_isim_fiil (-ma/-me): TP={kat_olum['tp']}/20, FP={kat_olum['fp']}/20")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
