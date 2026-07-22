# Prosetta Sync for InkpotDemo

This repo embeds the reviewed `Prosetta.SyncTool` publish output at
`Tools/ProsettaSync/publish`. Use the project-local wrappers rather than a
globally installed CLI:

- macOS/Linux: `./Scripts/prosetta-sync.sh`
- Windows: `./Scripts/prosetta-sync.ps1`

The wrappers target `InkpotDemo/InkpotDemo.uproject`, write their local config
to `InkpotDemo/Saved/ProsettaSync/prosetta-sync.config.json`, use a
machine-local cache, and project Unreal artifacts into `InkpotDemo/Saved/Prosetta`.

First set `PROSETTA_PROJECT_TOKEN` and optionally `PROSETTA_PROJECT_ID`, then
run `./Scripts/prosetta-sync.sh init`. Thereafter, `sync`, `verify`, `whoami`,
and `config` are passed to the embedded CLI. The CLI sync path is ingested via
`Tools -> Sync Prosetta (CLI)`; the Desktop projection remains available at
`Tools -> Sync Prosetta Projection` and consumes
`Saved/Prosetta/Ink/compiled-story.json` without compiling Ink in Unreal.
