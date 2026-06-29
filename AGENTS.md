# InkpotDemo Agent Notes

## Repo boundaries
- `/Users/phenry/code/InkpotDemo` is the outer Unreal demo repo.
- `/Users/phenry/code/InkpotDemo/InkpotDemo/Plugins/Inkpot` is a git submodule pinned to `https://github.com/chanceagency/Inkpot.git` on branch `phenry-integration`.
- `/Users/phenry/code/prosetta` is the sibling desktop/API repo that owns Prosetta auth, polling, sync manifests, and Unreal projection.

## Non-negotiable integration rules
- Do not add Prosetta HTTP, auth, polling, or token management code to Unreal.
- Treat `Saved/Prosetta/Ink/compiled-story.json` as the canonical story input for the Prosetta workflow.
- Treat `Saved/Prosetta/Debug/concatenated-source.ink` as debug/provenance only. Unreal must not compile it for the Prosetta path.
- Keep generic Inkpot/plugin work in the submodule repo. Keep demo-specific editor ingestion, validation, and UI work in the outer repo.

## Prosetta projection contract
- Prosetta Desktop projects local files into the Unreal project under `Saved/Prosetta/`.
- Expected files:
  - `Saved/Prosetta/Ink/compiled-story.json`
  - `Saved/Prosetta/Debug/concatenated-source.ink`
  - `Saved/Prosetta/Events/event-handlers.json`
  - `Saved/Prosetta/Manifest/projection-manifest.json`
- The designated projected story asset is `/Game/InkpotDemo/Stories/ProsettaStory`.
- The editor-side refresh path lives in `InkpotDemoEditor` and updates that asset from compiled JSON without calling Ink compilation.

## Build and verification
- Target Unreal Engine version is 5.7 or later.
- If UE 5.7 is not installed on the current machine, do not claim a full Unreal build/test verification pass. Say explicitly that verification is limited to static inspection or non-Unreal tests.
- After changing demo editor code, validate the projected workflow in-editor through `Tools -> Sync Prosetta Projection`.
- After changing the plugin submodule, verify the submodule pointer in the outer repo and keep the plugin path unchanged.
- If diagnosing PIE teardown crashes on `AdventureDemo`, distinguish gameplay crashes from editor-exit crashes: check crash context `UserActivityHint`. If it is `EditorExit`, treat it as an editor shutdown issue first and avoid reporting it as map logic regressions.
- Prefer Play-In-Viewport over Simulate mode for reproducible `AdventureDemo` verification; several UE 5.7 editor teardown faults are mode/timing sensitive.
- After changing Prosetta desktop sync/projection code, run at least:
  - `bun x vitest run tests/desktop-sync-dataset.test.ts tests/desktop-sync-registry.test.ts tests/desktop-sync-engine.test.ts tests/desktop-engine-adapters.test.ts`
  - `bun run check`

## Submodule workflow
- Clone with `--recurse-submodules`, or run `git submodule update --init --recursive` after cloning.
- Do not edit submodule contents from the outer repo and leave them as dirty worktree changes. Make plugin commits in the submodule repo, then update the outer repo pointer intentionally.
