# Same-Discriminator Bits Hard Rule

**Applies to every role** in `rignexo/firmware` (architect, implementer,
tester). Immutable with Measurement, Science, and Fixture hard rules.
English in agentic docs.

**Why it exists:** Feeding bit dumps from discriminator A into trials of
algorithm B (another discr, sync, or “would this HDLC work on those bits”)
is **nonsensical**. Those bits already embed A’s decisions. Scoring B on A’s
bitstream does not measure B.

## Core law

**Bits under test MUST come from the discriminator (and sync) under test.**

For any candidate demod path `D` (e.g. Goertzel HARD, Goertzel SOFT, delay
discriminator, correlator):

1. **Offline A/B:** re-demodulate the **same AF/PCM** through `D` (and through
   the baseline). Compare FRAME1 / metrics on **bits that `D` just produced**.
2. **Air / device:** new `BITS ARM`/`DUMP` (or equivalent) **with `D` as the
   live path**. Ingest that dump only. Do not reuse BITS1/2/3 dumps to claim
   BITS4 (or any other discr) works.
3. **Downstream only:** NRZI / HDLC / FCS / KISS may be exercised on a dump
   solely to score **that dump’s** bit quality — never as a proxy for a
   different discriminator.

## Forbidden

| Forbidden | Why |
| --- | --- |
| Run FRAME1 / NRZI / “new sync” on a dump from another discr and call it a test of the new discr | Bits are frozen decisions of the old path |
| Offline “A/B” that only swaps post-bit algorithms on a fixed foreign bitfile while claiming discr change | Measures protocol on foreign bits, not the discr |
| Air gate for path `D` using an older dump id from path `E` | Wrong production path |
| Architect handoff that accepts “reuse BITS2 dump for BITS4 discr proof” | Violates this law |

## Allowed

| Allowed | Example |
| --- | --- |
| Re-demod same WAV with HARD vs SOFT vs DELAY → each produces its own bits → FRAME1 each | True discr A/B |
| New air dump after flashing default DELAY → FRAME1 that log | True air gate for DELAY |
| Historical dumps kept as **evidence of that past path only** (BITS2 numbers stay BITS2) | Archive / compare tables |
| Synth bit vectors for HDLC unit tests (not claimed as live discr proof) | Protocol layer only |

## Gate language

- Offline: `frames_from_offline_wav` (or equal) MUST name **which discr/sync**
  produced the bits.
- Air: `frames_from_air_dump=YES` ONLY for a dump whose STAT/DUMP id and
  `discr=`/`sync=` match the candidate under test.
- Cross-discr bit reuse ⇒ result is **INVALID** for the new discr (may still
  be cited as history of the old path).

## Related

- [`measurement_evidence_hard_rule.md`](measurement_evidence_hard_rule.md)
- [`architect_science_hard_rule.md`](architect_science_hard_rule.md)
- [`fixture_not_product_truth.md`](fixture_not_product_truth.md)
- Decision **D66** (`agent-workspaces/architect/decisions.md`)
