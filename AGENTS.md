This is a Blood workspace (`workspace.blood` lists member packages).

- Run `blood guide` for syntax/laws, `blood guide std` for typed stdlib signatures, `blood guide list` for every topic.
- Run `blood check` and `blood test` after edits (both auto-sync the workspace).
- Phase 0 code lives in `pkg/ide_text`, `pkg/ide_editor`, and `spikes/*`. Planning and evidence live in `docs/`.
- `spikes/*` are disposable feasibility probes, not product code. Do not grow product features inside them.
- Each phase of `docs/roadmap.md` has its own folder, `docs/phase-N`. Change `docs/phase-1` together with the code it is about. A phase ends only after its check against `docs/mvp.md`, `docs/roadmap.md` and `docs/architecture.md` is written there and passes.
