# Prosetta Desktop Integration

## Overview
This demo is set up for a tandem-fork workflow:

- The Unreal demo repo tracks a forked `Inkpot` plugin as a submodule at `InkpotDemo/Plugins/Inkpot`.
- Prosetta Desktop is the only API client.
- Unreal consumes already-projected local files from `Saved/Prosetta/`.
- Prosetta is the single source of truth for Ink compilation for this path.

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
