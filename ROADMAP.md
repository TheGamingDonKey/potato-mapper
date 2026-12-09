# Potato Mapper roadmap

## Frame pacing and animated website · 0.9.17

- [x] Identify simultaneous editor/output stutter and reuse context-owned painting resources; retain display synchronization, resolution and layout. [Implementation and measurements](docs/0.9.17-frame-pacing.md).
- [x] Skip invisible DevFest shader work without reducing visible animation detail. All five single-layer opening scenes measure approximately 60 repaints/s on the development GPU.
- [x] Apply the accepted Web Programming design to the website with three genuine GIF previews, pause controls and responsive layouts; local browser review passed.
- [x] Complete native regression checks (205 DevFest, mapping, appearance, 52 Ambient), launch the extracted distribution with all 113 files matched, and install 0.9.17 with 0.9.16 for rollback. The saved mapping reopened; all 25 project/media files are byte-identical, with the project index recording its normal collection/recent entry.
- [x] Publish [0.9.17](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.9.17), pass the [independent Windows download check](https://github.com/TheGamingDonKey/potato-mapper/actions/runs/48258916198), and deploy the [animated site](https://potato-mapper.batibandit.chatgpt.site/) as version 7. Retained storage is approximately 1.494 GB after recovering 923 MB of obsolete binaries.
- [ ] Further reduce live-glass sampling/composition cost without changing appearance: final real-editor/output sample is 32.8 fps, with 23.2 fps under four fully overlapping layers. No universal 60 fps or physical-projector result is claimed.

## DevFest Expressive · 0.9.16

- [x] Modernize all ten event scenes with Google-style shapes, typography and purposeful motion, preserving gameplay, routes, controls and the editor layout. [Implementation](docs/0.9.16-devfest-expressive.md).
- [x] Review native full-loop films for Falling Blocks and Toronto, pass the 205-check native integration suite, and fix the routed gecko's panel-size-dependent landing transient. The unchanged route suite passes after the correction.
- [x] Refresh all ten embedded thumbnails from native output, with projector-resolution capture for the small routed characters.
- [x] Install the checked portable build, preserve all 26 protected project/index/media files through update and reopen, and retain 0.9.15 for rollback. The downloaded EXE opens with a Windows-only PATH and all 113 packaged files match the ZIP.
- [x] Publish [0.9.16](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.9.16), pass the [independent Windows launch](https://github.com/TheGamingDonKey/potato-mapper/actions/runs/46788327543), and refresh the [download site](https://potato-mapper.batibandit.chatgpt.site/) with both native films. About 2.32 GB retained under the 2.5 GB cap.
- [ ] Rehearse the real projector and event panels; local renders do not establish venue black level, focus or alignment.

## DevFest 2026 · 0.9.15

- [x] Implement ten distinct scenes, native sideways collection menu, editable routes, rendered thumbnails and three examples without moving existing controls. [Implementation](docs/0.9.15-devfest-2026.md).
- [x] Validate native motion, clipping, transparent overlays, route changes, editor/output agreement, undo/reopen and old-format recovery. Final native suite: 205 checks; falling-block replay: 5,760 samples.
- [x] Package and install 0.9.15 with 0.9.14 retained. Verify the real Windows EXE opens from its download folder, saved work survives upgrade/rollback, and 23 protected hashes remain unchanged. About 2.04 GB used under the 2.5 GB cap.
- [x] Publish the reviewed source and tested Windows downloads. [Release](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.9.15) · [Independent Windows launch](https://github.com/TheGamingDonKey/potato-mapper/actions/runs/46581150418).
- [x] Update the [public site](https://potato-mapper.batibandit.chatgpt.site/) with the DevFest collection, native preview and 0.9.15 downloads; retain the Christmas gallery and films.
- [ ] Rehearse on the actual projector and event panels; adjust actor size, routing, focus and black level for the room.

## Christmas cutouts · 0.9.14

- [x] Build Santa's shared flight and the optional foreground artwork for the four existing Christmas scenes. Verify mapped seams, unlit gaps, staggered panels and transparent overlay compositing in the extracted projector framebuffer. [Native checks](tests/cutout-check.h).
- [x] Publish the verified Windows downloads and standalone 720p Santa loop, install 0.9.14 with 0.9.13 retained, and verify 23 protected files. [Release](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.9.14) · [Independent Windows launch](https://github.com/TheGamingDonKey/potato-mapper/actions/runs/45939887265) · [Watch Santa](https://potato-mapper.batibandit.chatgpt.site/).
- [ ] Check the projected black level and the apparent crossing on a physical wall with Shane's projector.

## Christmas Studio · 0.9.13

- [x] Make the Windows download open from Downloads, ship the full portable ZIP, and check startup and repeat-open in a path with spaces and non-English characters.
- [x] Add four editable Christmas scenes, embed their rendered picker thumbnails, and verify their motion, mapped output and save/reopen behavior.
- [x] Check the 0.8.8 upgrade, interruption and rollback using synthetic saved work. Install 0.9.13 locally with the previous runtime retained.
- [x] Publish v0.9.13 and the Christmas download site. Launch the publicly downloaded editor on a separate Windows machine and verify its packaged files and saved work. [Hosted Windows check](https://github.com/TheGamingDonKey/potato-mapper/actions/runs/45918471813).
- [x] Verify visible desktop transmission in Lumen's default Clear desktop mode with an opaque mapping canvas.
- [ ] Verify native frosted blur on the user's configuration and exercise the USB or HDMI playback on a physical projector.

[Download release](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.9.13) · [Verification and build handoff](DEVELOPMENT.md) · [Christmas download site](https://potato-mapper.batibandit.chatgpt.site).

- **November 17: desktop frost correction is a 0.9.12 candidate, not installed or accepted.** Installed runtime remains 0.9.11 with 0.9.10 rollback. The toolbar style-cache fix passes 54 packaged ambient checks. Visible GPU readback confirms chrome RGBA (13, 17, 25, 170), opaque canvas alpha 255 and an 8-bit native alpha channel; the clear-control configuration visibly transmits the desktop through Potato Mapper. Frost remains unresolved: system Acrylic, Accent 4/3 and exact native-controller/host-brush probes still captured solid or black. A direct-monitor answer is pending for the latest Accent 4 flags-0/no-layer/redirection-alpha-TRUE/full-region trial. All 22 protected hashes remain unchanged; latest measured storage is 1,449,856,207 bytes before minor proof additions, under 1.9 GB, with no new dependencies. The 0.8.8 arrangement, features, saved data and motion controls remain. [Current handoff](DEVELOPMENT.md), [evidence](out/desktop-frost), branch `codex/lumen-desktop-frost`; no installation or public-release claim.

- **November 2: Lumen material correction installed locally as 0.9.11.** Reduced excess pale layering and aligned header/output/sidebar materials with the approved frost study while retaining the 0.8.8 arrangement, features, data and motion controls. Native DWM Acrylic was requested without extra dependencies. The earlier standalone-test response was later clarified as confusion about what was being viewed; it does not establish blur confirmation or acceptance, and integrated blur remains unresolved. Final packaged studio checks passed 254 assertions at both sizes, plus all-theme checks. Actual launcher 0.9.11 → 0.9.10 → 0.9.11 saved-work reopen, all 22 protected hashes and both 95-file runtime inventories passed. About 1.37 GB under 1.9 GB at that handoff. [Implementation and remaining visual gate](docs/0.9.11-lumen-material-match.md), branch `codex/lumen-material-match`; local only.

- **November 2: approved Lumen finish installed locally as 0.9.10; native frost unfinished.** The browser study's blue-grey material, silver controls, inset fields, cobalt action and warm/iris icons now use the existing Qt painter. Layout/features/data remain; 0.9.9 is retained. Packaged studio checks pass 252 assertions at both sizes, plus all-theme checks. Actual launcher rollback/reopen, normal Close, 20 protected hashes and both runtime inventories pass. About 1.30 GB under 1.9 GB. [Implementation and unresolved desktop-blur boundary](docs/0.9.10-lumen-finish.md), branch `codex/lumen-frost`; local only.

- **November 2: soft dark Lumen correction installed locally as 0.9.9.** Microsoft/Apple material research informed neutral charcoal glass, restrained blue accents, recessed inputs, subtle contours and legible semantic icons. Layout/features and data retained. Three packaged suites, 249 studio assertions at both sizes, actual 0.9.9 -> 0.9.8 -> 0.9.9 reopen, normal native Close/reopen and protected-data/runtime hashes pass. About 1.15 GB under 1.9 GB. [Implementation and remaining native-blur limitation](docs/0.9.9-lumen-soft-glass.md), branch `codex/lumen-soft-glass`. Local only; user visual acceptance remains open.

- **November 1: Lumen desktop translucency and faster motion, local 0.9.8.** Real clear semi-gloss over desktop windows, preserved native caption and 0.8.8 layout, 0.2–2.4× motion range with this installation at 1.8×. No native frosted blur. Eight packaged suites, scaled-display checks, installed 0.9.8 → 0.9.7 → 0.9.8 reopen and protected-file/runtime verification are recorded in the [handoff](docs/0.9.8-desktop-glass-motion.md). Source: `codex/desktop-glass-motion`. Approximately 1.08 GB under the 1.9 GB cap. Locally installed only; user assessment and physical-projector acceptance remain separate.

- **November 1: four approved studio themes installed locally as 0.9.7.** Lumen Atelier, Nocturne Cinema, Sienna Studio and Tidal Lens replace Transparent Glass 1/Windows Liquid Glass 1, with saved-ID migration and shared pause/speed/light controls. Other themes, the 0.8.8 layout, features, projects and media remain. Eight final packaged suites pass; studio checks reach 229 assertions at normal and scaled display sizes. Real 0.9.7 → 0.9.6 → 0.9.7 launcher/reopen and protected-data/runtime hashes pass. Original mapping recovered and reopened in Lumen. [Details](docs/0.9.7-studio-themes.md), branch `codex/four-studio-themes`; approximately 0.81 GB under the 1.9 GB cap. Tidal visual refinement deferred. Local only; no public release, Store submission or physical-projector claim.

- **November 1: Ambient Glass 1 implemented, packaged, checked and installed locally as 0.9.6.** Original moving light, Clear/Smoked materials and pause/speed/light preferences preserve the 0.8.8 layout, all current features and all earlier themes. The native ambient check reached 54 assertions; seven deployed suites and actual moving/paused-window comparisons passed. Real 0.9.6 → 0.9.5 → 0.9.6 rollback/reopen, all ten protected-file hashes, 96 installed hashes and 95 rollback hashes passed. Original mapping reopened and recent index restored exactly. [Implementation, evidence and limits](docs/0.9.6-ambient-glass.md). Branch `codex/ambient-glass-theme`; approximately 1.823 GB under the combined 1.9 GB cap. Not pushed, publicly released or Store certified; Shane's native assessment and physical-projector testing remain separate.

- **November 1: AuroraClear and Transparent Glass implemented, packaged, checked and installed locally as 0.9.5.** Approved Figma design, two independent profiles, retained Classic/Material/Windows Liquid Glass 1 and familiar 0.8.8 layout. App-owned backdrops leave mapping/projector rendering unchanged. Nine deployed checks including effective 2× scaling, four native suites, real installed-launcher ZIP update/reopen/rollback and separate update-failure checks passed. Original mapping reopened; five protected project/index hashes unchanged; installed/retained payloads verified. [Implementation, evidence and limits](docs/0.9.5-aurora-clear.md). Current 0.9.5, previous 0.9.4; about 1.66 GB under the combined 1.8 GB cap. Source on `codex/aurora-clear-theme`, not pushed. Public download remains v0.8.8; user acceptance, Store certification and physical-projector testing remain separate.

- **October 31: Windows Liquid Glass 1 researched, implemented, checked and installed locally as 0.9.4.** Third whole-app optical profile, neutral smoke/pearl/jade, preserved Classic/Material and 0.8.8 arrangement, existing controls/features/projects/output. Seven deployed native checks, effective 2× scaling, native menu/browser/dialog inspection and saved-work reopen/hash verification passed. Fixed optical cache working-set churn within the same 16 MiB budget. [Handoff, research and evidence](docs/0.9.4-windows-liquid-glass1.md). Current 0.9.4, previous 0.9.3; about 1.46 GB used. Source on `codex/liquid-glass-theme`. User visual acceptance, public release, Store certification and physical testing remain separate.

- **October 31: full Classic/Material interface themes implemented, checked and installed locally as 0.9.3.** Theme profiles now change the actual interface design; seasonal palettes are separate Material accents. Original 0.8.8 styling is selectable within the current software. Material layers/control states refined without moving features. Seven deployed checks, actual live Settings menu switching/restart persistence, saved-session recovery/reopen and installed/retained/data hash verification passed. [Handoff and boundaries](docs/0.9.3-interface-themes.md). Source on `codex/interface-themes`; public/Store/physical acceptance remains separate.

- **October 31: whole-app material finish implemented, checked and installed locally as 0.9.2.** Explicit approval followed the working proof. Familiar 0.8.8 arrangement restored; later features/project formats retained; shared material painting and real contextual Delete added. Twelve extracted native checks, model/storage/Dynamic suites, real saved-work launcher update/reopen/rollback, ZIP robustness, installed data/runtime hashes and actual visual inspection passed. [Local handoff and boundaries](docs/0.9.2-material-finish.md). Public release, Store certification and physical/user visual acceptance remain distinct.

- **October 31: one surface-menu material proof implemented, unreleased.** Authorized standalone C++/Qt proof on `codex/surface-material-proof`; 0.8.8 arrangement retained, installed app unchanged. App-rendered frost, real context actions and added Delete/Undo; no claim of native DWM Acrylic. See [source, run instructions and limits](proofs/surface-material/README.md). Focused action/data/output checks and native visual inspection cover this piece only. The full redesign still requires Shane's visual approval and authorization.

- **October 29: 0.8.8 restored; replacement design awaits Shane's authorization.** The actual 0.9.0/0.9.1 interface was rejected despite earlier functional checks. The normal launcher opens stock 0.8.8; newer projects and a recovery save of open work remain intact, with 0.9.1 retained for them. See [visual style](docs/superpowers/specs/2026-10-29-windows11-visual-style.md), [app interactions](docs/superpowers/specs/2026-10-29-mapper-interaction.md) and the [restoration handoff](DEVELOPMENT.md). These are proposals, not implemented features or authorization to rebuild.

- October29 local0.9.1: approved native Projection Studio layout, GPU thumbnail library/drag, independent inspector, actor controls and bounded geometry cache implemented and checked. Existing feature locations are documented in [feature access](docs/0.9.1-feature-access.md); [current handoff](docs/0.9.1-local-studio.md) records installation/update and recovery evidence. Public release, user visual acceptance, physical projection and Store certification remain distinct.

A small, watermark-free projection mapper for home use with one projector. This checklist records what works, what we want next, and where development stopped. Priorities can change; proposed features are not release promises.

## Where we left off

- **October 16: expanded Halloween Drop design awaiting review.** Shane authorized building/publishing the finished drop and requested an engineering breakdown first. The [proposed design](docs/superpowers/specs/2026-10-16-halloween-drop-design.md) covers Settings/themes/event categories, five editable forest scenes, partial-edge boundary seams and point-route links, a contour-walking skeleton, reactive cartoon wizard duel, and protected project-version conversion. Four source-focused specialists checked the integration. No product code or new animation is implemented for this expansion. Branch: `codex/halloween-drop-design`. Next: design review, implementation plan, then isolated working increments and full drop validation before publication.

- **October 15: Halloween visual direction rejected; research complete, replacement unimplemented.** Shane rejected 0.8.8's visual quality and selected dark enchanted forest / spectral creatures. Fifteen specialist agents researched and challenged twenty candidates, selecting Hollow Crown, Lantern Procession, Mycelium Oracle, Weaver Above and Returning Roost provisionally. The [research pack](docs/research/2026-10-15-hollow-wood/RESEARCH.md) includes comparisons, source audit, critical reviews, observed reference transition and editable diagrams. Final research judgment: 8.3/10; 9.5 target unmet. No replacement animation, new-media playback proof, physical projection or release exists. Next: one complete low-detail Hollow Crown motion proof before detailed art or another update. Branch: `codex/hollow-wood-research`.

- **Halloween/fall 0.8.8 shipped**, merged in [PR #19](https://github.com/TheGamingDonKey/potato-mapper/pull/19) and published as [v0.8.8](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.8). Three-agent design selected Pumpkin Mischief, Ghost Parade and Rainlit Window with four bundled examples. See the [design](docs/superpowers/specs/2026-10-13-halloween-fall-design.md) and [execution plan](docs/superpowers/plans/2026-10-13-halloween-fall.md). Native fall checks and full FX sweep pass. The 96-frame twelve-second capture and nine panel-shape captures were reviewed; default and maximum-density GPU measurements are below the earlier seasonal effects on this laptop. The numbered Release build, full native compatibility checks, 35 geometry and 32 storage assertions pass; independent review found no blockers. The final extracted runtime and all examples pass, as do actual root-launcher child completion and a real 0.8.7→0.8.8 install/reopen retaining synthetic project/media, previous runtime and launcher backup. Interruption/cancel/incomplete-payload checks pass. Public latest stable metadata and canonical HTTP 200 app/GIF downloads match freshly downloaded bytes. ZIP: 27,139,064 bytes, SHA256 `0c863c9b8f8701b22effac1cd19163f22965e4fdd24a447ec0a63363983c3dc4`. The twelve-second preview GIF is included. Physical projector appearance remains a user check.

- **Thanksgiving 0.8.7 shipped**, merged in [PR #18](https://github.com/TheGamingDonKey/potato-mapper/pull/18) and published as [v0.8.7](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.7). Maple Supper and Harvest Lanterns extend the existing per-surface FX with native seasonal art and twelve-second loops. Ready-to-open examples are included. Native renderer, 35 geometry and 32 storage assertions, extracted mapping/harvest/FX/Dynamic FX/entrance checks and a real 0.8.6-to-0.8.7 launcher upgrade/reopen pass. Both packaged examples load. Interrupted download, cancelled restart and incomplete-payload checks preserve synthetic project/media and the prior runtime. The public latest release and canonical HTTP 200 app download match the tested ZIP: 27,110,980 bytes, SHA256 `7ef77d16f5104345faf8b09249b882ab7e25ae6e0cf3e1bff4d8ba5989c52935`. A shareable twelve-second native preview GIF is included in the release. Physical projector appearance remains a user check; Halloween is the next seasonal discussion.

- **0.8.6 shipped**, merged in [PR #17](https://github.com/TheGamingDonKey/potato-mapper/pull/17) and published as [v0.8.6](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.6). Fluid Hot-Ass Potato travel, connected tapered ribbon, delayed reactive cells and output-pixel size controls. Duplicate saved IDs retain independent geometry. Release build, 35 geometry and 32 storage assertions pass; the final extracted mapping/Dynamic FX/entrance/FX checks and actual 0.8.5 launcher upgrade/reopen pass. Temporary/persistent Windows locks and long paths have focused storage coverage. Interrupted download, cancelled restart and incomplete payload checks retain synthetic saved work. Public latest metadata and canonical HTTP 200 download match the checked ZIP; physical projector appearance remains Shane's check. ZIP: 27092946 bytes, SHA256 `0bb0bd4843ab7bb7b68525126108e824d1d4141a2083b873b8504f712da34d04`.

- **0.8.5 shipped**, merged in [PR #16](https://github.com/TheGamingDonKey/potato-mapper/pull/16): Play entrance clears blackout and restarts Potato Scan in one action, with synchronized Blackout/output indicators. The regression reproduced the blocked entrance, then passed after the fix. Final extracted entrance check and actual 0.8.4 launcher upgrade/reopen passed, retaining original project/media and previous runtime/launcher. Focused review found no blockers. Public latest metadata and canonical HTTP 200 download match the 27,070,792-byte ZIP and SHA256 `db5ab19895371347656384565a2b3c37be8a5df4e1bb981f9c0994a1b4804afa`.

- **0.8.4 shipped**, merged in [PR #15](https://github.com/TheGamingDonKey/potato-mapper/pull/15): Potato Scan output entrance with edge tracing, grid assembly, panel lock and smooth reveal. Replay/Skip, automatic-start toggle, shared preview/output clock and blackout pause. Actual render/state checks, partial-opacity reveal regression, final extracted entrance/FX checks and real 0.8.3 update/reopen passed. Review found no remaining blockers. Public latest metadata and canonical HTTP 200 download match the final ZIP. Next step: Shane's projector appearance check and feedback; camera recognition and richer choreography remain deferred.

- October 7 documentation handoff: [cross-project reliability lessons](DEVELOPMENT.md#reliability-lessons-across-projects) preserve file-location, packaged-runtime, profiling, cache and updater-recovery practices. No application changes or new release were made for this note.
- Latest published app: [v0.8.8 for Windows x64](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.8).
- **0.8.3 shipped**, merged in [PR #14](https://github.com/TheGamingDonKey/potato-mapper/pull/14): centred wide openings, continued snake tail and common mapped headings. Focused geometry/actual-renderer checks, final extracted package and real 0.8.2 update/reopen passed; review found no remaining blockers. Public latest metadata and canonical HTTP 200 download match the checked ZIP. Continue with 0.8.x improvements; camera and Pi remain deferred.
- **0.8.2 shipped**, merged in [PR #13](https://github.com/TheGamingDonKey/potato-mapper/pull/13): shared Dynamic FX geometry, paused buffer reuse, regular-mesh fast path and reduced deformed-mesh allocation. Final portable mapping/FX checks and actual 0.8.1 update/reopen passed, preserving fixture project/media and prior runtime. Public latest-release metadata and canonical HTTP 200 download match the checked ZIP's size and SHA256. The 0.8.1 managed Projects, launcher refresh/recovery and coordinated animations remain included. Camera work is deferred; continue with 0.8.x increments before 0.9/1.0. The specific reported File → Open failure still needs the failing file path/message.
- On October 1, 2026, Shane reported that the downloaded app runs on another computer. That report does not establish every feature or projector combination on that computer.
- On October 4, Shane again confirmed that the GitHub download runs on a new laptop. Installing this newly published update there remains a user check.
- UI polish and appearance shipped in v0.4.0 ([PR #6](https://github.com/TheGamingDonKey/potato-mapper/pull/6)); Screen/Add and more patterns in v0.5.0 ([PR #7](https://github.com/TheGamingDonKey/potato-mapper/pull/7)); flowing cell effects and controls in v0.6.0 ([PR #8](https://github.com/TheGamingDonKey/potato-mapper/pull/8)). Waterlight, Contour Flow, Curve Maze and Depth Tunnel shipped in v0.7.0 ([PR #9](https://github.com/TheGamingDonKey/potato-mapper/pull/9)). Direct editor update-folder detection is fixed in v0.7.1 ([PR #10](https://github.com/TheGamingDonKey/potato-mapper/pull/10)). On October 5, Chase inspected Predator: the old directly opened editors lacked installation-root information; a fresh main-folder launcher correctly offered v0.7.1, Shane installed it, and the updated copy's check reported up to date. Projects and the existing older editor windows were left untouched. Hex Tide shipped in v0.8.0; project protection/repair, simultaneous preview/output performance and long-run phase continuity remain follow-ups. Raspberry Pi remains deferred.
- October 4 changes: branded splash; panel/context-menu Clear media; surface rename/content labels; File/Edit/Help menus; version display; remembered project folder; and GitHub download/install/restart with previous-version recovery. Media controls are placed before mesh settings in the existing sidebar.
- Local portable project storage is the approved default: a Projects folder beside the root launcher, with collected media and originals retained. Deleting the whole portable folder still deletes its local projects; keep independent backups.
- October 5 priority correction: Shane wants recovery from a broken launcher/updater without asking users to delete their installation or manually rescue projects. The October 6 design adds native launcher refresh, retained-runtime repair and project collection; a deleted launcher still requires a runnable editor or full-package replacement.

## How to keep this useful

- Unchecked means planned or unfinished. Add **In progress** and a branch/PR link when work starts.
- Check an item only after its completion condition is met and relevant checks pass. Include a short evidence note and the implementation PR or commit.
- If merged code is not in a downloadable app yet, label it **Implemented — unreleased**. Add the release link when it ships. Merging and publishing are separate steps.
- Record unperformed checks honestly. A local output window is not evidence of a physical projector test.

## Halloween and fall scenes — shipped in 0.8.8

- [x] **Native characters and weather — shipped in 0.8.8.** Three distinct scenes, stable IDs 16–18, preserved older FX and existing controls.
- [x] **Examples and actual moving preview.** Individual mappings plus October Porch; twelve-second native capture and visual review.
- [x] **Renderer, performance and packaged update checks.** Real controls/persistence, deformed mappings, extracted runtime and actual 0.8.7→0.8.8 launcher upgrade/reopen.
- [x] **Publish the checked 0.8.8 update.** PR #19 merged; app/GIF assets public, canonical HTTP 200 downloads and newly downloaded bytes/hash verified. Prior releases remain available.
- [ ] **Physical projector acceptance.** Local renderer evidence is separate from projector appearance.

## Thanksgiving harvest scenes — shipped in 0.8.7

- [x] **Native seasonal effects and examples — shipped in 0.8.7.** Maple leaves, pumpkins, waving scarf potato and candle lanterns; warm defaults and existing controls.
- [x] **Rendered and packaged verification.** Motion, loop seam, pause, persistence, irregular mesh, old FX compatibility and actual 0.8.6-to-0.8.7 update/reopen with preserved synthetic saved work.
- [x] **Publish the checked 0.8.7 update.** PR #18 merged; stable v0.8.7 and its app/GIF assets are public. Downloaded public ZIP bytes match the checked local package; prior releases remain available.
- [ ] **Physical projector acceptance.** Desktop output checks do not establish appearance on Shane's projector.

## Fluid snake and reactive cells — shipped in 0.8.6

- [x] **Smooth travel and articulated tail — shipped in 0.8.6.** Mapped arc length and whole-tour easing preserve speed/tangent through the existing widest openings. Tail/head continue across touching or overlapping panels; gaps remain dark. Geometry checks and actual motion exports passed.
- [x] **Reactive cells and output sizing — shipped in 0.8.6.** Delayed square stretch/rotation settles smoothly; small fragments drift to the inner perimeter. Width/cell controls have optional 40/56-pixel defaults, save/load and Undo/Redo. Fourfold size, fewer-cell, pause/cache, clean-tick and persistence checks passed. Strong perspective/mesh sizing remains approximate.
- [x] **Separate portable candidate checked.** Extracted runtime, root-launcher child, real ZIP/extraction/interruption/cancel checks passed. Review's boundary-outline defect reproduced and passed after correction; short same-machine measurements recorded.
- [x] **Review, integration and release.** Shipped in PR #17/v0.8.6 with the final extracted and old-version update/reopen gates. A bounded retry handles evidenced transient Windows publication locks; focused persistent-lock and occupied-target checks retain existing data.
- [ ] **Physical projector acceptance.** Local moving renders establish no hardware appearance proof; strongly deformed edges retain a routing approximation. Camera/Pi and the earlier unidentified File/Open failure remain outside this increment.
- Update this file in the same change as the feature or fix. After publishing, update release links and the handoff above. Keep completed entries as history.
- A checked item is not a guarantee against every future bug. Reopen it or link a follow-up issue when a concrete problem remains.
- Use GitHub Issues for detailed bug reports or larger discussions when useful; link them here. Keep this file as the short overview.

## Shipped in v0.2.0

These features are in the [published release](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.2.0). See [DEVELOPMENT.md](DEVELOPMENT.md) for the scope of existing diagnostics and performance measurements.

- [x] Manual corner and subdivided-mesh mapping with multiple surfaces, images, and looping video.
- [x] Transparent white alignment grids and animated dots with speed, size, and pause controls.
- [x] Surface ordering, duplication, visibility, locking, undo, and redo.
- [x] Save/open `.pmap` projects and load earlier `.hmap` files. Media is currently linked, not embedded.
- [x] Separate fullscreen projector output, display selection, and blackout.
- [x] Reduce common NV12 video-frame conversion costs. Colour/fallback diagnostics and local multi-video profiling completed; see [PR #1](https://github.com/TheGamingDonKey/potato-mapper/pull/1). Performance still depends on hardware and media.
- [x] Portable Windows x64 download with Qt/FFmpeg and Visual C++ runtime dependencies. Extracted-package mapping, animation, colour, and MP4 checks passed; see [PR #2](https://github.com/TheGamingDonKey/potato-mapper/pull/2). Shane subsequently reported a successful launch on another computer.

## Shipped in v0.3.0

These desktop improvements are in [v0.3.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.3.0), implemented in [PR #5](https://github.com/TheGamingDonKey/potato-mapper/pull/5).

- [x] **Branded startup splash — shipped in v0.3.0.** Existing potato logo, actual version, centred/dismissible presentation; excluded from diagnostics and projector output. Normal editor launch and the splash widget's rendering/centering at increased Qt scale (1.875x) checked locally. See PR #5 and `--test-splash`.
- [x] **Clear selected surface content — shipped in v0.3.0.** Visible Media-panel action plus right-click on a surface or its list entry. Removes image/video/dots content, retains geometry and other surfaces, supports Undo/Redo and save/reopen, and leaves source files in place. `--smoke-clear` passed; actual surface context menu inspected.
- [x] **Check and install GitHub updates (Windows) — shipped in v0.3.0.** Help menu checks stable public releases, streams/cancels downloads, verifies SHA256 and runtime manifest, prompts for unsaved work/active projection, then hands off to the native launcher and reopens the saved mapping. Versioned folders retain previous runtimes. Actual ZIP extraction and editor-process handoff passed in a disposable installation, as did interrupted download, cancelled restart, incomplete installation, rollback/re-update, startup-failure recovery with both pointers restored, staging cleanup, and unchanged project/media checks. The real GitHub check dialog was inspected. v0.2.0 needs one manual package-copy upgrade; later copies use Help. A future GitHub-hosted update on Shane's other computer and a physical-projector update remain untested.

## Approved development order — October 4, 2026

Shane approved these increments in chat. Work proceeds in this order, with a runnable release between useful milestones. The current increment extends the existing editor and renderer; it does not introduce another framework.

1. **UI polish and appearance controls — shipped in v0.4.0.** See the completed checklist below. Dots remain the only generator in this first increment.
2. **Screen/Add blending — shipped in v0.5.0.** Overlay suitable black-background media. This does not remove arbitrary video backgrounds.
3. **Potato FX pattern collection — shipped in v0.6.0.** Diagonal stripes, rings and stepped waves shipped in v0.5.0. The new collection includes the inspected SquareWave, Diagonals, CubicCircles and SquareArray: smaller elements, coordinated motion and shared colour/direction/density controls. This brings the collection to eight animations including the retained old effects. Check motion, pause, saved settings and output performance as patterns are added.
4. **Missing-media repair and project collection.** Relink files while retaining geometry; export a project with its media for another computer.
5. **Recovery and performance display.** Recover recent work after interruption, retain recoverable project backups and show useful output frame-rate information.

Raspberry Pi, audio-reactive effects and multiple projectors remain later investigations.

## Shipped in v0.4.0

Implemented in [PR #6](https://github.com/TheGamingDonKey/potato-mapper/pull/6), merged and published in [v0.4.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.4.0).

- [x] **UI polish.** Rounded themed scrollbars, resizable sidebar, persistent surface list, collapsible inspector sections, shortened filenames/full-path tooltips and relevant video controls. Initial window fits the available desktop. Actual editor inspected at 1024 × 640 logical pixels; checks cover resizing, filename handling and keeping newly selected/added surfaces visible while preserving scroll during appearance edits.
- [x] **Potato FX picker.** Existing dots are selected through Animation; their speed/size/pause controls appear when relevant. Loading media or clearing content returns the surface to media/grid. Additional generators remain planned.
- [x] **Brightness and opacity per surface.** Shared image/video/dots rendering, defaults of 100% for older projects, live preview, one Undo per slider drag, Redo, reset and saved settings. Pixel checks cover images, dots, native NV12 video, overlapping layers and agreement between editor/output. Canvas alpha composition was corrected so Qt does not apply surface transparency twice.
- [x] **Portable release and update handoff.** Release build and packaged appearance/mapping/dots/colour/clear/MP4 checks passed without developer libraries on PATH. Download/extraction/interruption/cancellation checks passed. A real v0.3.0 launcher installed v0.4.0 and reopened a saved fixture mapping; project/media bytes and the retained v0.3.0 runtime were unchanged. Public latest-release metadata matches the checked ZIP and SHA256. Physical-projector hardware and this new update on Shane's other laptop remain untested.

## Project and editing improvements

### Requested priority: project protection and application repair

Protection in 0.8.1: updates retain versions, managed copies collect available media, and saves use QSaveFile plus a previous-save backup. New media stays linked until collection. Deleting the whole portable folder can remove user work; keep an independent backup. Recovery still needs a runnable entry point or downloaded replacement.

- [x] **Agree the storage and repair design before implementation.** Shane approved portable Projects beside the launcher and maintenance within that installation on October 6. See the committed Dynamic FX/projects design and implementation plan under `docs/superpowers`.
- [x] **Preserve existing work during adoption — shipped in 0.8.1.** Copy mappings/media into unique managed folders, retain originals, resolve collisions and rewrite only copied references. Temporary-fixture checks prove original retention, independent reopening, repeat collection, edited-copy preservation and relocation.
- [x] **Recoverable project saves — shipped in 0.8.1.** Previous exact bytes retained as `.bak` before atomic replacement; focused backup and round-trip checks pass.
- [ ] **Broader guided installation repair.** 0.8.1 implements native root-launcher refresh, pointer recovery and fallback for damaged inventoried runtimes. A deleted launcher or missing installation marker still needs a working editor with its root path or full-package replacement. A dedicated guided repair/download entry point remains future work.
- [ ] **Demonstrate every full-reinstall scenario.** 0.8.1 disposable fixtures passed actual old-launcher refresh/reopen, corrupted current editor, missing inventoried DLL, invalid pointer, valid rollback and interrupted atomic replacement while preserving project/media. Missing installation markers and complete replacement with no runnable entry point remain separate scenarios.

- [x] **Collect project and media — shipped in 0.8.1.** Opening and bounded startup adoption create portable managed copies, with relative paths and unique names. Moved-copy and unavailable-original checks pass. Separate explicit Export UI remains optional future work.
- [ ] **Find missing media.** Show which files are missing and allow them to be relinked without losing surface geometry. Check reopening a moved project and saving corrected paths.
- [x] **Protect saved projects — shipped in 0.8.1.** Atomic saves plus `.bak`; earlier local HomeMapper project loads. Invalid structural data leaves the current scene unchanged. The separately reported failing file remains unprovided.
- [ ] **Centralise editing actions (started with clear and rename).** Move surface changes out of individual button callbacks into shared operations that handle validation, undo, dirty state, and view updates. Start with existing actions; check their behaviour stays the same.
- [ ] **Clarify code responsibilities as we extend them.** Separate project storage, media playback, rendering, and interface code where they currently overlap. Make small changes around actual features; keep an executable working between changes.
- [x] **Identify the running version — shipped in v0.3.0.** Help/About and the update dialog show the actual application version. File/Open app folder locates the runtime log in the stable app root. Live update/version UI inspected locally.

## Next visual features

- [x] **Screen and Add blending — shipped in v0.5.0.** Selected-surface Normal/Screen/Add, Undo/Redo/reset and saved settings. Numerical editor/output checks cover opacity, image alpha, black overlays, native NV12 and patterns over a midtone layer. Normal is the default for older mappings. This is not general background removal.
- [x] **Brightness and opacity per surface — shipped in v0.4.0.** Images, videos and dots share the controls; old-project defaults, Undo/Redo, save/reopen, overlap pixels and matching output checked. See PR #6 and the v0.4.0 checklist above.
- [x] **Three more procedural patterns — shipped in v0.5.0.** Diagonal stripes, expanding rings and square waves, plus existing dots. Actual UI speed/width/pause, motion in both canvases, unchanged project state during ticks, saved settings and Clear/Undo checked. Actual output contact sheet and editor inspected. Four further patterns and colour/direction/spacing controls remain planned; audio-reactive effects are separate.

## Builds and releases

- [ ] **Automate Windows packaging on GitHub Actions.** Build with documented dependency versions, package the runtime files/notices, and retain the downloadable artifact. Separate checks that can run on the build machine from actual graphics/playback checks; publish a release only after its required checks pass.
- [ ] **Try a second operating system.** Choose macOS or Linux when a suitable test machine is available. Build and package it, then check opening projects, images, video, mesh editing, and display output. Record limitations before advertising support. Qt portability alone does not prove the app works there.

<details>
<summary>Later ideas — investigate before scheduling</summary>

- More pattern controls and a clearer media panel, based on actual use.
- Audio-reactive patterns: requires audio input/analysis, timing, and device handling.
- Multiple projector outputs and edge blending: requires multiple-display hardware and a larger rendering/output design.
- Automatic calibration and 3D model workflows: larger research projects, outside the current home-mapper scope.
- Installer and signing if distribution needs justify them. User-requested GitHub updates are tracked in Current requested features above.

These are possibilities, not an approved implementation queue. Preserve the useful small application while deciding what to add.

</details>

## Shipped in v0.5.0

Merged in [PR #7](https://github.com/TheGamingDonKey/potato-mapper/pull/7) and published in [v0.5.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.5.0). Public latest-release metadata, canonical download (HTTP 200), archive size and SHA256 match the checked package.

- Release build and source review passed. `--smoke-fx`, appearance, mapping, video-colour and clear checks passed locally. The strengthened pattern Screen check uses a midtone underlay.
- Fresh portable package FX/appearance and real MP4 checks passed with only Windows system directories on PATH. An earlier FX check hung after its assertions; it did not recur in the fresh checked package. No persistent cause was established.
- Real ZIP extraction, interrupted download and cancelled restart checks passed. The actual v0.4.0 launcher installed v0.5.0 and reopened `My mapping.pmap` in a disposable installation. Project/media bytes and the retained old runtime were unchanged.
- Physical-projector testing and this update on Shane's other laptop remain untested. The existing user app/mappings/media were preserved.

## Flowing effects — shipped in v0.6.0

Merged in [PR #8](https://github.com/TheGamingDonKey/potato-mapper/pull/8) and published in [v0.6.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.6.0). Public latest-release metadata, canonical download (HTTP 200), archive size and SHA256 match the checked final package.

- [x] Four new cell effects with coordinated movement: SquareWave, Diagonals, CubicCircles and SquareArray. Existing IDs/renderers retained; the old square-wave effect is labelled Stepped waves. Defaults use smaller white elements without a fixed boundary fade. Actual output inspected at multiple phases against MadMapper.
- [x] Per-surface density, flow, angle, colour presets, reverse and optional soft edge; size/speed/pause retained. Actual controls, Undo/Redo, save/reopen, legacy defaults, motion and blending passed locally. Appearance and video-colour regression checks passed.
- [x] Published v0.6.0. Focused source review completed; its Reverse continuity issue was fixed and checked for unchanged paused pixels in both canvases and backward timed movement. Fresh portable FX and real MP4 checks passed with only Windows system directories on PATH. The actual v0.5.0 launcher installed the final v0.6.0 ZIP and reopened the saved fixture; project/media bytes and the retained runtime were unchanged. Real extraction, interrupted download and cancelled restart also passed. Physical-projector and other-laptop checks remain separate.
- Later visual research: Curve Maze's connected tiles and Waterlight's caustic-like ridges now ship in v0.7.0. Ripple fields remain an idea. [Pattern techniques](https://thebookofshaders.com/09/) and [wave modulation](https://thebookofshaders.com/13/) provide a starting point.

## Organic and depth effects — shipped in v0.7.0

Merged in [PR #9](https://github.com/TheGamingDonKey/potato-mapper/pull/9) and published in [v0.7.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.7.0). Public latest-release metadata, canonical HTTP 200 download, size and SHA256 match the checked final package.

- [x] Four original procedural effects using the existing mapped renderer and Potato FX controls: Waterlight, Contour Flow, Curve Maze and Depth Tunnel. Previous pattern IDs are retained. Actual multi-phase output inspected; Waterlight and Curve Maze were tuned for finer detail.
- [x] Actual control/render/motion/width/pause/blend/legacy/save checks passed, as did appearance and video-colour checks. Corrected 1080p output plus 960×540 editor measurements were approximately 19–21 repaints/s for the new effects; forced plain-grid rendering was similar. Output-only measurements were around 60. These are short local measurements; simultaneous-rendering performance still needs investigation. Source review completed; diagnostic argument/graphics-failure handling was corrected.
- [x] Final portable FX and real MP4 playback passed without developer libraries on PATH. The actual v0.6.0 launcher installed the final ZIP and reopened the fixture mapping; project/media bytes and the retained runtime were unchanged. Extraction, interrupted download and cancelled restart checks also passed. Invalid profiler arguments exit with code 2; valid profiling passed after review corrections.
- [x] Published v0.7.0. Projector hardware and the new update on another computer remain user checks. Shane reported the existing updater works; this specific version still needs his real-use feedback.
- [ ] Improve long-run animation phase continuity. The inherited 10,000-unit phase wrap can jump after approximately 2.8 hours at default speed, or 56 minutes at 300%; account for shader float precision when replacing it.

## Update folder discovery — shipped in v0.7.1

Merged in [PR #10](https://github.com/TheGamingDonKey/potato-mapper/pull/10) and published in [v0.7.1](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.7.1).

- [x] Directly opening an editor under `versions/<version>` now discovers its enclosing portable package when the launcher and installation marker are present. Explicit launcher arguments and flat copies retain their existing behavior. Missing files produce instructions to open the main-folder launcher before recommending another ZIP.
- [x] Folder-resolution regression failed before the fix and passed afterwards. A direct packaged editor startup acquired the outer installation lock, and a direct packaged smoke run passed with only Windows system directories on PATH. A nested updater test with no explicit root offered the download, extracted the real ZIP and passed interruption/cancellation checks. The actual v0.6.0 launcher installed v0.7.1 and reopened the saved fixture; project/media and the retained runtime were unchanged. Focused source review found no blockers.
- [x] Published v0.7.1. Public latest-release metadata, canonical HTTP 200 download, size and SHA256 match the final package. On October 5, Chase confirmed on Predator that opening the main-folder launcher offered the update; Shane installed it, and the updated editor reported up to date. Direct editor discovery has been checked locally, but was not separately exercised on Predator.

## Hex Tide — shipped in v0.8.0

Merged in [PR #11](https://github.com/TheGamingDonKey/potato-mapper/pull/11) and published in [v0.8.0](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.0).

- [x] Coordinated breathing hexagons with gentle lattice flow, using stable ID 13 and the existing controls. Actual portable editor/picker and multi-phase output inspected. No added runtime dependency.
- [x] Selection, distinct geometry, short-time continuity, size, motion in both canvases, pause, blending, clean timer ticks and saved settings passed. Focused source review found no blockers. After simplifying the wave calculation, a short 1080p output plus 960×540 preview profile measured 26.3/26.0 repaints/s for one/four layers, versus grid 26.4/26.6. Physical projection and long-run phase continuity remain separate checks.
- [x] Final extracted FX and actual older-launcher install/reopen passed; fixture project/media and the retained runtime stayed unchanged. Public latest-release metadata, canonical HTTP 200 download, size and SHA256 match the final ZIP. Further-user hardware testing remains open.

## Dynamic FX and managed projects — shipped in 0.8.1

Merged in [PR #12](https://github.com/TheGamingDonKey/potato-mapper/pull/12) and published in [v0.8.1](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.1).

- [x] **Hot-Ass Potato and Potato Focus.** Shared group clock, participating surfaces, six palettes, speed/density/pause, replay/skip, bounded procedural geometry and existing mesh/blend handling. Original content returns with Off. Actual motion stages and controls inspected; three-surface examples packaged. Closest openings use corner/projective boundary sampling; bent-edge routing remains approximate and gaps stay dark.
- [x] **Projects and previous saves.** Portable collection with media and relative paths, collision handling, retained edited copies, bounded legacy adoption, recent projects and `.bak`. Twenty-six temporary-fixture assertions passed; the existing local HomeMapper file loads five surfaces without being saved. New media remains linked until collection. The separately reported File → Open failure remains unprovided.
- [x] **Promoted launcher.** Protocol-1 payload refreshes the root executable through a native helper; backups/retries/error reports retained. Real 0.6 launcher installed the final ZIP, refreshed itself, reopened the managed fixture and retained original mapping/media/runtime bytes. Corrupted editor and missing inventoried DLL recover to a complete previous version; invalid pointer repairs and valid rollback stays selected. Interrupted replacement and failed verification preserve the old executable, and successful retry clears stale errors.
- [x] **Focused validation.** Release build, 23 geometry assertions, 26 project assertions, Dynamic FX runtime checks and extracted mapping/existing FX checks passed. Review regressions covered invalid-load scene preservation, Undo clock continuity, six palettes and interior mesh deformation. Final ZIP passed real extraction, interrupted-download/cancel checks and older-launcher update/reopen. Short simultaneous 1080p output/preview measurements were 18–22 repaints/s, versus grid 22–25 on the older development PC; see DEVELOPMENT.md.
- [x] **Publish 0.8.1 and verify its public download.** Public stable latest is v0.8.1; canonical HTTP 200 ZIP, 27,042,178 bytes and SHA256 match the tested final artifact. Camera, physical-projector testing, the specific unprovided failing project and broader guided repair remain follow-ups.

## Dynamic FX optimization — shipped in 0.8.2

Merged in [PR #13](https://github.com/TheGamingDonKey/potato-mapper/pull/13) and published in [v0.8.2](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.2).

- [x] **Share prepared geometry.** One lazy packed vertex frame serves editor and projector. Each canvas uploads it once per revision and reuses it while paused. Regular meshes skip unnecessary subdivision; deformed meshes retain exact cell/diagonal clipping with bounded stack storage instead of temporary polygon allocation.
- [x] **Stop hidden-animation redraws.** Individual FX under a paused Dynamic FX group retain their phase progression without triggering invisible repaint work. Timed clean-state, pause/pixel reuse and uploaded-buffer reuse checks pass.
- [x] **Retain accepted project behavior and appearance.** Review caught duplicate surface IDs sharing the wrong cached mesh. Surface-index ranges fix it; an actual two-mesh pixel regression failed before and passed after the correction. The interior mesh scan still passes. Eight rendered phases match the previous renderer within tiny edge rounding (maximum mean channel difference 0.00073/255; fewer than 0.002% of pixels change by more than three levels).
- [x] **Measure real costs.** The original dense regular-mesh test used roughly 38–48 ms total CPU meshing across both windows, while native GPU query intervals remained below 0.4 ms. Shared preparation and the regular fast path reduced this to roughly 2 ms. Deformed four-surface preparation fell further from 19–24 ms with the initial cache to 8–10 ms with allocation-free inner clipping. Native-pass profiling excludes CPU geometry preparation and Qt's final composition; it is not total GPU utilization. See DEVELOPMENT.md for final rates and limits.
- [x] **Check the final portable ZIP and update.** Extracted Dynamic FX, existing FX and mapping checks passed with only Windows system directories on PATH. An actual 0.8.1 launcher installed 0.8.2, refreshed itself and reopened the managed mapping; original project/media bytes, old runtime and launcher backup were retained. Source review found no remaining blockers.
- [x] **Publish the checked 0.8.2 portable ZIP.** Public latest metadata and canonical HTTP 200 download match the tested 27,049,169-byte ZIP and SHA256 `36c529a89e406f1c75276c073d1ed3a430738b6a48fa62ab629ff9d943a804f3`. Hardware/driver/window composition still affect repaint rates; optimization does not guarantee 60 FPS on all computers.

## Wider snake connections — shipped in 0.8.3

Merged in [PR #14](https://github.com/TheGamingDonKey/potato-mapper/pull/14) and published in [v0.8.3](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.3).

- [x] Choose the centre of the widest facing overlap between the nearest tour neighbours, retaining nearest-boundary fallback for corner-only/separated diagonal arrangements. Overlapping panels share one mapped point when available; nested/concentric panels retain fallback.
- [x] Keep the head visible and distribute the trailing body across surfaces during both exploration and ambient passes; join portal directions in mapped space. Oblique near-corner bends preserve direction by shortening the whole UV ray. Regression failed before correction and passed afterwards.
- [x] Check partial overlaps, touching and overlapping panels, rotation/winding, rendered handoff brightness and animation performance. Actual output inspected around a crossing. Dense four-surface geometry cost remained roughly 2.3 ms in a same-session 0.8.2 comparison; short desktop FPS remains hardware/window dependent.
- [x] Final extracted mapping/Dynamic FX checks and real 0.8.2 launcher update/reopen passed, retaining original fixture project/media, previous runtime and root-launcher backup. Focused review found no remaining blockers.
- [x] Publish and verify the checked portable 0.8.3 update. Public latest metadata and canonical HTTP 200 download match the 27,053,718-byte final ZIP and SHA256 `83e2bc3a1abac3db9c8b99792593a859154020e2760c4cae358523b10ecd6598`. Physical projection remains a user check; corner-based routing still approximates deformed outer mesh edges.

## Potato Scan entrance (shipped in 0.8.4)

- [x] Eight-second procedural entrance follows actual corners and deformed mesh: acquisition, edge tracing, grid assembly, lock and reveal.
- [x] Play entrance, Skip and remembered On output start toggle; blackout pauses the shared clock, Stop/Escape and successful project changes end it.
- [x] Preserve existing media/FX, project settings and Undo; translucent surfaces reveal continuously. Failed project loads retain the current scene.
- [x] Cache CPU mesh and per-context GPU vertices while only time/reveal uniforms change. Hidden/zero-opacity surfaces excluded; scan respects brightness/opacity.
- [x] Real renderer/state regression and visual stage inspection; existing mapping, blending and Dynamic FX checks pass. Performance sampled with visible 1080p output/preview and deformed one/four-layer stress scenes.
- [x] Final extracted portable entrance/FX checks and actual 0.8.3 launcher update to 0.8.4, managed project reopen, retained prior launcher/runtime and unchanged original project/media. Interrupted download, cancelled restart and incomplete payload checks passed.
- [x] Publish and verify [0.8.4](https://github.com/TheGamingDonKey/potato-mapper/releases/tag/v0.8.4). Public latest metadata and canonical HTTP 200 download match the 27,070,173-byte final ZIP and SHA256 `6e9ed67bf42522e6a9378554d7203c392c1853365f3599d240efec45db36f915`. Physical projector appearance remains a user check; camera recognition and richer coordinated choreography are deferred.

## 0.9.0 Seasonal Studio — implemented and locally packaged, not publicly released

- [x] Task-oriented Qt UI, compact output controls, four appearance themes and searchable seasonal catalogue with stable IDs.
- [x] Native Hollow Crown, Lantern Keepers, Midnight Workshop and coherent Shared Snowfall; original ghost helpers retained.
- [x] Previewed partial-edge connections, opt-in fit, disconnect, translation ties, explicit contour walking and original wizard reactions.
- [x] Protected v2 format, permanent exact v1 recovery, incompatible rollback handling and external-save conflict detection.
- [x] Direct launcher package, extracted-runtime regressions and real 0.8.8→0.9.0 upgrade/reopen/rollback checks.
- [x] Store profile and MakeAppx/schema-validated unsigned local QA package with synthetic identity; user projects excluded.
- [ ] Real Store publisher identity, signing, installed-package tests, WACK and Partner Center acceptance.
- [ ] Physical projector and clean-machine acceptance.
- [ ] Further woodland scenes, more actor editing controls and interior route links.

Evidence and boundaries: [local drop handoff](docs/0.9.0-local-drop.md). Existing public release remains 0.8.8.
