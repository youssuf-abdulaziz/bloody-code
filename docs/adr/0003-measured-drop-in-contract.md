# ADR 0003 — "Drop-in replacement" is a measured contract, not a slogan

- **Status:** Proposed — planning baseline; thresholds are release gates and require owner sign-off to amend
- **Date:** 2026-12-29
- **Deciders:** project owner; product lead; engineering lead; compatibility lead
- **Related:** [Compatibility contract](../compatibility.md) · [Roadmap](../roadmap.md) · [ADR 0001](0001-blood-first-with-extension-sidecar.md)

## Context

The goal says "the final product must be a drop-in replacement for VS Code." Taken literally, that could mean reproducing all of VS Code: every feature, every API, every extension, Microsoft's Marketplace, Settings Sync, Remote-SSH, Copilot, and every service they depend on. That target is **not achievable or claimable**:

- Several of the most visible VS Code features are proprietary Microsoft services that a third-party client cannot legally or technically provide (Microsoft Marketplace, Remote-SSH/Live Share, Settings Sync, Copilot).
- Some extensions are closed-source, service-bound, or depend on unstable proposed APIs.
- Even among open-source extensions, "works" spans a spectrum from activation to deep workflow parity, and VS Code's API and behavior change continuously (current baseline `1.136.x`).
- A vague promise invites either scope creep (chasing every extension) or an early, unearned marketing claim that damages trust.

At the same time, the user-facing expectation is concrete and legitimate: **"I can move off VS Code without changing my project, shortcuts, CLI scripts, or the extensions I use."** The plan needs a definition that is honest, testable, and strong enough to be meaningful.

## Decision

1. **"Drop-in replacement" is a defined, measured state, reached only at compatibility level D5 (release 1.0).** Before that, releases use the earned ladder label (D0–D4) with a qualifier. The definition and exclusions live in [compatibility.md](../compatibility.md).

2. **Compatibility is expressed as a cumulative ladder:**

   | Level | Name | Release | Core claim |
   |---|---|---|---|
   | D0 | Core | `0.1.0` | Single-folder native editor for Blood and text; core shortcuts |
   | D1 | Daily driver | `0.2.0` | Multi-cursor, splits, search, large files, all 3 OSes, update |
   | D2 | Workspace & CLI | `0.3.0` | VS Code settings/keybindings/workspace files, `code` shim, trust, multi-window |
   | D3 | Declarative extensions | `0.4.0` | VSIX/Open VSX install; themes, snippets, keybindings, grammars without executing code |
   | D4 | Procedural extensions | `0.5.0` alpha / `0.7.0` beta | Node sidecar runs real extensions; API, webview, debug/SCM/test breadth |
   | D5 | Drop-in 1.0 | `1.0.0` | The full 1.0 scorecard passes for two consecutive releases |

3. **The label is gated by an explicit scorecard.** [Compatibility §10](../compatibility.md#10-scorecard) defines 24 criteria across corpus activation/workflow, API conformance, declarative coverage, workspace/CLI fixtures, data safety, security, performance, platform release, accessibility, debugging/SCM/tasks/notebooks, and licensing/claims. Headline thresholds include:
   - top 100 Open VSX extensions (minus documented exclusions): **≥95% install and activate**, **≥85% pass primary-workflow smoke**;
   - adapted API tests: **100% of applicable tests** for the published supported surface; **≥95% member coverage** of APIs referenced by the top-100 corpus;
   - themes: **≥95%** of the top 50 render without missing-color errors; grammars: **≥90%** of the top 30 declarative language extensions color sample files correctly under the published TextMate subset;
   - **zero** workbench crashes or data-loss events attributable to extensions; all 3 OSes pass release, performance, and accessibility gates.

4. **Exclusions are part of the contract.** Microsoft Marketplace, proprietary Microsoft extensions/services, remote development/tunnels, Settings Sync, built-in AI/chat, Microsoft branding/assets, proposed APIs, additional built-in UI locales at 1.0, and browser VS Code are explicitly outside the claim ([compatibility §6](../compatibility.md#6-exclusions)). Excluded cases are published and must stay below 10% of the top-100 corpus or the exclusion is revisited.

5. **Baseline and evidence are pinned and published.** Compatibility is judged against VS Code `1.136.x` observable behavior at the current baseline (re-baselined at Phases 4, 5, and 7), with recorded reference runs where behavior is directly observable, an Open VSX corpus manifest, automated scorecards, and a per-release published supported/unsupported list. An unsupported feature must fail loudly and specifically; it never silently no-ops.

6. **Thresholds and exclusions cannot be changed by shipping.** Amending the ladder, a threshold, or an exclusion requires an ADR amendment approved by the owner with the reason recorded. A threshold is never lowered to make a release.

7. **Claims follow the evidence.** Public copy may use an unqualified "drop-in replacement for VS Code" only after D5 passes. Before then it must state the current level and link to the scorecard. "Compatible with VS Code extensions from Open VSX" may be used for the scope the scorecard actually demonstrates.

## Consequences

**Positive**

- The project has a falsifiable finish line and a shared vocabulary (D0–D5) for release notes, planning, and expectations.
- Scope creep is bounded: new feature requests are placed on the ladder or explicitly excluded.
- Users can make an informed choice at each level instead of discovering gaps after switching.
- Legal and brand risk is reduced by explicit exclusions and claims discipline.
- Engineering effort follows the failures the corpus surfaces, tier by tier.

**Negative and risks**

- A public, numeric scorecard is uncomfortable and will show failures; it must be treated as engineering telemetry, not marketing.
- Corpus selection has politics and can be gamed; the top-100 list and exclusions must be pinned from an objective source (Open VSX install counts) and re-audited.
- The D4/D5 thresholds are demanding and may slip releases; the plan responds by shipping lower-level releases, not by lowering the bar.
- "Drop-in" will always be a subset; users whose essential extension is excluded will not be served until a post-1.0 project addresses that area.
- Maintaining reference runs against a moving VS Code baseline costs engineering time every phase.

**Mitigations**

- Publish methodology, corpus manifest, per-extension scorecards, and failure categories alongside the headline numbers.
- Re-baseline only at defined phases (4, 5, 7), never mid-phase without a written reason.
- Keep a "blocked by excluded dependency" category separate from fails so the team does not chase impossible extensions.
- Release lower levels on time so progress is visible while the top of the ladder is still being built.
- Run claims and trademark review as a release checklist item.

## Alternatives considered

| Alternative | Why not chosen |
|---|---|
| **Promise 100% VS Code parity** | Impossible: proprietary services, closed extensions, proposed APIs, and continuous upstream change make it unmeasurable and unclaimable. Guarantees disappointment |
| **No numeric target; "best-effort compatibility"** | Nothing prevents premature "drop-in" claims, and there is no way to know when to stop or what to prioritize |
| **Choose a single binary definition** ("runs the top 100 extensions or it's not done") | Ignores the multi-year journey and the many non-extension surfaces (settings, CLI, shortcuts, editing) that matter earlier or independently; the ladder measures each layer |
| **Per-extension certification instead of a corpus** | Too slow to produce a general claim and vulnerable to overfitting; corpus scores plus an explicit API conformance suite give broader evidence |
| **Copy Code-OSS and rebrand it** | Would yield high compatibility quickly but violates the Blood-first constraint and is a different project ([ADR 0001](0001-blood-first-with-extension-sidecar.md), [ADR 0002](0002-native-ui-and-editor-engine.md)) |

## Follow-up

- Owner sign-off on the ladder, exclusions, and scorecard thresholds before Phase 1.
- Phase 0: pin the corpus source rules, scorecard schema, and reference-run tooling skeleton in `tools/compat`.
- Every phase exit gate cites the specific scorecard or ladder row it satisfies.
- Phase 7: run the full scorecard for two consecutive releases before publishing `1.0.0` as D5.
