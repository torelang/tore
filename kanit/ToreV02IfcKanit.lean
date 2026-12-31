/-
  ToreV02IfcKanit.lean — Saf Lean 4 (Mathlib bağımsız, 0 sorry)
  töre v0.2 çekirdek bilgi-akışı (IFC) tip sistemi ve güvenlik teoremleri.
  Kaynaklar (salt-okur modellenen açık dosyalar):
    - tore_v02/src/tore_ic.h (TIP_SAYI, TIP_SIR, TIP_VERI, TIP_ONAYLI)
    - tore_v02/src/tore_sozcuk.c:151–156 (tore_tip_birles)
    - tore_v02/src/tore_uret.c:227–232, 786–830 (maskele -> 0, onayla, gönder, emir)

  Açık kapsam sınırı (tore_v02/README.md ile uyumlu):
    - Bu model açık bilgi akışını (sır, veri, onaylı, sayı), maskele -> 0, onayla,
      gönder, emir, dallanma (ite) ve yakıtlı döngüyü (iken) kanıtlar.
    - Örtük denetim akışı (sır üzerine dallanma), dış FFI bildirimleri, zamanlama/yan
      kanallar ve C99 derleyici çeviri eşdeğerliği kapsam dışıdır.
-/

namespace ToreV02Ifc

/-- tore_ic.h: ToreTip etiket kümesi. -/
inductive ToreTip where
  | sayi
  | sir
  | veri
  | onayli
deriving DecidableEq, Repr

/-- tore_sozcuk.c:151–156: tore_tip_birles birebir karşılığı. -/
def birlesTip (a b : ToreTip) : ToreTip :=
  match a, b with
  | .sir, _ | _, .sir => .sir
  | .veri, _ | _, .veri => .veri
  | .onayli, .onayli => .onayli
  | _, _ => .sayi

/-- Güvenlik akış ilişkisi: src etiketli değer dst etiketli değişkene/kanala akabilir mi? -/
def canFlow (src dst : ToreTip) : Prop :=
  (src = .sir → dst = .sir) ∧
  (src = .veri → dst = .veri ∨ dst = .sir)

/-- Güvenilir etiket yüklemi (sır ve onaysız dış veri dışı: sayı / onaylı). -/
def isTrusted (t : ToreTip) : Prop :=
  t ≠ .sir ∧ t ≠ .veri

theorem birlesTip_comm (a b : ToreTip) : birlesTip a b = birlesTip b a := by
  cases a <;> cases b <;> rfl

theorem birlesTip_assoc (a b c : ToreTip) :
    birlesTip (birlesTip a b) c = birlesTip a (birlesTip b c) := by
  cases a <;> cases b <;> cases c <;> rfl

theorem birlesTip_idem (a : ToreTip) : birlesTip a a = a := by
  cases a <;> rfl

theorem birlesTip_sir_kapali (a b : ToreTip) (h : birlesTip a b ≠ .sir) :
    a ≠ .sir ∧ b ≠ .sir := by
  cases a <;> cases b <;> simp [birlesTip] at h ⊢

theorem birlesTip_guvenilir_kapali (a b : ToreTip) (h : isTrusted (birlesTip a b)) :
    isTrusted a ∧ isTrusted b := by
  cases a <;> cases b <;> simp [birlesTip, isTrusted] at h ⊢

theorem canFlow_not_sir {src dst : ToreTip} (hf : canFlow src dst) (hd : dst ≠ .sir) :
    src ≠ .sir := by
  intro hs
  exact hd (hf.1 hs)

theorem canFlow_trusted {src dst : ToreTip} (hf : canFlow src dst) (hd : isTrusted dst) :
    isTrusted src := by
  refine ⟨canFlow_not_sir hf hd.1, ?_⟩
  intro hv
  rcases hf.2 hv with rfl | rfl
  · exact hd.2 rfl
  · exact hd.1 rfl

abbrev Var := Nat
abbrev Store := Var → Int
abbrev Env := Var → ToreTip

def storeSet (σ : Store) (x : Var) (v : Int) : Store :=
  fun y => if y = x then v else σ y

inductive BinOp where
  | add
  | sub
  | mul
  | eq
  | lt
deriving DecidableEq, Repr

def evalBinOp (op : BinOp) (a b : Int) : Int :=
  match op with
  | .add => a + b
  | .sub => a - b
  | .mul => a * b
  | .eq => if a = b then 1 else 0
  | .lt => if a < b then 1 else 0

inductive Expr where
  | lit (n : Int)
  | var (x : Var)
  | binop (op : BinOp) (e1 e2 : Expr)
  | maskele (e : Expr)
  | onayla (e : Expr)
deriving Repr

/-- tore_uret.c:786–803: maskele sabit 0 üretir; onayla değeri geçirir. -/
def evalExpr (σ : Store) : Expr → Int
  | .lit n => n
  | .var x => σ x
  | .binop op e1 e2 => evalBinOp op (evalExpr σ e1) (evalExpr σ e2)
  | .maskele _ => 0
  | .onayla e => evalExpr σ e

/-- yıkıcı maskeleme (maskele -> 0) öncesi hipotetik zayıf maskele (özdeşlik): karşıt örnek kanıtı için. -/
def evalExprLeaky (σ : Store) : Expr → Int
  | .lit n => n
  | .var x => σ x
  | .binop op e1 e2 => evalBinOp op (evalExprLeaky σ e1) (evalExprLeaky σ e2)
  | .maskele e => evalExprLeaky σ e
  | .onayla e => evalExprLeaky σ e

inductive ExprOk (Γ : Env) : Expr → ToreTip → Prop where
  | lit (n : Int) : ExprOk Γ (.lit n) .sayi
  | var (x : Var) : ExprOk Γ (.var x) (Γ x)
  | binop (op : BinOp) {e1 e2 : Expr} {t1 t2 : ToreTip} :
      ExprOk Γ e1 t1 → ExprOk Γ e2 t2 → ExprOk Γ (.binop op e1 e2) (birlesTip t1 t2)
  | maskele {e : Expr} {t : ToreTip} :
      ExprOk Γ e t → ExprOk Γ (.maskele e) .sayi
  | onayla {e : Expr} {t : ToreTip} :
      ExprOk Γ e t → t ≠ .sir → ExprOk Γ (.onayla e) .onayli

/-- onayla içermeyen ifade yüklemi (bütünlük teoremi için). -/
def NoOnaylaExpr : Expr → Prop
  | .lit _ => True
  | .var _ => True
  | .binop _ e1 e2 => NoOnaylaExpr e1 ∧ NoOnaylaExpr e2
  | .maskele e => NoOnaylaExpr e
  | .onayla _ => False

inductive Stmt where
  | skip
  | assign (x : Var) (e : Expr)
  | gonder (e : Expr)
  | emir (e : Expr)
  | seq (s1 s2 : Stmt)
  | ite (cond : Expr) (s1 s2 : Stmt)
  | iken (cond : Expr) (body : Stmt)
deriving Repr

structure KanalCikti where
  gonder : List Int
  emir : List Int
deriving DecidableEq, Repr

def KanalCikti.bos : KanalCikti := ⟨[], []⟩

def KanalCikti.append (a b : KanalCikti) : KanalCikti :=
  ⟨a.gonder ++ b.gonder, a.emir ++ b.emir⟩

/-- Yakıtlı (TORE_IKEN_MAX_ADIM modeli) yapısal özyinelemeli çalıştırıcı. -/
def evalStmt : Nat → Store → Stmt → Store × KanalCikti
  | _, σ, .skip => (σ, KanalCikti.bos)
  | _, σ, .assign x e => (storeSet σ x (evalExpr σ e), KanalCikti.bos)
  | _, σ, .gonder e => (σ, ⟨[evalExpr σ e], []⟩)
  | _, σ, .emir e => (σ, ⟨[], [evalExpr σ e]⟩)
  | fuel, σ, .seq s1 s2 =>
      let r1 := evalStmt fuel σ s1
      let r2 := evalStmt fuel r1.1 s2
      (r2.1, r1.2.append r2.2)
  | fuel, σ, .ite cond s1 s2 =>
      if evalExpr σ cond ≠ 0 then evalStmt fuel σ s1 else evalStmt fuel σ s2
  | 0, σ, .iken _ _ => (σ, KanalCikti.bos)
  | fuel + 1, σ, .iken cond body =>
      if evalExpr σ cond ≠ 0 then
        let r1 := evalStmt fuel σ body
        let r2 := evalStmt fuel r1.1 (.iken cond body)
        (r2.1, r1.2.append r2.2)
      else (σ, KanalCikti.bos)

@[simp] theorem evalStmt_skip (f : Nat) (σ : Store) :
    evalStmt f σ .skip = (σ, KanalCikti.bos) := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_assign (f : Nat) (σ : Store) (x : Var) (e : Expr) :
    evalStmt f σ (.assign x e) = (storeSet σ x (evalExpr σ e), KanalCikti.bos) := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_gonder (f : Nat) (σ : Store) (e : Expr) :
    evalStmt f σ (.gonder e) = (σ, ⟨[evalExpr σ e], []⟩) := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_emir (f : Nat) (σ : Store) (e : Expr) :
    evalStmt f σ (.emir e) = (σ, ⟨[], [evalExpr σ e]⟩) := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_seq (f : Nat) (σ : Store) (s1 s2 : Stmt) :
    evalStmt f σ (.seq s1 s2) =
      let r1 := evalStmt f σ s1
      let r2 := evalStmt f r1.1 s2
      (r2.1, r1.2.append r2.2) := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_ite (f : Nat) (σ : Store) (c : Expr) (s1 s2 : Stmt) :
    evalStmt f σ (.ite c s1 s2) =
      if evalExpr σ c ≠ 0 then evalStmt f σ s1 else evalStmt f σ s2 := by cases f <;> rw [evalStmt]

@[simp] theorem evalStmt_iken_zero (σ : Store) (c : Expr) (b : Stmt) :
    evalStmt 0 σ (.iken c b) = (σ, KanalCikti.bos) := by rw [evalStmt]

@[simp] theorem evalStmt_iken_succ (f : Nat) (σ : Store) (c : Expr) (b : Stmt) :
    evalStmt (f + 1) σ (.iken c b) =
      if evalExpr σ c ≠ 0 then
        let r1 := evalStmt f σ b
        let r2 := evalStmt f r1.1 (.iken c b)
        (r2.1, r1.2.append r2.2)
      else (σ, KanalCikti.bos) := by rw [evalStmt]

/-- yıkıcı maskeleme (maskele -> 0) öncesi hipotetik zayıf çalıştırıcı (maskele = özdeşlik). -/
def evalStmtLeaky : Nat → Store → Stmt → Store × KanalCikti
  | _, σ, .skip => (σ, KanalCikti.bos)
  | _, σ, .assign x e => (storeSet σ x (evalExprLeaky σ e), KanalCikti.bos)
  | _, σ, .gonder e => (σ, ⟨[evalExprLeaky σ e], []⟩)
  | _, σ, .emir e => (σ, ⟨[], [evalExprLeaky σ e]⟩)
  | fuel, σ, .seq s1 s2 =>
      let r1 := evalStmtLeaky fuel σ s1
      let r2 := evalStmtLeaky fuel r1.1 s2
      (r2.1, r1.2.append r2.2)
  | fuel, σ, .ite cond s1 s2 =>
      if evalExprLeaky σ cond ≠ 0 then evalStmtLeaky fuel σ s1 else evalStmtLeaky fuel σ s2
  | 0, σ, .iken _ _ => (σ, KanalCikti.bos)
  | fuel + 1, σ, .iken cond body =>
      if evalExprLeaky σ cond ≠ 0 then
        let r1 := evalStmtLeaky fuel σ body
        let r2 := evalStmtLeaky fuel r1.1 (.iken cond body)
        (r2.1, r1.2.append r2.2)
      else (σ, KanalCikti.bos)

/-- tore_v02 IFC deyim kuralları (açık akış: koşullar sır olamaz). -/
inductive StmtOk (Γ : Env) : Stmt → Prop where
  | skip : StmtOk Γ .skip
  | assign {x : Var} {e : Expr} {t : ToreTip} :
      ExprOk Γ e t → canFlow t (Γ x) → StmtOk Γ (.assign x e)
  | gonder {e : Expr} {t : ToreTip} :
      ExprOk Γ e t → t ≠ .sir → StmtOk Γ (.gonder e)
  | emir {e : Expr} {t : ToreTip} :
      ExprOk Γ e t → isTrusted t → StmtOk Γ (.emir e)
  | seq {s1 s2 : Stmt} :
      StmtOk Γ s1 → StmtOk Γ s2 → StmtOk Γ (.seq s1 s2)
  | ite {cond : Expr} {t : ToreTip} {s1 s2 : Stmt} :
      ExprOk Γ cond t → t ≠ .sir → StmtOk Γ s1 → StmtOk Γ s2 → StmtOk Γ (.ite cond s1 s2)
  | iken {cond : Expr} {t : ToreTip} {body : Stmt} :
      ExprOk Γ cond t → t ≠ .sir → StmtOk Γ body → StmtOk Γ (.iken cond body)

/-- onayla içermeyen deyim yüklemi. -/
def NoOnayla : Stmt → Prop
  | .skip => True
  | .assign _ e => NoOnaylaExpr e
  | .gonder e => NoOnaylaExpr e
  | .emir e => NoOnaylaExpr e
  | .seq s1 s2 => NoOnayla s1 ∧ NoOnayla s2
  | .ite cond s1 s2 => NoOnaylaExpr cond ∧ NoOnayla s1 ∧ NoOnayla s2
  | .iken cond body => NoOnaylaExpr cond ∧ NoOnayla body

/-- Bütünlük için dallanma ve döngü koşullarının güvenilir (sayı/onaylı) olması. -/
inductive TrustedCond (Γ : Env) : Stmt → Prop where
  | skip : TrustedCond Γ .skip
  | assign {x : Var} {e : Expr} : TrustedCond Γ (.assign x e)
  | gonder {e : Expr} : TrustedCond Γ (.gonder e)
  | emir {e : Expr} : TrustedCond Γ (.emir e)
  | seq {s1 s2 : Stmt} : TrustedCond Γ s1 → TrustedCond Γ s2 → TrustedCond Γ (.seq s1 s2)
  | ite {cond : Expr} {t : ToreTip} {s1 s2 : Stmt} :
      ExprOk Γ cond t → isTrusted t →
      TrustedCond Γ s1 → TrustedCond Γ s2 → TrustedCond Γ (.ite cond s1 s2)
  | iken {cond : Expr} {t : ToreTip} {body : Stmt} :
      ExprOk Γ cond t → isTrusted t →
      TrustedCond Γ body → TrustedCond Γ (.iken cond body)

/-- Gizlilik eşdeğerliği: sır olmayan tüm değişkenler iki bellekte aynı. -/
def lowEq (Γ : Env) (σ₁ σ₂ : Store) : Prop :=
  ∀ x, Γ x ≠ .sir → σ₁ x = σ₂ x

/-- Bütünlük eşdeğerliği: ne sır ne onaysız veri olan tüm değişkenler aynı. -/
def trustedEq (Γ : Env) (σ₁ σ₂ : Store) : Prop :=
  ∀ x, isTrusted (Γ x) → σ₁ x = σ₂ x

/-- İfade gizlilik lemması: sır olmayan ifade iki düşük-eşdeğer bellekte aynı değeri verir. -/
theorem expr_tini_gizlilik {Γ : Env} {e : Expr} {t : ToreTip}
    (ht : ExprOk Γ e t) (hns : t ≠ .sir)
    {σ₁ σ₂ : Store} (heq : lowEq Γ σ₁ σ₂) :
    evalExpr σ₁ e = evalExpr σ₂ e := by
  induction ht with
  | lit _ => rfl
  | var x => exact heq x hns
  | binop op _ _ ih1 ih2 =>
      have ⟨h1, h2⟩ := birlesTip_sir_kapali _ _ hns
      simp [evalExpr, ih1 h1, ih2 h2]
  | maskele _ => rfl
  | onayla _ hnot ih => exact ih hnot

private theorem stmt_tini_helper (Γ : Env) (fuel : Nat)
    (hiken : ∀ cond body σ₁ σ₂,
      StmtOk Γ (.iken cond body) → lowEq Γ σ₁ σ₂ →
      lowEq Γ (evalStmt fuel σ₁ (.iken cond body)).1 (evalStmt fuel σ₂ (.iken cond body)).1 ∧
      (evalStmt fuel σ₁ (.iken cond body)).2 = (evalStmt fuel σ₂ (.iken cond body)).2)
    {s : Stmt} (hs : StmtOk Γ s) :
    ∀ {σ₁ σ₂ : Store}, lowEq Γ σ₁ σ₂ →
      lowEq Γ (evalStmt fuel σ₁ s).1 (evalStmt fuel σ₂ s).1 ∧
      (evalStmt fuel σ₁ s).2 = (evalStmt fuel σ₂ s).2 := by
  induction hs with
  | skip =>
      intro σ₁ σ₂ heq
      simp [heq]
  | @assign x e t he hf =>
      intro σ₁ σ₂ heq
      refine ⟨?_, by simp⟩
      intro y hy
      by_cases hyx : y = x
      · subst hyx
        have hns : t ≠ .sir := canFlow_not_sir hf hy
        simp [storeSet, expr_tini_gizlilik he hns heq]
      · simp [storeSet, hyx, heq y hy]
  | gonder he hns =>
      intro σ₁ σ₂ heq
      simp [heq, expr_tini_gizlilik he hns heq]
  | emir he htr =>
      intro σ₁ σ₂ heq
      simp [heq, expr_tini_gizlilik he htr.1 heq]
  | seq _ _ ih1 ih2 =>
      intro σ₁ σ₂ heq
      have ⟨hm, ho1⟩ := ih1 heq
      have ⟨hf, ho2⟩ := ih2 hm
      simp [ho1, ho2, hf]
  | ite hc hns _ _ ih1 ih2 =>
      intro σ₁ σ₂ heq
      have hcond := expr_tini_gizlilik hc hns heq
      simp only [evalStmt_ite, hcond]
      split
      · exact ih1 heq
      · exact ih2 heq
  | iken hc hns hb _ =>
      intro σ₁ σ₂ heq
      exact hiken _ _ σ₁ σ₂ (.iken hc hns hb) heq

/-- Ana Teorem 1 — Gizlilik (TINI): tip-geçerli töre v0.2 programı sırları gönder/emir kanalına sızdıramaz. -/
theorem tore_v02_tini_gizlilik (Γ : Env) (fuel : Nat)
    {s : Stmt} (hs : StmtOk Γ s)
    {σ₁ σ₂ : Store} (heq : lowEq Γ σ₁ σ₂) :
    lowEq Γ (evalStmt fuel σ₁ s).1 (evalStmt fuel σ₂ s).1 ∧
    (evalStmt fuel σ₁ s).2.gonder = (evalStmt fuel σ₂ s).2.gonder ∧
    (evalStmt fuel σ₁ s).2.emir = (evalStmt fuel σ₂ s).2.emir := by
  have hall : ∀ (f : Nat) {st : Stmt}, StmtOk Γ st →
      ∀ {a b : Store}, lowEq Γ a b →
        lowEq Γ (evalStmt f a st).1 (evalStmt f b st).1 ∧
        (evalStmt f a st).2 = (evalStmt f b st).2 := by
    intro f
    induction f with
    | zero =>
        intro st hst a b hab
        refine stmt_tini_helper Γ 0 ?_ hst hab
        intro cond body x y _ hxy
        simp [hxy]
    | succ k ih =>
        intro st hst a b hab
        refine stmt_tini_helper Γ (k + 1) ?_ hst hab
        intro cond body x y hwhile hxy
        cases hwhile with
        | iken hc hns hb =>
            have hcond := expr_tini_gizlilik hc hns hxy
            simp only [evalStmt_iken_succ, hcond]
            split
            · have ⟨hm, ho1⟩ := ih hb hxy
              have ⟨hf, ho2⟩ := ih (.iken hc hns hb) hm
              exact ⟨hf, by simp [ho1, ho2]⟩
            · exact ⟨hxy, rfl⟩
  have ⟨hlow, hout⟩ := hall fuel hs heq
  exact ⟨hlow, congrArg KanalCikti.gonder hout, congrArg KanalCikti.emir hout⟩

/-- İfade bütünlük lemması: onayla içermeyen güvenilir ifade onaysız veriden etkilenmez. -/
theorem expr_butunluk {Γ : Env} {e : Expr} {t : ToreTip}
    (ht : ExprOk Γ e t) (hno : NoOnaylaExpr e) (htr : isTrusted t)
    {σ₁ σ₂ : Store} (heq : trustedEq Γ σ₁ σ₂) :
    evalExpr σ₁ e = evalExpr σ₂ e := by
  induction ht with
  | lit _ => rfl
  | var x => exact heq x htr
  | binop op _ _ ih1 ih2 =>
      have ⟨h1, h2⟩ := birlesTip_guvenilir_kapali _ _ htr
      simp [evalExpr, ih1 hno.1 h1, ih2 hno.2 h2]
  | maskele _ => rfl
  | onayla _ _ => exact False.elim hno

private theorem stmt_butunluk_helper (Γ : Env) (fuel : Nat)
    (hiken : ∀ cond body σ₁ σ₂,
      StmtOk Γ (.iken cond body) → NoOnayla (.iken cond body) →
      TrustedCond Γ (.iken cond body) → trustedEq Γ σ₁ σ₂ →
      trustedEq Γ (evalStmt fuel σ₁ (.iken cond body)).1 (evalStmt fuel σ₂ (.iken cond body)).1 ∧
      (evalStmt fuel σ₁ (.iken cond body)).2.emir = (evalStmt fuel σ₂ (.iken cond body)).2.emir)
    {s : Stmt} (hs : StmtOk Γ s) (hno : NoOnayla s) (htc : TrustedCond Γ s) :
    ∀ {σ₁ σ₂ : Store}, trustedEq Γ σ₁ σ₂ →
      trustedEq Γ (evalStmt fuel σ₁ s).1 (evalStmt fuel σ₂ s).1 ∧
      (evalStmt fuel σ₁ s).2.emir = (evalStmt fuel σ₂ s).2.emir := by
  induction hs with
  | skip =>
      intro σ₁ σ₂ heq
      simp [heq]
  | @assign x e t he hf =>
      intro σ₁ σ₂ heq
      refine ⟨?_, by simp⟩
      intro y hy
      by_cases hyx : y = x
      · subst hyx
        have hte : isTrusted t := canFlow_trusted hf hy
        simp [storeSet, expr_butunluk he hno hte heq]
      · simp [storeSet, hyx, heq y hy]
  | gonder _ _ =>
      intro σ₁ σ₂ heq
      simp [heq]
  | emir he htr =>
      intro σ₁ σ₂ heq
      simp [heq, expr_butunluk he hno htr heq]
  | seq _ _ ih1 ih2 =>
      intro σ₁ σ₂ heq
      cases htc with
      | seq htc1 htc2 =>
          have ⟨hm, ho1⟩ := ih1 hno.1 htc1 heq
          have ⟨hf, ho2⟩ := ih2 hno.2 htc2 hm
          simp [KanalCikti.append, ho1, ho2, hf]
  | ite hc _ _ _ ih1 ih2 =>
      intro σ₁ σ₂ heq
      cases htc with
      | ite hc' htr' htc1 htc2 =>
          have hcond := expr_butunluk hc' hno.1 htr' heq
          simp only [evalStmt_ite, hcond]
          split
          · exact ih1 hno.2.1 htc1 heq
          · exact ih2 hno.2.2 htc2 heq
  | iken hc hns hb _ =>
      intro σ₁ σ₂ heq
      exact hiken _ _ σ₁ σ₂ (.iken hc hns hb) hno htc heq

/-- Ana Teorem 2 — Bütünlük (veri -> emir koruması): onayla olmadan dış veri emir kanalını değiştiremez. -/
theorem tore_v02_butunluk_veri_emir (Γ : Env) (fuel : Nat)
    {s : Stmt} (hs : StmtOk Γ s) (hno : NoOnayla s) (htc : TrustedCond Γ s)
    {σ₁ σ₂ : Store} (heq : trustedEq Γ σ₁ σ₂) :
    trustedEq Γ (evalStmt fuel σ₁ s).1 (evalStmt fuel σ₂ s).1 ∧
    (evalStmt fuel σ₁ s).2.emir = (evalStmt fuel σ₂ s).2.emir := by
  have hall : ∀ (f : Nat) {st : Stmt}, StmtOk Γ st → NoOnayla st → TrustedCond Γ st →
      ∀ {a b : Store}, trustedEq Γ a b →
        trustedEq Γ (evalStmt f a st).1 (evalStmt f b st).1 ∧
        (evalStmt f a st).2.emir = (evalStmt f b st).2.emir := by
    intro f
    induction f with
    | zero =>
        intro st hst hno' htc' a b hab
        refine stmt_butunluk_helper Γ 0 ?_ hst hno' htc' hab
        intro cond body x y _ _ _ hxy
        simp [hxy]
    | succ k ih =>
        intro st hst hno' htc' a b hab
        refine stmt_butunluk_helper Γ (k + 1) ?_ hst hno' htc' hab
        intro cond body x y hwhile hnoW htcW hxy
        cases hwhile with
        | iken hc hns hb =>
            cases htcW with
            | iken hc' htr' htcB =>
                have hcond := expr_butunluk hc' hnoW.1 htr' hxy
                simp only [evalStmt_iken_succ, hcond]
                split
                · have ⟨hm, ho1⟩ := ih hb hnoW.2 htcB hxy
                  have ⟨hf, ho2⟩ := ih (.iken hc hns hb) hnoW (.iken hc' htr' htcB) hm
                  exact ⟨hf, by simp [KanalCikti.append, ho1, ho2]⟩
                · exact ⟨hxy, rfl⟩
  exact hall fuel hs hno htc heq

/-- Ana Teorem 3 — yıkıcı maskeleme (maskele -> 0) düzeltmesinin matematiksel zorunluluğu:
    maskele özdeşlik olsaydı, tip-geçerli `gonder (maskele sir_var)` programı
    iki farklı sır girdisinde (1 vs 2) farklı gönder çıktısı üretip TINI'yi bozardı. -/
theorem maskele_ozdeslik_tini_bozar :
    let Γ : Env := fun _ => .sir
    let σ₁ : Store := fun _ => 1
    let σ₂ : Store := fun _ => 2
    let p : Stmt := .gonder (.maskele (.var 0))
    StmtOk Γ p ∧
    lowEq Γ σ₁ σ₂ ∧
    (evalStmtLeaky 1 σ₁ p).2.gonder ≠ (evalStmtLeaky 1 σ₂ p).2.gonder ∧
    (evalStmt 1 σ₁ p).2.gonder = (evalStmt 1 σ₂ p).2.gonder := by
  refine ⟨StmtOk.gonder (ExprOk.maskele (ExprOk.var 0)) (by decide), ?_, ?_, ?_⟩
  · intro x hx
    exact False.elim (hx rfl)
  · simp [evalStmtLeaky, evalExprLeaky]
  · simp [evalExpr]

#print axioms birlesTip_comm
#print axioms birlesTip_assoc
#print axioms expr_tini_gizlilik
#print axioms tore_v02_tini_gizlilik
#print axioms expr_butunluk
#print axioms tore_v02_butunluk_veri_emir
#print axioms maskele_ozdeslik_tini_bozar

end ToreV02Ifc
