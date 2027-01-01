# Design of the website

The page looks like a sibling of [blood-lang.org](https://blood-lang.org), the site of the language, whose source is in [`site/`](https://github.com/anomalyco/blood/tree/dev/site) of its repository. When that site changes its look, this page follows.

**Ground.** Ink black `#0a0a0a`, always dark, with a faint red stain at the top left and a worn grain over everything. Boxes are `#131211` with a hairline `#343230` and square corners.

**Red.** One printed crimson. `#e8243f` for blocks with black text, `#ff4258` for red text on black. The language's own `#dc1f3a` is a little too dark for small black text (4.3 to 1), so the blocks are a shade lighter.

**Type.** OpenMono for everything, its condensed cut in capitals for the names of sections, Anton for the wordmark alone. Prose is in lower case; names keep their capitals. Notes are in italics. The fonts and their licenses are in `public/fonts`.

**Print.** Blocks, marks, the wordmark and the line under a tab have uneven edges from an SVG displacement filter (`#ink`). Use it on flat red shapes only, never on text to be read. Bars are dots from an ordered dither.

**Layout.** The name of a section and two short sentences stand at the left (260 px), the proof at the right. Below 960 px they stack. Each section shows something at work: a measurement, a keyboard, a table of languages, a crash to try.

**Signature.** The foot of the page names who made the app, with the name in a red block and the links below it. It comes after the downloads, so it never competes with them.

**Motion.** The red blocks are printed once when the page opens, and bars when their tab opens. Nothing moves when the system asks for less motion.

**Not here.** Cards, icons above headings, gradients on text, rounded boxes, praise without proof, numbers of other products that we did not measure ourselves.

## Changing it

- Open `public/index.html` through any web server, such as `python3 -m http.server -d website/public`. There is no build step.
- A merge into `main` publishes it (`.github/workflows/pages.yml`).
- Links, sizes and the version follow the newest release by themselves. What is written in the page is for visitors without JavaScript, so bring it up to date with a release.
- Numbers come from `docs/phase-1/measurements.md` and `docs/benchmarks/vs-code.md`. Change them together.
- When a language gets colors or a language server, change its row in the table of languages.
