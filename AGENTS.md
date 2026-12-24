# Doors of Durin development

Read [the current handoff](notes/CODEX_HANDOFF.md) first. Before motor work read [the R3 rules](notes/HANDOFF.md) and [commissioning plan](notes/motor-control-plan.md). Check more recent code, commits and Dan's current instructions for changes.

## Working locally

- Work in Dan's local checkout on `feature/uno-r4-controller` unless directed otherwise. Inspect branch, remotes, status, diffs and recent commits first. Fetch and fast-forward only when appropriate. Preserve unrelated edits and stop on conflicts. Never force-push or silently reset local work.
- For authorized development, edit locally, test, inspect the diff and stage only the intended paths. When Dan requests commit and push, commit locally, push to the same branch and verify the remote SHA. This updates the older R3 review workflow for explicitly authorized pushes. Keep review-only requests read-only.
- Update the handoff when hardware decisions, tests or milestones change. Report branch, commit, tests run, failures and hardware still unverified. Explain bench work step by step in plain language. Keep credentials and generated build directories out of Git.

## Motion boundaries

- Preserve the R3 installation and firmware for rollback. The R4 dry run includes R3 source. Keep simulated drivers isolated and all uncommissioned gates intact. Never guess calibration, travel, speed, timing or switch polarity.
- Keep STOP first on every loop pass. The D2 ISR sets a flag only. No blocking waits, audio, display or network calls on the motor path. Preserve fault latching, reference checks and independent limits. Software coil release cannot guarantee a physical cutoff.
- Keep hardware motion disabled. Build and test offline. Treat upload, electrical changes and motor commissioning as separate operations requiring explicit direction and verified hardware. Never infer physical validation from a successful build or simulated test.
- Keep the USB bench one-way. Display, audio, lights, voice and NFC must remain optional. Never let a stale frame, reconnection or a diagnostic action initiate motion. Keep motor authority local to the R4.

Use the checks in the handoff. Keep the existing PlatformIO environments available when adding new targets.
