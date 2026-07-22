# Vendored Inkpot plugin

This directory is an embedded, squashed Git subtree of the Prosetta-aware
Inkpot fork. It replaces the former git submodule.

- Source repository: `https://github.com/chanceagency/Inkpot.git`
- Source branch: `release`
- Pinned source commit: `d710bdf7d4354e8f9e40e2742c76b5441eaa01c2`
- License: MIT; see [`LICENSE`](LICENSE)

The fork contains the Prosetta additions used by this demo, including
`<prosetta>` tag parsing, hydrated line segments, sidecar metadata, localized
text resolution, and Blueprint-accessible Prosetta data.

## Maintainer updates

Do not replace this directory with a symlink or stock Inkpot checkout. Review a
new fork commit, then update on a temporary branch:

```bash
git fetch https://github.com/chanceagency/Inkpot.git release
git subtree pull \
  --prefix=InkpotDemo/Plugins/Inkpot \
  https://github.com/chanceagency/Inkpot.git \
  release \
  --squash
```

Record the chosen source commit above, then build and run the demo's relevant
Inkpot and Prosetta checks before merging.
