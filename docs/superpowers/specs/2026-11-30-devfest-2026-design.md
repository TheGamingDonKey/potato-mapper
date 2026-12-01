# Potato Mapper — DevFest 2026 approved design

Status: approved by Shane and implemented as 0.9.15. See [the release handoff](../../0.9.15-devfest-2026.md) for actual validation and publication status. The sequence below records the approved design, not a claim of physical-projector acceptance.
Prepared: November 30, 2026. Release: 0.9.15 — DevFest 2026.

## Confirmed brief

Build an original collection for GDG Cloud Toronto DevFest at Toronto Pavilion on December 11, 2026, projected onto several separate panels or objects. Shane confirmed this event and arrangement. The [organizer's event page](https://gdg.community.dev/events/details/google-gdg-cloud-toronto-presents-google-developer-group-devfest-toronto-2026/) confirms the date and venue.

Use the existing Windows application and its current one-projector workflow. Several mapped objects are supported within that projector's output. Multiple independent projector outputs are outside this milestone. Preserve the familiar 0.8.8 control arrangement, existing themes, all older effects, surface editing, connect/disconnect, projects and media.

Add a sideways DevFest 2026 flyout to Potato FX. Include both individual-panel effects and performances that travel through a chosen sequence of panels. The falling-blocks scene must look like an actual game being played, run autonomously and repeat convincingly. Treat the existing pixel effects as inspiration for original motion and artwork.

## Verified baseline

Read-only checks during this planning turn established:

- Source: C:\Users\mrbos\Downloads\Potato Mapper.
- Local branch codex/christmas-cutouts, HEAD 9e71a17803946a0834c161d2f42ccb2811c90387. GitHub main and that remote branch point to the same commit.
- GitHub latest stable release and installed current runtime: 0.9.14. GitHub has 18 releases and 18 tags at the time of this check.
- Installed previous runtime: 0.9.13. All 100 current-runtime and 99 previous-runtime manifest entries matched their file hashes.
- v0.8.8 remains a GitHub tag and downloadable Windows ZIP. This verifies remote availability, not that its runtime is installed locally or that it can read newer project features.
- Combined counted project/design storage: 1,835,645,122 bytes. Shane's new ceiling is 2,500,000,000 bytes, giving 664,354,878 bytes of headroom before this small document.
- The storage script still enforces the previous 1.9 GB ceiling. Updating its limit and reservation checks is an implementation task after approval.
- Unrelated local edits and untracked Aurora screenshots remain untouched.

Current and previous runtime integrity and remote publication are verified now. Earlier release evidence records packaged launch/update/cutout checks; those checks were not rerun during this planning turn. Physical event projection has not been verified.

## Creative direction

Ten scenes, differentiated by shape, choreography, spatial logic and pacing. A palette swap does not count as a new animation. Each has a readable large-scale action, a quieter beat and an authored return to its starting state.

Common visual rules: strong silhouettes, controlled bloom, crisp pixel edges where appropriate, few competing focal points, short readable typography, and useful black space. Expressive characters look toward their destination, anticipate a jump, compress on landing and settle; they do not simply translate at constant speed. Fine text, dense particles and continuous full-screen flashes are poor defaults for a lit venue.

| Proposed animation | Distinct action and loop | Placement |
| --- | --- | --- |
| Portal Courier | A chunky original parcel robot looks toward the next panel, crouches, throws its crate through a portal first, then jumps after it and lands with a bounce. The last delivery opens a return hatch. About 32 seconds. | Routed |
| Pixel Relay | One large square packet passes between oversized hinged signal flags on successive panels. Each flag stays flipped until a returning acknowledgement folds them in reverse order. Strong pixel shapes and mechanical timing distinguish it from the existing snake. About 24 seconds. | Routed |
| Foldwing Heron | A sheet makes three visible folds into a long-necked waterfront bird. Broad wingbeats carry it between panels; it folds into a paper boat at the last landing and drifts out as the next sheet arrives. About 40 seconds. | Routed |
| Pinball Portals | A large glossy ball hits a different luminous bumper on each panel, compresses a spring, banks through timed portal crossings and drains on the last panel. The first plunger reloads to begin again. About 24 seconds. | Routed |
| Stencil Gecko | Four splayed feet cling to panel edges; an eye peeks from the next edge before the body pulls through. Its tail disappears into the final crack while the first toes return. About 32 seconds. | Routed |
| Falling Blocks | A scripted, legal falling-block game shows positioning, rotation, landing, stacking and genuine row clears. A satisfying recovery clears the final board; a full-width DEVFEST / 2026 title holds before the empty board restarts. About 48 seconds. | Individual panel |
| Toronto Blue Hour | One signal climbs from a pixel waterfront street grid through downtown windows to the tower's observation deck. A broad beacon sweeps the lake; the city settles back into dusk. About 40 seconds. | Individual panel |
| Split-Flap Compiler | Three oversized mechanical tiles flip through brackets and a simple build sequence to a giant checkmark. Deliberate staggered flips and a final return flap close the loop. About 24 seconds. | Individual panel |
| Overprint Waves | Broad diagonal ribbons cross at different rates, making moving diamond apertures and clear overlapping colours. Each travels an integral number of repeats for continuous optical motion. About 24 seconds. | Individual panel |
| Packet Bloom | A pulse climbs a sparse branching graph and unfolds six large geometric petals in succession. A reply pulse folds them back to one seed. About 32 seconds. | Individual panel |

Durations are authored defaults, not final measured output. Each routed scene also works with one participating panel. General panel effects can run independently around a routed performance. Keep the falling-block board inside one suitable panel so separated objects do not split its gameplay into unreadable fragments.

The first demonstrations should be Portal Courier, Falling Blocks and Toronto Blue Hour. Together they prove inter-panel travel, expressive character behavior, a convincing autonomous loop and a locally recognizable scene. Review the moving native output before completing the rest of the collection. Reserve the prominent event-title reveal for Falling Blocks instead of repeating the same title ending in every effect.

## How the controls work

Keep the current Potato FX toolbar position and its primary click, which opens the existing inspector. Add a split-arrow menu there. Its DevFest 2026 row opens a native sideways submenu on hover. Clicking also works; keyboard navigation uses arrows, Enter and Escape. Near a screen edge the submenu opens toward available space.

The existing animation selector and Browse animations control stay available. The library gains a DevFest 2026 category with the same ten entries and clear panel/performance labels. One effect registry supplies names, thumbnails and commands to both entry points. Hover previews do not change the project.

Selecting an individual-panel scene applies it to the selected surface through the current workflow. Selecting a routed scene chooses the scene's single routed performance and exposes membership/order controls in the existing Dynamic FX section. Show the affected panels before Apply. Initially include the selected panel; Add visible includes the remaining visible surfaces. Replacing a running routed effect replaces that performance only. Do not silently change unrelated panel animations.

Routed artwork composites as a transparent overlay above each participating panel's existing content. Joining or leaving the route never overwrites that panel's individual effect or media. Those base animations continue on their existing clock; switching off the routed scene simply removes the overlay. Examples start with black base content for a clean subject-only projection. This is the chosen default for the new DevFest scenes; preserve the behavior of older Dynamic FX presets.

Provide checkboxes for participants, Up/Down order, Auto-nearest, Reverse, and a route overlay in the editor. Route arrows and handles never reach the projector. Keep current surface menus, including Delete, Connect and Disconnect.

Common parameters: play/pause, restart, speed, brightness, palette and effect size. Expose density or trail length only when meaningful. Falling Blocks adds board scale and playback speed; its moves are authored, without gameplay controls. Custom title text fits inside safe bounds and uses the existing text rendering facilities. Parameter changes are undoable and saved; animation ticks do not dirty the project.

## Rendering and inter-panel behavior

Recommended approach: native procedural C++/OpenGL scenes with small original sprite/text assets where needed. Pre-rendered videos make editing and arbitrary panel routes harder and consume more disk. Building a full game adds scope without improving the requested autonomous display.

Retain C++17, Qt and the existing OpenGL 3.3 renderer. Append local pattern IDs after the current 0–27; do not renumber existing effects. Routed scenes use a separate typed effect kind through the existing performance group, preserving current Dynamic effect IDs and behavior.

A single scene clock drives all participating surfaces. A shared actor is evaluated once in projector/output space and clipped against the actual warped surface geometry. Its width and travel distance are measured consistently in output pixels so changing panel size does not stretch the character or change speed unexpectedly.

Current limitations are explicit: the snake orders surfaces by identifier and skips gap distance; Santa follows an axis-ordered route. Neither is already a general editable tour. Extract reusable geometry utilities and add ordered route waypoints with explicit time for on-panel travel and gaps. Auto-nearest is a starting suggestion; stored order remains authoritative.

Animation routes are independent of geometric attachment. Adding a panel to a route preserves its measured position and warp. A portal exit or takeoff anticipates the crossing; while the actor is in an unmapped gap, output stays black; the next panel shows the timed arrival. Attached edges share continuous phase. Pinball bounces and heron flight are authored trajectories with repeatable timing, without introducing a general physics engine.

Store persistent unique route identifiers and resolve them safely after duplication, deletion, undo or load. Duplicating a surface gives the duplicate its own route identity. A deleted/hidden member is skipped safely; disconnected geometry remains valid because route order is separately defined.

Evaluate loops from a fixed seed and time modulo period. Avoid random choices per frame and frame-rate-dependent accumulated simulation. Falling Blocks uses validated board snapshots, legal placements and lock/clear events with interpolation. Its authored final clear reaches the same empty state as its opening. Show the title on a full-width end card inside the panel, rather than squeezing seven letters into the ten-column playing well. The author can vary a sequence later without introducing nondeterministic gameplay.

Render empty regions with real alpha when compositing in-app; output black outside subjects and mapped objects. Keep scene glow clipped and controlled so an unintended rectangular background does not appear on the wall. Physical black level still depends on the projector and venue light.

Cache geometry and text/sprite resources; avoid per-frame texture uploads and growing particle lists. Target sustained 60 fps at 1080p on the existing laptop, subject to measured native output. Provide a bounded lower-quality setting if needed. This is a performance target, not a current result.

## Project safety, storage and rollback

Use one source branch, proposed codex/devfest-2026, and the existing controlled build tree. Keep 0.9.14 working throughout development. After a successful install, retain it as the useful previous runtime; older releases remain recoverable from GitHub.

Keep original mapping and media bytes intact. Projects containing event-specific route data need a versioned project-format extension, proposed schema 5. Save it only when required. Existing schema 1–4 files remain readable. Before upgrading an existing file, create and verify the existing byte-exact versioned recovery copy. A prior binary cannot be expected to understand new effects.

The current rollback dialog in src/main.cpp hard-codes version-1 recovery guidance and blocks newer open projects. Correct this to identify the actual compatible recovery file and target version before release. Verify rollback with synthetic projects and linked media. Git source history is separate from personal-media backup.

Update all storage gate values to the authorized 2.5 GB ceiling once development begins. Count source, Git, build tree, current/rollback runtimes, staging, archives and design artifacts using the existing project inventory. Reserve space before packaging. Use a working target below 2.3 GB so updates have headroom; stop or prune only verified replaceable outputs before approaching the hard cap.

Procedural effects and small textures should keep the shipped addition in the low tens of MB; measure it rather than promise a final size now. Produce preview clips one scene at a time, encode promptly and remove only their temporary generated frames. Avoid parallel release trees, duplicate dependency installs and large video libraries. Never delete projects, media, their recovery copies or the useful rollback to make room.

## Execution and evidence after approval

1. Preserve the 0.9.14 baseline, verify protected-file hashes, create the feature branch, and update the storage gate.
2. Add the registry/flyout and route model without renumbering existing IDs. Demonstrate Portal Courier, Falling Blocks and Toronto Blue Hour in Potato Mapper's actual output.
3. Finish the remaining seven scenes and effect controls. Include small self-contained examples for three separated panels, an irregular/staggered arrangement and the falling-block board.
4. Review complete moving loops for first/last-frame continuity, silhouette readability, character anticipation/settling and visibly different art direction. Measure output on simple, rotated, deformed, overlapping and separated surfaces. Include a three-panel layout with a broad dark gap and a raised panel: the courier crouch and gecko peek should guide attention toward the arriving character. Test pause/restart, route reorder, hidden/deleted members and undo/reopen.
5. Check the real output framebuffer for transparency and black gaps. Compare editor/projector timing. Exercise existing Christmas/Halloween patterns, connect/disconnect, surface Delete, media playback and protected project reopen.
6. Package once. Run the extracted distribution from a normal Downloads folder with no developer PATH, plus the known long Unicode path. Test normal update, interrupted/incomplete update, rollback and reopening synthetic saved media. Verify package/runtime hashes and storage again.
7. Install only the validated candidate, retain 0.9.14, push the completed source, verify remote refs, and publish the tested release/download links. Keep release state distinct from local implementation.
8. Rehearse the saved layout on the actual projector before December 11. Verify focus, panel alignment, timing across gaps, title size and black level in the intended lighting. Keep a known-working event package and mapping ready offline.

The main creative success test is that these are ten different performances, not ten colour treatments. The main engineering success test is an offline portable build that opens saved work, preserves the existing layout and features, plays the routes predictably and can return safely to the prior working version.

Exact venue panel geometry, viewing distance and ambient lighting remain rehearsal inputs. They do not block the proposed adjustable design. Multiple simultaneous routed groups, a new UI/theme overhaul, Store certification and unrelated backlog items are not part of this DevFest milestone.
