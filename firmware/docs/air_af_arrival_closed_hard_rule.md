# Air AF Arrival CLOSED — Hard Rule

**Applies to all roles** in `rignexo/firmware`. English in agentic docs.

**Why:** After AIRREC + host Direwolf/`atest` proved digi packets on the
product ADC path, agents kept reopening “maybe nothing arrived on air” as the
explanation for live `ok=0`. That is **forbidden** — it is a front-end excuse,
not engineering.

## CLOSED facts (do not re-litigate)

| Evidence | Result |
| --- | --- |
| AIRREC `airrec_20261126_040303` | ov=0 drop=0 |
| Host `atest` on that AF | **4/4** packets |
| In-tree DW offline on that AF | ok≥1 (DEC2 ok=3 class) |

**GPIO28 → ADC AF of decodable APRS class arrives.** Period.

## Forbidden

- Explaining Mode‑4 live `ok=0` primarily as “no digi / empty window / radio
  quiet” when the bench AF path is already proven.
- Queuing AIRREC / atest **only** to re-prove that packets exist.
- Implementer or architect notes that revive that excuse to avoid path work.

## Allowed

- New AIRREC as a **path probe** (compare live vs file semantics) — **labeled
  as path instrumentation**, never as “check if RF exists.”
- Live `ok=0` with fifo PASS ⇒ fault class is **our live decode path** (or a
  named, tool-backed mechanism) until falsified **without** denying AF arrival.

## Severity

Same class as science / fixture rules: rewrite the handoff; do not leave
“maybe no packets” as Current.
