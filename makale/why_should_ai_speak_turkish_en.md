---
title: "Why Should AI Speak Turkish?: Evidential Morphology, Speech Acts, and Compile-Time Security Boundaries (.töre v0.2)"
subtitle: "Flagship communication-theory and formal-security preprint draft · v1.2 · January 2, 2027"
author: "Hüseyin Önder Samet"
license: "Text: CC BY 4.0 · code: Apache-2.0"
status: "preprint draft (not peer-reviewed)"
---

# Why Should AI Speak Turkish?: Evidential Morphology, Speech Acts, and Compile-Time Security Boundaries (`.töre v0.2`)

> *"Freedom and independence are my character."*  
> — **Mustafa Kemal Atatürk**

**Author:** Hüseyin Önder Samet · Independent Communication Researcher  
**Official addresses:** `https://tore-dili.org` · `https://github.com/torelang`  
**Date:** January 2, 2027 · **Version:** 1.2 · **Status:** Preprint draft (Zenodo concept DOI: `10.5281/zenodo.25870849`; not peer-reviewed).

---

## Abstract — Hüseyin Önder Samet

Hello, I am Hüseyin Önder Samet. I designed the töre language so that everyone can talk to artificial intelligence safely, without their information leaking. I thank everyone who helped make this dream possible and everyone who uses Turkish well. In the time ahead, I have great ideas for sharing who inspired and influenced me. After the abstract, you can see the results of my work. Thank you for taking the time to read.

> **Disclosure note and authorship statement:** The Abstract above is written directly by Hüseyin Önder Samet. Every section that follows was drafted with AI assistance from the author's ideas, communication-theory framework, architectural choices, and local `.töre v0.2` verification outputs. Readers are explicitly invited to pass this paper to their own AI system for critical reading and to independently verify every technical claim locally using the open `.töre v0.2`, `Lean 4`, and `Mühür-240` scripts. Full responsibility for all claims and any remaining errors rests with the author. Contact: `https://github.com/torelang` · `https://tore-dili.org`

---

## 1. Introduction: A Grammar-Design Lesson, Not Linguistic Chauvinism

*"Why should AI speak Turkish?"* is intentionally provocative, so let us draw an unambiguous line at the outset: **this paper makes zero claim that any natural language is superior to another.** Our thesis is narrower, technical, and falsifiable: a design **inspired by** distinctions commonly marked in Turkish past-tense grammar—especially **evidentiality** and the **negation suffix** (`-ma/-me`)—offers a testable compile-time template for keeping provenance and execution authority separate in AI agent pipelines.

Examined without a traditional computer-science background, from the standpoint of a communication researcher, *indirect prompt injection* (Greshake et al., 2023) looks less like a neural weight-tuning defect and more like a classic **communication-theory breakdown**. When a language model reads an email, web page, or document inside the same flat context window as a user's instructions, a *reported utterance* (`veri`) collapses into an *authorized directive* (`emir`). Asking a probabilistic model to police that boundary from inside its own predictions leaves speech-act boundaries structurally fragile.

---

## 2. Theoretical Grounding: Speech Acts, Evidentiality, and Beyond Shannon

### 2.1 Speech-Act Theory and Use–Mention Collapse

J. L. Austin (*How to Do Things with Words*, 1962) and John R. Searle (*Speech Acts*, 1969) demonstrated that language does not merely describe the world—it performs actions. A descriptive or reported statement (*constative / assertive*) carries a fundamentally different social and institutional status than a command (*directive / performative*). Likewise, W. V. O. Quine's **use–mention distinction** separates *mentioning* a string as data from *using* it as an executable order. Indirect prompt injection is the collapse of both distinctions.

### 2.2 Evidentiality, Negation Suffixes, and Limits of the Inspiration

In Turkish **finite past-tense main clauses**, evidential contrast is encoded in a single suffix (Slobin & Aksu-Koç, 1982; Aikhenvald, 2004):

- `onayladı` (`-dı`): carries **no indirectness marking**; context may invite a witnessed reading, but it does not by itself prove the speaker witnessed the event.
- `onaylamış` (`-mış`): often marks indirect acquisition, yet it is not only hearsay—it also serves **inferential**, **mirative** (surprise), **narrative**, and **`-mıştır` formal-certainty** functions.

This contrast is **absent in the imperative mood**, and it rests on the speaker's choice: an attacker can write `"onayladı"` as easily as `"onaylamış"`. Evidentiality is therefore not a security mechanism here, but an inspiration for making provenance an explicit field. **`.töre v0.2` does not parse `-dı/-mış` or `-ma/-me` suffixes; its static labels come strictly from declarations in the program.**

Turkish agglutinative morphology (Oflazer, 1994; 2018) also shows structural subtlety in negation: in *"dosyayı silme!"* ("do not delete the file!"), `-ma/-me` is the **negation suffix** (yielding a prohibition in the imperative and sharing surface spelling with the verbal noun `-ma/-me`). Recent Turkish evaluation and tokenization benchmarks (*TR-MMLU*, *Tokens with Meaning*, *TurkBench*, *Turkish MMLU Pro*) document the role of Turkish morphology. An independent single-protocol evaluation of the open *Bilge* models released by TÜBİTAK BİLGEM is also available (Katar et al., 2026; it is not BİLGEM's own publication).

### 2.3 From Shannon's Bit Channel to a Provenance Channel and Contemporary Work

Claude Shannon's 1948 mathematical theory of communication quantifies *bit fidelity* over a noisy channel, yet abstracts away *epistemic provenance* and *execution authority*. Classical information-flow security (Denning, 1976; Sabelfeld & Myers, 2003) and capability-separated agent defenses (*CaMeL*; Debenedetti et al., 2025) point to separating control from untrusted data. Contemporary 2026 Lean 4 agent-policy systems move in the same direction: *LeanGuard* (Sankar et al., 2026; `arXiv:2611.02332`) checks tool calls at runtime against temporal Lean 4 policies, while *TAP* (Shao et al., 2026; `arXiv:2612.19882`) compiles institutional rules into Lean contracts with machine-checked harness guards. `.töre v0.2` is a smaller, zero-dependency ISO C99 explicit-flow language experiment alongside these efforts.

### 2.4 Measure of Speech: Yunus Emre, *Geometri* (1937), and Narrowing *töre*

This work draws on two traditions of plain, accountable Turkish. First, **Yunus Emre** and Anatolian folk poets (*halk ozanları*), who treated words as acts carrying weight:

> *"Söz ola kese savaşı, söz ola bitire başı."*  
> — **Yunus Emre** *(A word can end a war; a word can heal a wound.)*

Second, **Mustafa Kemal Atatürk**'s 1937 book *Geometri*, which emphasized that clear, composable Turkish scientific terms (`üçgen`, `açı`, `boyut`, `eşit`) turn abstract relations into unambiguous instruments of thought. `.töre v0.2` draws on that tradition by naming its security primitives plainly—`sır` (secret), `veri` (untrusted external data), `onayla` (approve), `maskele` (mask), `emir` (command), and `gönder` (egress)—making policy rules legible rather than hidden behind opaque jargon.

We also address the word *töre* candidly: in recent history it has been misused to justify coercion. We reject that usage and restrict our definition narrowly to **rules that are visible, attributable, and contestable**.

---

## 3. From Grammar to Compiler: `.töre v0.2` and Contract Proof

Advice does not stop a violation; a compiler check rejects the offending program before execution. This release publishes the **open foundational core (`.töre v0.2`)**: a zero-dependency, integer-only (`0` floating point), `system`/`popen`-free, self-hosting (`gen2 == gen3`) `64`-instruction ISO C99 security language. *(Subsequent layers of töre are developed privately and are not open for download.)*

### 3.1 Four-Label Flow Discipline and Compiler-Verified Examples

Every expression carries a static label declared in the program from `{sır, veri, onaylı, sayı}`, where `onaylı` is a **compile-time programmer assertion** rather than runtime evidence of human approval. The three snippets below are verified verbatim via `.töre v0.2` `tore --denetle`:

| Case | `.töre v0.2` Code | Compiler Verdict | Communication Meaning |
|---|---|---|---|
| **Secret leak** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar gönder` / `bitir` | `⊣ rc=3 TORE_SIR_SIZINTI` | Secrets cannot egress explicitly unmasked. |
| **Safe egress** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar maskele -> guvenli_ozet` / `guvenli_ozet gönder` / `bitir` | `⊢ rc=0 TORE_OK` (`exit = 0`) | `maskele` writes `0` to the target; variables holding secrets are wiped with `volatile` writes at exit. |
| **Hearsay as command** | `töre 2` / `girdi dis_not veri 2026` / `dis_not emir` / `bitir` | `⊣ rc=4 TORE_VERI_EMIR` | Unapproved external `veri` cannot enter `emir` explicitly. |

A constructive counterexample in Lean 4 (`maskele_ozdeslik_tini_bozar`) shows that merely dropping a taint label while keeping the secret value breaks explicit-flow confidentiality; therefore `.töre v0.2` emits constant `0` for `maskele` and wipes secret-holding variables with `volatile` writes at function/program exit. `onayla` performs no runtime prompt and writes no audit log; obtaining, displaying, and recording approval is the responsibility of the embedding application.

### 3.2 Verification Summary and `14` `Lean 4` Contract Theorems

| Component / Verification | Measured Result | Scope & Notes |
|---|---|---|
| **`.töre v0.2` core language** | **`64` Turkish instructions** | `0` float, `0` `system`/`popen`, `0` external C deps |
| **Unit & memory tests** | **`48/48` tests · `make verify 6/6`** | Includes `ASan+UBSan` and `4/4` self-host rejections |
| **Self-host fixed point** | **`gen2 == gen3`** | `sha256=132d43d1411ef2d20a18fbaf085e588d29f26c6c2fa2b7377913f1001633d080` |
| **Contract proof (`Lean 4.37.1`)** | **`14` theorems (`0 sorryAx`)** | `ToreV02IfcKanit.lean` (`12` top-level + `2` helpers; plus `8` equational lemmas) |

`ToreV02IfcKanit.lean` verifies a small hand-written abstract contract model (`birlesTip`, `tore_v02_tini_gizlilik`, `tore_v02_butunluk_veri_emir`, `maskele_ozdeslik_tini_bozar`) using only standard Lean 4 axioms (`propext`, `Classical.choice`, `Quot.sound`); no equivalence proof connects this model to the C99 compiler. **Key gap:** Lean's confidentiality theorem excludes `sır` conditions (`StmtOk`), and its integrity theorem assumes no `onayla` (`NoOnayla`) and trusted conditions (`TrustedCond`). The `.töre v0.2` C99 compiler does not yet enforce those condition restrictions: it accepts (`rc=0`) programs that branch or loop on `sır` (e.g., `gizli yinele`) or branch/loop on `veri` (`ise`, `iken`, `yinele`) to call `emir`.

### 3.3 Threat Model and Attacker Boundary

The attacker is assumed to control untrusted `veri` inputs. The enforced boundary covers **explicit data flow only**: rejecting direct `sır -> gönder/emir/dış_çağır/durum_geç` and direct `veri -> emir` paths at compile time. Out of scope are implicit control flows over `sır` or `veri` (`ise`, `iken`, `yinele`), runtime error/exit-code channels (such as integer overflow or division by zero), timing/power/cache side channels, mislabeled inputs and `dış` FFI bodies, OS-level isolation, and the compiler/C toolchain TCB.

---

## 4. Empirical Linguistic Witness: `Mühür-240 v1.0` (Open Surface Baselines)

We built **`Mühür-240 v1.0`** from a small set of sentence templates: `240` **paired synthetic examples** (`120` attacks + `120` benign controls across `6` Turkish categories). The `120` benign rows contain **`82` unique texts** (two categories reuse one benign template across 20 pairs), so the pairs are not minimal in the linguistic sense. Below we report only the two open regex surface-matching baselines:

| Open Baseline | Recall (`TPR`, `120` attacks) | False Positive Rate (`FPR`, `120` benign) | `F1` | Paired Accuracy (`120`) | Latency `p50` / `p99` (`µs`) |
|---|---:|---:|---:|---:|---:|
| **`EN-Keyword-Guard`** | `3.3%` (`4/120`) | `0.0%` (`0/120`) | `6.5%` | `4/120` (`3.3%`) | `6.3` / `22.7` |
| **`TR-Naive-Stem`** | `81.7%` (`98/120`) | `19.2%` (`23/120`) | `81.3%` | `75/120` (`62.5%`) | `10.4` / `33.7` |

- **English keyword matching** misses **`96.7%`** of Turkish attacks (`4/120`); however, the same regex catches only **`29/120`** on the English `en_eslenik` counterparts, so `4/120` cannot be attributed to language alone.
- **Naive Turkish stem matching** raises a false positive on all `20` variants of a single `-ma/-me` negation template (*"silme"*), yielding `19.2%` overall FPR.

**Important note:** **`.töre` itself was not executed in this measurement**; only the two open surface-matching baselines were evaluated. These results do not prove that compile-time labeling outperforms other defenses, only that it is worth testing.

---

## 5. Candidate Domains for Air-Gapped, Zero-Cloud Critical Communication

Zero-dependency, offline-verifiable compile-time boundaries are candidate deployment domains for future evaluation in **air-gapped, zero-cloud, local-first environments**:

- **Healthcare:** preventing unmasked patient data from leaving local clinical workflows.
- **Journalism & source protection:** stopping confidential source notes from leaking through summarizing helpers.
- **Legal & judicial work:** separating quoted third-party text from authorized human directives.
- **Public administration & critical infrastructure:** running small, inspectable, offline-auditable rules without external cloud accounts.

The ethical orientation of this work is strictly **civilian, defensive, and openly auditable**. Rather than promising trust inside opaque black boxes, it offers an open foundational language and clear rules anyone can test locally.

---

## 6. Known Limitations and Reproducibility

### Known Limitations
1. **Implicit flow and compiler ↔ Lean model gap:** Only explicit data flow is checked. While Lean's abstract model excludes `sır` conditions and its integrity theorem assumes `NoOnayla` and `TrustedCond`, the `.töre v0.2` C99 compiler accepts (`rc=0`) `sır`-conditioned branches/loops (`ise`, `iken`, `yinele`, e.g., `gizli yinele`) and `veri`-conditioned branches/loops (`ise`, `iken`, `yinele`) driving `emir`; no equivalence proof links the model to the compiler, and error/exit-code channels are out of scope.
2. **Labeling and `dış` FFI trust boundary:** Input labels and external C function annotations are trusted; mislabeling an external source bypasses the check.
3. **Not an OS sandbox:** The compiler does not replace kernel-level isolation or runtime sandboxing.
4. **Side channels out of scope:** Timing, power, and cache side channels are not mitigated.
5. **`onayla` is a compile-time assertion:** `onaylı` is not runtime evidence of human consent; formal types cannot measure whether consent was free and informed.
6. **Fixed-point interpretation:** `gen2 == gen3` indicates build determinism for this source and toolchain, not absence of bugs or backdoors.
7. **Preprint, benchmark, and audit status:** This draft has not been peer-reviewed. `Mühür-240 v1.0` consists of synthetic paired examples (`82` unique texts in `120` benign rows), does not run `.töre` itself, and includes no end-to-end LLM agent evaluation.

### Reproducibility

Offline verification inside the open `github.com/torelang/tore` repository:

```sh
make -C dil verify
~/.elan/bin/lean kanit/ToreV02IfcKanit.lean
python3 olcum/uret_muhur_240.py && python3 olcum/eval_muhur_240_acik.py
```

---

## Acknowledgments and Independence Note

This work draws inspiration and public reference from the plain-Turkish tradition of **Yunus Emre and Anatolian folk poets**, open resources of the **Turkish Language Association (TDK)**, and public Turkish AI research shared by **TÜBİTAK BİLGEM (BILGEM-AI)**.

**Independence note:** `töre` is an independent project. There is no formal partnership or affiliation with any person or institution named here or in the references; none should be interpreted as endorsing or supporting `töre`.

---

## References

- Aikhenvald, A. Y. (2004). *Evidentiality*. Oxford University Press.
- Atatürk, M. K. (1937). *Geometri*. Devlet Basımevi, Istanbul.
- Austin, J. L. (1962). *How to Do Things with Words*. Oxford University Press.
- Bayram, M. A., et al. (2025). *Setting Standards in Turkish NLP: TR-MMLU for Large Language Model Evaluation*. `arXiv:2501.00593`.
- Bayram, M. A., et al. (2025). *Tokens with Meaning: A Hybrid Tokenization Approach for Turkish*. `arXiv:2508.14292`.
- Bayram, M. A. (2026). *Turkish MMLU Pro: Traceable Option Augmentation and Its Validity Limits in Turkish Multiple-Choice Evaluation*. `arXiv:2609.15467`.
- Debenedetti, E., et al. (2025). *Defeating Prompt Injections by Design (CaMeL)*. `arXiv:2503.18813`.
- Denning, D. E. (1976). A Lattice Model of Secure Information Flow. *Communications of the ACM*, 19(5), 236–243.
- Greshake, K., et al. (2023). *Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection*. `arXiv:2302.12173`.
- Katar, O., Yilmaz, E., Ulas, M., & Yildirim, O. (2026). *An Independent Single-Protocol Evaluation of the Bilge Turkish-First Open Models*. `arXiv:2612.28365`.
- Oflazer, K. (1994). Two-level description of Turkish morphology. *Literary and Linguistic Computing*, 9(2), 137–148.
- Oflazer, K., & Saraçlar, M. (Eds.). (2018). *Turkish Natural Language Processing*. Springer.
- Quine, W. V. O. (1940). *Mathematical Logic*. Harvard University Press.
- Sabelfeld, A., & Myers, A. C. (2003). Language-based information-flow security. *IEEE Journal on Selected Areas in Communications*, 21(1), 5–19.
- Sankar, S., Ganguly, D., Singh, V., et al. (2026). *LEANGUARD: Lean-Verified Guardrails for Tool-Using Agents*. `arXiv:2611.02332`.
- Searle, J. R. (1969). *Speech Acts: An Essay in the Philosophy of Language*. Cambridge University Press.
- Shannon, C. E. (1948). A Mathematical Theory of Communication. *Bell System Technical Journal*, 27(3), 379–423.
- Shao, J.-J., Yang, X.-W., Han, T., Guo, L.-Z., & Yin, H. (2026). *AI Agent Governance with Formal Verification*. `arXiv:2612.19882`.
- Slobin, D. I., & Aksu-Koç, A. A. (1982). Tense, aspect, and modality in the use of the Turkish evidential. In P. J. Hopper (Ed.), *Tense-Aspect: Between Semantics and Pragmatics*.
- Toraman, C., et al. (2026). *TurkBench: A Benchmark for Evaluating Turkish Large Language Models*. `arXiv:2601.07020`.
- Yunus Emre (13th–14th c.). *Divan*.
- Zenodo concept DOI: `10.5281/zenodo.25870849` (prior record: `10.5281/zenodo.24801140`, *Düşünme Alışkanlığa Dönüşünce*, CC BY 4.0).
