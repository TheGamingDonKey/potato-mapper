# DevFest Expressive Implementation Plan

**Goal:** Ship 0.9.16 with modern Google-inspired choreography and framing across all ten DevFest scenes.
**Architecture:** Extend native panel GLSL and routed C++ artwork. Retain the gameplay, route geometry, IDs and format 5. A cached type atlas supplies smooth Google Sans labels. Reuse the build tree and portable launcher.
**Tech stack:** C++17, Qt 6.10.3, OpenGL 3.3; bundled OFL font, no new runtime library.
**Spec:** ../specs/2026-12-01-devfest-expressive-design.md

## Constraints
- At most 2,500,000,000 bytes; baseline 2,047,188,656 bytes.
- Preserve app/Projects, media, .hmap files, the 0.8.8 arrangement and every existing effect.
- Keep 0.9.15 as useful rollback; do not retry previously blocked cleanup.
- User bans redundant broad checks. Review moving native output and run focused checks only.

## Tasks and ownership
- [x] Panel worker owns assets/devfest.glsl only: new frame and five panel performances. Gameplay uniforms and replay unchanged. Use new type-atlas helper described below. No builds.
- [x] Routed worker owns the DevFest art section of src/dynamic.cpp only: modern five characters and local choreography, preserving route/clipping mechanics. No legacy effects, serialization or route-clock changes. No builds.
- [x] Root owns src/devfest-type.h, src/canvas.*, font/resource integration, capture utility, version, docs and releases. Provide cached GL_R8 type atlas, 1024x768, twelve 64-pixel rows. Shader uniforms: sampler2D dfTypeAtlas and float dfTypeRatios[12] (text advance / 64). Rows: custom title line 1 (default DevFest), line 2 (2026), Toronto, Build. Secure. Scale., NEXT, LINES, CODE, BUILD, SHIP, Google Developer Groups, DevFest 2026, { }. White-on-black alpha mask in red channel. For an intended line-box height h, label width is h*dfTypeRatios[row]; UV x=.5+(p.x-centre.x)/h/16, y=(row+.5+(p.y-centre.y)/h)/12. Cache each title and free textures with the GL context.
- [x] Root adds a direct native movie path to the existing thumbnail utility so preview export does not rerun205checks. Pipe frames into existing CapCut FFmpeg; no new encoder dependency or frame-directory accumulation.
- [x] Review actual frames/loops, then run one integrated native check. Fix concrete failures and repeat only the affected checks. Package, launch the exact distribution, save/reopen the user's mapping, install with rollback and push/publish. Update the site preview if release artwork changes.

## Review focus
Keep transparent exterior pixels truly transparent; preserve the loop seam, effect controls and readable title. Check font texture binding does not affect legacy media/chroma textures. Route actors must retain constant projector-pixel size and clip at actual panels. Avoid font uploads every frame and unbounded geometry. No extra visual approval gate is introduced because the user has authorized implementation.
