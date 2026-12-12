[🇵🇱 Polski](D4-VDFS.md) | [🇬🇧 English](D4-VDFS.en.md)

# D4: VDFS and mapping source names to compiled names

Status: RESEARCH, NOT IMPLEMENTED. DevBridge does not report resource availability (textures, meshes, animations). Rule: a missing resource must never be reported from a single unconfirmed name variant.

## Confirmed in the headers
- `zFILE` (abstract) has `Exists()` and `Exists(zSTRING const&)`; `zFILE_FILE` (disk) @0x004433D0; `zFILE_VDFS::Exists(zSTRING const&)` @0x00448DA0, `Exists()` @0x00449020 (VDFS archives).
- `zOption.h`: compiled directories as the enum `DIR_COMPILED_ANIMS`, `DIR_COMPILED_MESHES`, `DIR_COMPILED_SCRIPTS`, `DIR_COMPILED_TEXTURES`.
- Visual side: `zCProgMeshProto::subMeshList`, `zCSubMesh::material`, `zCMaterial::texture`, `GetObjectName()` (used by `visual_diagnostics`).

## Community knowledge (UNVERIFIED in this repository, to confirm by experiment)
- Textures `NAME.TGA` compile to `NAME-C.TEX`; meshes `.3DS` to `.MRM`; models `.ASC` to `.MDL`/`.MDH`/`.MDM`; animations to `.MAN`. Compiled files may sit in a `_compiled` directory on disk or in a VDFS archive.
- The search order (disk before archive) and letter case are not confirmed for this installation.

## Hypotheses
1. `zFILE_VDFS::Exists(name)` answers "does the VDFS archive contain the name"; checking the disk needs a separate `zFILE_FILE::Exists`.
2. A full "resource available" answer is the alternative across all name variants in both sources.

## Proposed implementation
A `visual_diagnostics` `resource` mode (read-only): input `name`; the plugin checks a list of variants (source + compiled + `_compiled/`) in both sources (disk and VDFS) and returns a table `{variant, source, exists}` and a conclusion `available:true|false|unknown`. `unknown` when no variant could be checked reliably. It never infers "missing" from one variant.

## Experiment for the local agent (RT-D4)
1. Pick 5 known textures (used by a visible VOb; `visual_diagnostics inspect` gives the `texture` name) and 3 meshes.
2. For each record: the in-game name, then check by hand in the installation whether the file exists on disk (`_work/Data/...` or `Data/_compiled`) and whether it is in a VDF archive (a VDF viewer).
3. Record the pair (in-game name → actual file and place). This fixes the mapping rule and the search order.
4. Only with the rule implement the `resource` mode and compare its result with the manual table for the same 8 resources.
Expected data: a table (name, variant found, disk/VDFS, letter case).
