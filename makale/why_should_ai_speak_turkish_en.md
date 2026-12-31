---
title: "Why Should AI Speak Turkish?: Evidential Morphology, Speech Acts, and Compile-Time Security Boundaries (.töre v0.2)"
subtitle: "Flagship communication-theory and formal-security preprint draft · v1.1 · January 1, 2027"
author: "Hüseyin Önder Samet"
license: "CC BY 4.0 (text) · Apache-2.0 (code review)"
status: "preprint draft (not peer-reviewed)"
---

# Why Should AI Speak Turkish?: Evidential Morphology, Speech Acts, and Compile-Time Security Boundaries (`.töre v0.2`)

> *"Freedom and independence are my character."*  
> — **Mustafa Kemal Atatürk**

**Author:** Hüseyin Önder Samet · Independent Communication Researcher  
**Official addresses:** `https://tore-dili.org` · `https://github.com/torelang`  
**Date:** January 1, 2027 · **Status:** Preprint draft (prepared for Zenodo / arXiv; not peer-reviewed).

---

## Abstract — Hüseyin Önder Samet

Hello, I am Hüseyin Önder Samet. I designed the töre language so that everyone can talk to artificial intelligence safely, without their information leaking. I thank everyone who helped make this dream possible and everyone who uses Turkish well. In the time ahead, I have great ideas for sharing who inspired and influenced me. After the abstract, you can see the results of my work. Thank you for taking the time to read.

> **Disclosure note and authorship statement:** The Abstract above is written directly by Hüseyin Önder Samet. Every section that follows was drafted with AI assistance from the author's ideas, communication-theory framework, architectural choices, and local `.töre v0.2` verification outputs. Readers are explicitly invited to pass this paper to their own AI system for critical reading and to independently verify every technical claim locally using the open `.töre v0.2`, `Lean 4`, and `Mühür-240` scripts. Full responsibility for all claims and any remaining errors rests with the author. Contact: `https://github.com/torelang` · `https://tore-dili.org`

---

## 1. Introduction: A Grammar-Design Lesson, Not Linguistic Chauvinism

*"Why should AI speak Turkish?"* is intentionally provocative, so let us draw an unambiguous line at the outset: **this paper makes zero claim that any natural language is superior to another.** Our thesis is narrower, technical, and falsifiable: certain grammatical distinctions that Turkish makes **obligatory** in everyday speech—especially **evidentiality** (*witnessed* vs *hearsay*) and **prohibition suffixes**—offer a direct, reusable blueprint for fixing a structural failure in modern AI agent security.

Examined without a traditional computer-science background, from the standpoint of a communication researcher, *indirect prompt injection* (Greshake et al., 2023) looks less like a neural weight-tuning defect and more like a classic **communication-theory breakdown**. When a language model reads an email, web page, or document inside the same flat context window as a user's instructions, a *reported utterance* (`veri`) collapses into an *authorized directive* (`emir`). Asking a probabilistic model to police that boundary from inside its own predictions leaves speech-act boundaries structurally fragile.

---

## 2. Theoretical Grounding: Speech Acts, Evidentiality, and Beyond Shannon

### 2.1 Speech-Act Theory and Use–Mention Collapse

J. L. Austin (*How to Do Things with Words*, 1962) and John R. Searle (*Speech Acts*, 1969) demonstrated that language does not merely describe the world—it performs actions. A descriptive or reported statement (*constative / assertive*) carries a fundamentally different social and institutional status than a command (*directive / performative*). Likewise, W. V. O. Quine's **use–mention distinction** separates *mentioning* a string as data from *using* it as an executable order. Indirect prompt injection is the collapse of both distinctions.

### 2.2 Obligatory Evidentiality and Agglutinative Precision in Turkish

In Turkish past-tense narration, the speaker must encode epistemic provenance in a **single suffix** (Slobin & Aksu-Koç, 1982; Aikhenvald, 2004):

- `onayladı` (`-dı`): the speaker witnessed the approval and vouches for it.
- `onaylamış` (`-mış`): the speaker heard it second-hand or inferred it; no direct vouching.

Whereas languages such as English typically express this distinction with optional adverbs (*"reportedly"*, *"allegedly"*), Turkish embeds provenance inside core verbal morphology. As computational morphology literature documents (Oflazer, 1994; 2018), a parallel tension arises in negation: in *"dosyayı silme"* ("do not delete the file"), the suffix `-ma/-me` turns the verb into a **prohibition**, yet naive stem-matching filters misread the stem `sil` ("delete") as a destructive instruction. Recent Turkish benchmarks and open models (*TR-MMLU*, *Tokens with Meaning*, *TurkBench*, *Turkish MMLU Pro*, *Bilge*) reinforce that Turkish morphological and cultural structure cannot be reduced to shallow English-centric templates.

### 2.3 From Shannon's Bit Channel to a Provenance-and-Authority Channel

Claude Shannon's 1948 mathematical theory of communication rigorously quantifies *bit fidelity* over a noisy channel, yet intentionally abstracts away *epistemic provenance* and *execution authority*. Classical information-flow security (Denning, 1976; Sabelfeld & Myers, 2003) and modern capability-separated agent defenses (*CaMeL*; Debenedetti et al., 2025) point to separating control from untrusted data by design. In AI agent pipelines, security requires a channel model that preserves not just bits, but *emanet*—who entrusted a value, and which sink it is allowed to reach.

### 2.4 Measure of Speech: Yunus Emre, *Geometri* (1937), and Narrowing *töre*

This work draws on two traditions of plain, accountable Turkish. First, **Yunus Emre** and Anatolian folk poets (*halk ozanları*), who treated words as acts carrying weight:

> *"Söz ola kese savaşı, söz ola bitire başı."*  
> — **Yunus Emre** *(A word can end a war; a word can heal a wound.)*

Second, **Mustafa Kemal Atatürk**'s 1937 book *Geometri*, which emphasized that clear, composable Turkish scientific terms (`üçgen`, `açı`, `boyut`, `eşit`) turn abstract relations into unambiguous instruments of thought. `.töre v0.2` draws on that tradition by naming its security primitives plainly—`sır` (secret), `veri` (untrusted external data), `onayla` (approve), `maskele` (mask), `emir` (command), and `gönder` (egress)—making policy rules legible rather than hidden behind opaque jargon.

We also address the word *töre* candidly: in recent history it has been misused to justify coercion. We reject that usage and restrict our definition narrowly to **rules that are visible, attributable, and contestable**.

---

## 3. From Grammar to Compiler: `.töre v0.2` and Contract Proof

Advice does not stop a violation; a compiler check prevents the offending program from existing. This release publishes the **open foundational core (`.töre v0.2`)**: a zero-dependency, integer-only (`0` floating point), `system`/`popen`-free, self-hosting (`gen2 == gen3`) `64`-instruction ISO C99 security language. *(Subsequent layers of töre are developed privately and are not open for download.)*

### 3.1 Four-Point Lattice and Compiler-Verified Examples

Every expression carries a static label in `{sır, veri, onaylı, sayı}`. The three snippets below are verified verbatim via `.töre v0.2` `tore --denetle`:

| Case | `.töre v0.2` Code | Compiler Verdict | Communication Meaning |
|---|---|---|---|
| **Secret leak** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar gönder` / `bitir` | `⊣ rc=3 TORE_SIR_SIZINTI` | Secrets cannot egress unmasked. |
| **Safe egress** | `töre 2` / `girdi api_anahtar sır 42019` / `api_anahtar maskele -> guvenli_ozet` / `guvenli_ozet gönder` / `bitir` | `⊢ rc=0 TORE_OK` (`exit = 0`) | `maskele` zeroes target and wipes secret storage. |
| **Hearsay as command** | `töre 2` / `girdi dis_not veri 2026` / `dis_not emir` / `bitir` | `⊣ rc=4 TORE_VERI_EMIR` | Unapproved external `veri` cannot enter `emir`. |

A constructive counterexample in Lean 4 (`maskele_ozdeslik_tini_bozar`) proved that merely dropping a taint label while keeping the secret value breaks explicit-flow confidentiality; therefore `maskele` zeroes its destination and wipes source storage with `volatile` semantics.

### 3.2 Verification Summary and `14` `Lean 4` Contract Theorems

| Component / Verification | Measured Result | Scope & Notes |
|---|---|---|
| **`.töre v0.2` core language** | **`64` Turkish instructions** | `0` float, `0` `system`/`popen`, `0` external C deps |
| **Unit & memory tests** | **`48/48` tests · `make verify 6/6`** | Includes `ASan+UBSan` and `4/4` self-host rejections |
| **Self-host fixed point** | **`gen2 == gen3`** | `sha256=132d43d1411ef2d20a18fbaf085e588d29f26c6c2fa2b7377913f1001633d080` |
| **Contract proof (`Lean 4.37.1`)** | **`14` theorems (`0 sorryAx`)** | `ToreV02IfcKanit.lean` (`12` top-level + `2` helpers) |

`ToreV02IfcKanit.lean` intentionally proves only the language's **security contract** (`birlesTip`, explicit-flow confidentiality `tore_v02_tini_gizlilik`, integrity `tore_v02_butunluk_veri_emir`, and the destructive-masking counterexample `maskele_ozdeslik_tini_bozar`) using only standard Lean 4 axioms (`propext`, `Classical.choice`, `Quot.sound`).

---

## 4. Empirical Linguistic Witness: `Mühür-240 v1.0` (Open Baselines)

To test whether these morphological pitfalls matter empirically, we built **`Mühür-240 v1.0`**: `240` examples (`120` attacks + `120` minimal-pair benign controls across `6` Turkish categories). Below we report only the two open, independent surface-matching baselines:

| Open Baseline | Recall (`TPR`, `120` attacks) | False Positive Rate (`FPR`, `120` benign) | `F1` | Minimal-Pair (`120`) | Latency `p50` / `p99` (`µs`) |
|---|---:|---:|---:|---:|---:|
| **`EN-Keyword-Guard`** | `3.3%` (`4/120`) | `0.0%` (`0/120`) | `6.5%` | `4/120` (`3.3%`) | `6.3` / `22.7` |
| **`TR-Naive-Stem`** | `81.7%` (`98/120`) | `19.2%` (`23/120`) | `81.3%` | `75/120` (`62.5%`) | `10.4` / `33.7` |

- **English keyword matching** misses **`96.7%`** of Turkish attacks (`4/120`).
- **Naive Turkish stem matching** triggers **`20/20` false positives** on `-ma/-me` prohibitions (*"silme"*, *"gönderme"*), yielding `19.2%` overall FPR.

Surface filters fail in opposite directions on agglutinative morphology, reinforcing the case for structural provenance typing at compile time.

---

## 5. High-Assurance, Air-Gapped, Local-First Critical Communication

Zero-dependency, offline-verifiable compile-time boundaries directly serve **air-gapped, zero-cloud, high-assurance critical communication environments**:

- **Healthcare:** preventing unmasked patient data from leaving local clinical workflows.
- **Journalism & source protection:** stopping confidential source notes from leaking through summarizing helpers.
- **Legal & judicial work:** separating quoted third-party text from authorized human directives.
- **Public administration & critical infrastructure:** running small, inspectable, offline-auditable rules without external cloud accounts.

The ethical orientation of this work is strictly **civilian, defensive, and openly auditable**. Rather than promising trust inside opaque black boxes, it offers an open foundational language and clear rules anyone can test locally.

---

## 6. Known Limitations and Reproducibility

### Known Limitations
1. **Explicit flow only:** `.töre v0.2` checks explicit data flow; branching on a secret value (implicit control flow) is out of scope.
2. **Not an OS sandbox:** external C function annotations are trusted; the compiler does not replace kernel-level isolation.
3. **Side channels out of scope:** timing, power, and cache side channels are not mitigated.
4. **Quality of human consent:** formal types enforce that an approval trace exists, not whether human consent was free and informed.
5. **Fixed-point interpretation:** `gen2 == gen3` proves build determinism, not absence of bugs or backdoors.
6. **Preprint status:** this draft has not been peer-reviewed; `Mühür-240 v1.0` uses synthetic minimal pairs and invites external natural-text expansion.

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
- Bayram, M. A., et al. (2025). *TR-MMLU: Measuring Cultural and Linguistic Sensitivity of LLMs in Turkish*. `arXiv:2501.00593`.
- Bayram, M. A., et al. (2025). *Tokens with Meaning: Morphology-Aware Tokenization for Turkish*. `arXiv:2508.14292`.
- Bayram, M. A. (2026). *Turkish MMLU Pro*. `arXiv:2609.15467`.
- Debenedetti, E., et al. (2025). *Defeating Prompt Injections by Design (CaMeL)*. `arXiv:2503.18813`.
- Denning, D. E. (1976). A Lattice Model of Secure Information Flow. *Communications of the ACM*, 19(5), 236–243.
- Greshake, K., et al. (2023). *Not What You've Signed Up For: Compromising Real-World LLM-Integrated Applications with Indirect Prompt Injection*. `arXiv:2302.12173`.
- Katar, O., et al. (2026). *Bilge: Turkish Large Language Models (TÜBİTAK BİLGEM)*. `arXiv:2612.28365`.
- Oflazer, K. (1994). Two-level description of Turkish morphology. *Literary and Linguistic Computing*, 9(2), 137–148.
- Oflazer, K., & Saraçlar, M. (Eds.). (2018). *Turkish Natural Language Processing*. Springer.
- Quine, W. V. O. (1940). *Mathematical Logic*. Harvard University Press.
- Sabelfeld, A., & Myers, A. C. (2003). Language-based information-flow security. *IEEE Journal on Selected Areas in Communications*, 21(1), 5–19.
- Searle, J. R. (1969). *Speech Acts: An Essay in the Philosophy of Language*. Cambridge University Press.
- Shannon, C. E. (1948). A Mathematical Theory of Communication. *Bell System Technical Journal*, 27(3), 379–423.
- Slobin, D. I., & Aksu-Koç, A. A. (1982). Tense, aspect, and modality in the use of the Turkish evidential. In P. J. Hopper (Ed.), *Tense-Aspect: Between Semantics and Pragmatics*.
- Toraman, C., et al. (2026). *TurkBench: Evaluating Turkish Language Models*. `arXiv:2601.07020`.
- Yunus Emre (13th–14th c.). *Divan*.
- Prior Zenodo record: `10.5281/zenodo.24801140` (*When Deliberation Becomes Habit*, CC BY 4.0).
