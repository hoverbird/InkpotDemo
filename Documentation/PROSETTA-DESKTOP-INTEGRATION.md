# Prosetta Desktop Integration

## Overview
This demo is set up for a self-contained tandem-fork workflow:

- The Unreal demo repo vendors the reviewed `release` commit of the forked `Inkpot` plugin as a squashed subtree at `InkpotDemo/Plugins/Inkpot`.
- Unreal consumes already-projected local files from `Saved/Prosetta/`.
- Prosetta is the single source of truth for Ink compilation for these paths.

There are two ingestion paths, both reading from `Saved/Prosetta/`:

- **Prosetta-CLI sync — the default.** The `Prosetta.SyncTool` .NET CLI mirrors
  project artifacts into `Saved/Prosetta/`. See **Prosetta-CLI sync** below.
- **Prosetta Desktop projection — legacy, retained.** Documented further down; not
  modified by the CLI work. Both Tools-menu entries coexist.

---

## Prosetta-CLI sync (default)

The repository embeds the reviewed .NET 10 CLI publish output at
`Tools/ProsettaSync/publish`. The project-local wrappers in `Scripts/` invoke it
and mirror artifacts byte-for-byte into `<UnrealProject>/Saved/Prosetta/`:

| Path | Shape |
|---|---|
| `compiled/story.json` | `{ projectName, compiledAt, story }` — `story` is the bare inklecate JSON |
| `lines/lines.json` | `{ projectId, projectName, lines: [ { id, lineId, string, kind, tags, speakerShortname, localizedLanguages[] } ] }` |
| `localization/localization.json`, `characters/…`, `audio/…`, `events/event-handlers.json`, `manifest.json` | other artifacts (not consumed for v1 display) |

Producer invocation:

```bash
export PROSETTA_PROJECT_TOKEN="<token>"
export PROSETTA_PROJECT_ID="<project-id>"
./Scripts/prosetta-sync.sh init
./Scripts/prosetta-sync.sh sync
```

### Unreal-side ingest (CLI)
- Menu entry: `Tools -> Sync Prosetta (CLI)`
  (`UInkpotDemoProsettaSyncSubsystem::SyncFromCli`).
- Designated story asset: `/Game/InkpotDemo/Stories/ProsettaStory`.
- Two transforms bridge the CLI schema to what the Inkpot plugin expects:
  1. **Compiled story unwrap.** `SetCompiledJSON()` needs the bare ink JSON, so
     the ingest extracts the `story` field from `compiled/story.json` (dropping the
     `projectName`/`compiledAt` envelope).
  2. **Line-metadata reshape.** `lines/lines.json` is an array where each row
     carries both a database `id` and the short `lineId` that `<prosetta id=…>`
     tags reference. The ingest reshapes it into the plugin's keyed-object sidecar
     form keyed by **`lineId`** (falling back to `id` only when `lineId` is
     absent), mapping `speakerShortname` → `speaker` and copying `string`/`kind`/
     `tags`, then calls `SetProsettaJSON()`. Keying by `lineId` is essential — the
     plugin's array-form loader keys by `id` first, which would otherwise bind
     metadata under the DB UUID and never resolve. Localizations are deferred
     (the CLI exposes `localizedLanguages` codes, not a `localizations` map).
- If `lines/lines.json` is absent, ingest still succeeds: lines display with markup
  stripped but segments are unresolved.
- Gameplay tags are regenerated; a post-import-style notification is broadcast so
  Inkpot's PIE reload/replay reacts to the refreshed asset.
- This path must not invoke `inklecate` or any Unreal-side Ink compilation.

---

## Prosetta Desktop projection (legacy)

The remainder of this document describes the original Desktop projection path,
which remains available via `Tools -> Sync Prosetta Projection` and is unchanged.

## Projected files
Prosetta Desktop writes the following files into the Unreal project:

- `Saved/Prosetta/Ink/compiled-story.json`
- `Saved/Prosetta/Debug/concatenated-source.ink`
- `Saved/Prosetta/Events/event-handlers.json`
- `Saved/Prosetta/Manifest/projection-manifest.json`

`compiled-story.json` is the canonical story payload. `concatenated-source.ink` exists only for inspection and provenance.

## Unreal-side ingest
The demo-local editor ingest path lives in the `InkpotDemoEditor` module.

- Menu entry: `Tools -> Sync Prosetta Projection`
- Designated story asset: `/Game/InkpotDemo/Stories/ProsettaStory`
- Story asset import metadata is updated to point at `Saved/Prosetta/Ink/compiled-story.json`
- Gameplay tags are regenerated after refresh
- Unreal broadcasts a post-import-style notification so Inkpot’s PIE reload/replay behavior still reacts to the refreshed asset

This path must not invoke `inklecate` or any other Unreal-side Ink compilation.

## Event handler validation
`Saved/Prosetta/Events/event-handlers.json` is read locally from editor code.

Validation in v1 is report-only:

- resolve actor paths and actor GUIDs against the loaded editor world
- resolve named components
- resolve delegate properties
- resolve UFunction names

The editor path should report mismatches explicitly and must not silently mutate maps or bindings.

## Desktop responsibilities
Prosetta Desktop owns:

- auth and credential storage
- manifest fetch and cache coherence
- artifact checksums
- projection into the linked Unreal project
- projection verification against the canonical cache

The desktop cache now carries `compiled-story`, `concatenated-source`, and `event-handlers` as first-class artifacts for this workflow.
