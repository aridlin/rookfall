# Rookfall store artwork

Run `bash tools/spotlight/render.sh` from the repository root. The default destination is `build/spotlight`. The output directory should be dedicated to this job.

The export needs the Linux game build dependencies, Clang, GLM, libpng, Playwright from the project dependencies and a Chromium browser. Set `CHROMIUM` to an installed browser path or install the browser bundled with Playwright. The social card uses Barlow Condensed ExtraBold and IBM Plex Mono Bold.

The geometry exporter builds all five pieces with the game’s own atlas code. The print renderer rasterizes those triangles in black, white and carmine (#BC3545). It models highlights, shadows and ink coverage in screen space. A fixed seed keeps the shattering board reproducible. The Chromium pass applies the transparent wordmark and composes the different crops. Only the social card carries a tagline and play URL.

Use the four named capsule PNGs for store placements. For the browser preview, encode share.png as a 1200 × 630 JPEG and serve it alongside index.html as rookfall-share.jpg. A host that allowlists runtime filenames needs to include this image at the game root. The game never fetches the cover as part of a run.
