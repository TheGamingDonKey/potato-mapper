# DevFest expressive animation refinement

Shane authorized implementing this refinement on December 1. He likes the working Falling Blocks replay, but rejects the dated calculator-like frame and under-animated Toronto scene. The target is recognizably modern Google motion and visual design across all ten event animations, not a palette swap. Existing layout, effects, user projects/media, black projection gaps and the 2,500,000,000-byte cap remain constraints. No new approval round or broad repeated validation is needed.

Use Google Material 3 Expressive's spatial springs, restrained effects transitions, shape morphs, coordinated choreography and clean geometric type. Google Sans is available from the official Google Fonts project. Implement these in the existing C++17/Qt/OpenGL renderer; no web framework or new runtime service. The user states that Google/DevFest artwork is authorized for the event.

## The visual direction

- Falling Blocks: retain all placements, line clears and replay timing. Replace the heavy beveled cabinet, LEDs and seven-segment score with a floating rounded Google-style container, clear typography, a compact next-piece card, four-colour accents, animated perimeter signals and event-responsive celebration. Keep the board legible and dominant.
- Toronto: make the whole scene a performance. Coloured rounded buildings assemble in staggered motion; a train and boats travel; cloud forms drift/morph; CN Tower and waterfront receive coordinated signals. The city transforms into a readable DevFest / 2026 reveal and returns cleanly. Avoid a largely static postcard.
- Compiler: rounded cards, flowing brackets/code states and a spring-resolved success symbol. Overprint: rhythmic ribbons, morphing openings and a DevFest moment. Bloom: expressive Google-colour petals that fold, open, connect and resolve into the event identity.
- Courier, Relay, Heron, Pinball, Gecko: keep their distinct characters and routes; replace dated visual details with crisp rounded Google-colour forms. Add anticipation, follow-through, squash/stretch, expressive eye/limb motion and coordinated local accents. Keep motion purposeful instead of random shaking.

## Technical choices

Extend the existing shader and routed vector art. Preserve schema 5 and existing effect IDs, geometry, route clocks and saved settings. Keep the established gameplay/recovery logic. A small bundled Google Sans font and per-context cached type atlas provide smooth projected text without per-frame font rasterization. Avoid shader bitmap text for the event title and container labels.

The alternative of recolouring the existing cabinet fails the user's brief; a replacement rendering engine adds cost without helping this refinement. Use existing native renderers with new artwork and choreography.

## Evidence and references

- https://m3.material.io/styles/motion/overview/how-it-works — expressive spatial springs; effect springs do not overshoot.
- https://design.google/library/expressive-material-design-google-research — expressive shape, type and hierarchy.
- https://design.google/library/google-sans-flex-font — Google's geometric type and open-source family.
- https://github.com/googlefonts/googlesans — official font source and OFL.
- https://developers.google.com/community/devfest/ — current DevFest identity and developer audience.

Validation is proportional: review new native thumbnails and directly exported moving frames, run the existing DevFest check once after integration, and repeat only failures affected by an actual fix. No gameplay/storage schema changes means no repeated exhaustive migration bank. Check the actual distribution and preserve the open mapping before installing. Physical projector acceptance remains a rehearsal task.
