# An inpainting brush with OpenCV

2026-12-30. Nothing was changed in QPV; this is a study with tests.

**Corrected on the same day:** the advice on `cv::seamlessClone()`, now under «Matching the colours». **Added:** «What newer versions of OpenCV bring».

**Asked:** does OpenCV have inpainting brush capabilities? What is it capable of? What would it entail to add this brush type to the main brushes panel?

## In short

1. **Is it correct?** Half. OpenCV has the inpainting, but no brush. Its function `cv::inpaint()` receives an image and a mask, and fills the masked area from what lies around it. The brush would be QPV's. The `opencv_world4140.dll` you ship already contains the function, so only `qpvmain.dll` needs a rebuild.
2. **What can it do?** It removes thin things very well: scratches, hairs, wires, dust, date stamps, small spots. It is fast: 6 ms for a spot of 100 px. It cannot invent texture. From about 30 px, on photos of 768 × 512 px, it leaves a visible smear on grass, fabric, leaves or water.
3. **What does it entail?** One new function in `qpvmain.dll`, a ninth brush type, and a new kind of stroke: paint first, repair when the button is released. The fill itself is a few lines; the stroke is the real work.
4. **My suggestion:** build the stroke once, and give it two ways to fill: **Smooth** (OpenCV's function) and **Texture** (copies a matching place nearby and adapts its colours). I tested a prototype of the second. It looked better on most textures I viewed, and it also needs nothing but the OpenCV you ship.
5. **A newer OpenCV?** Not needed. The newest version, 5.1.0, brings this brush nothing except that it can run an AI model. A faster version of the fill you already have comes with 4.15.0.

There are four questions for you at the end.

## Words used here

| Word | Meaning |
|---|---|
| inpainting | filling an area from its surroundings, so that it looks as if nothing had been there |
| mask | a black and white image that says which pixels must be replaced |
| hole | the area to fill |
| Telea, NS | the two methods inside `cv::inpaint()`. NS stands for Navier-Stokes |
| radius | how far around each pixel `cv::inpaint()` looks for known colours |
| dab | one touch of the brush; a stroke is a row of dabs |
| error | average difference from the original photo inside the hole, from 0 to 255; lower is better |
| level | one step of brightness, on the scale from 0 to 255 |
| detail kept | how much fine texture the filled area has, compared with the original; 100 % is the same amount |
| healing | copying texture from another place and adapting its colours to the new one |
| model | a file with a trained neural network |
| engine | the library that runs a model; ONNX Runtime is Microsoft's |
| LaMa, MI-GAN | two AI models made for inpainting |
| FSR | Frequency Selective Reconstruction, one of the methods in OpenCV's extra module `xphoto` |
| MP | megapixels |

**How sure is each statement?** «Measured» means that I ran it for this report. «Read» means from the source code or an official page. Anything else is marked.

---

## 1. Is it correct that OpenCV has this?

OpenCV has inpainting for photos in four modules. None of them is a brush: no strokes, no undo, no display.

| Where | What | In the DLL you ship? |
|---|---|---|
| module `photo` | `cv::inpaint()`, methods Telea and NS | **yes** |
| module `photo` | `cv::seamlessClone()`: pastes a piece of image and adapts its colours. Usable for healing, with precautions | **yes** |
| extra module `xphoto` | three more methods: ShiftMap, FSR fast, FSR best | no, OpenCV must be rebuilt |
| extra module `fuzzy` | `cv::ft::inpaint()`, an older method. On 120 strokes it was no better than `cv::inpaint()`, and slower | no, OpenCV must be rebuilt |
| module `dnn` | runs AI models; OpenCV publishes one for inpainting, LaMa | no, and version 4.14 refuses this model (measured) |

- I found both `photo` functions in the export table of your `opencv_world4140.dll`. `photo.hpp` is among your headers.
- I compiled a test program with your headers and your `.lib`, and ran it against your DLL under Wine. It works.
- QPV does not use either of them today.

## 2. What is it capable of?

### What `cv::inpaint()` does
It walks from the border of the hole inwards. Every pixel becomes a weighted average of the known pixels around it. So colours and soft gradients continue into the hole. Nothing is copied, and nothing is invented.

**Its limits** (read in OpenCV's source, tried in your DLL):
- Colour images must have three channels of 8 bits. It refuses QPV's four channels, so transparency has to be handled apart.
- The radius goes from 1 to 100.
- It uses one processor core.
- Its work buffers are as large as the image it receives. A 30 px spot handed over with a whole 24 MP image took 246 ms and 305 MB; with only its surroundings, 0.6 ms.
- Handing over only the surroundings is safe: 288 comparisons with OpenCV 4.14 for Linux, not one pixel different.

### Speed, measured in your DLL

| Round spot | radius 3 | radius 10 |
|---|---|---|
| 10 px | 0.1 ms | 0.9 ms |
| 30 px | 0.6 ms | 5 to 6 ms |
| 60 px | 2 ms | 19 to 22 ms |
| 100 px | 6 ms | 50 to 59 ms |
| 200 px | 22 to 27 ms | 0.2 s |
| 400 px | 91 to 110 ms | 0.8 to 0.9 s |

The time depends on the area. A stroke 100 px wide and 1,200 px long covers about as much as the 400 px spot: 0.1 s with radius 3.

Larger brushes, calculated from this table and not measured: a spot of 990 px, the largest size on the slider, about 0.6 s; with «Size × 2» about 2.5 s; with «Size × 4» on huge images about 10 s.

### Quality, measured
I painted one stroke on each of 24 photos of 768 × 512 px (the Kodak test set), at five widths, and compared the filled area with the original. Each cell shows **error / detail kept**, the median of the 24 photos.

| Stroke width | NS, radius 3 | Telea, radius 3 | Telea, radius 10 | Texture prototype | xphoto FSR fast | xphoto ShiftMap |
|---|---|---|---|---|---|---|
| 3 px | 8.4 / 48 % | 8.6 / 39 % | 9.5 / 17 % | 8.8 / 84 % | 6.8 / 62 % | 12.3 / 98 % |
| 10 px | 11.4 / 46 % | 12.0 / 42 % | 13.8 / 18 % | 14.0 / 88 % | 10.5 / 54 % | 15.1 / 100 % |
| 30 px | 12.2 / 33 % | 12.1 / 29 % | 13.2 / 14 % | 16.6 / 76 % | 12.9 / 51 % | 16.0 / 83 % |
| 60 px | 19.0 / 23 % | 19.0 / 20 % | 19.1 / 11 % | 21.2 / 70 % | 19.1 / 36 % | 25.5 / 85 % |
| 100 px | 21.8 / 22 % | 22.3 / 19 % | 21.7 / 10 % | 26.1 / 85 % | 24.7 / 31 % | 30.5 / 90 % |
| Time per stroke | 3 to 30 ms | 3 to 25 ms | 14 to 193 ms | 0.07 to 0.23 s | 0.08 to 0.9 s | 2 to 7 s |

Single spots, five on each photo:

| Spot | NS, radius 3 | Texture prototype |
|---|---|---|
| 12 px | 7.7 / 43 % | 7.8 / 98 % |
| 24 px | 8.5 / 35 % | 9.7 / 92 % |
| 40 px | 14.0 / 30 % | 16.0 / 89 % |

**On large photos the widths mean something else.** The same leaf covers more pixels at 24 MP, so a 30 px hole is a smaller part of the scene there, and the blur should show later. I did not measure large photos. The texture prototype was tested up to 100 px only.

**How to read this:**
- **Error alone misleads.** A blur is the safest guess, so it scores well while the eye sees a smear at once. Copied leaves are never the original leaves, so they score worse and look right. By error, NS beats the texture prototype on at least 18 of the 24 photos at every width.
- **A larger radius is not better.** It is about eight times slower and loses detail. So the brush needs no radius slider; 3 is right.
- **NS or Telea hardly matters.** NS keeps slightly more detail. I would use NS and offer no choice.

These times come from Linux, one core per stroke. The prototype is written in Python; ShiftMap received a crop of 384 × 384 px.

### What it looks like
The pictures are on a private page; the link is in my message. What I see in them:

| Subject | `cv::inpaint()` | Texture prototype |
|---|---|---|
| thin scratch over a face and a knitted hat | invisible repair | invisible repair |
| 10 px stroke on skin | very good, a faint line remains | invisible |
| 30 px stroke through bushes and water | clear smear | good |
| 30 px stroke across window shutters and a petal | clear smear | mixed, the slats do not line up |
| 60 px stroke over a meadow and a pond | clear smear | very good, but it repeats a post that stood nearby |
| 100 px stroke in a cloudy sky | streaks | copies a whole cloud into the empty sky |
| black mark over lettering on a plane | smear | wrong: copies the lettering |

### Good for, and not for

| Good for | Not for |
|---|---|
| scratches, folds and dust on scanned photos | removing a person or a car |
| hairs, wires, sensor spots | holes wider than about 30 px on texture |
| thin text or date stamps | rebuilding a pattern, a face or lettering |
| pimples, small stains | |
| larger areas on smooth ground, such as clear sky or plain walls. I expect this but did not measure it; the grain of the photo gets lost | |

### The alternatives

| Alternative | Verdict |
|---|---|
| **Texture prototype**: finds the place nearby whose surroundings fit best, copies it, adapts the colours | **The best addition.** Uses only functions of your DLL (`cv::matchTemplate()`, `cv::filter2D()`, `cv::resize()`). About 35 lines in Python; I expect 150 to 200 in C++. Sometimes copies something unwanted; then undo and paint again |
| **Healing with a source you choose**, as in [GIMP's Heal tool](https://docs.gimp.org/3.0/en/gimp-tool-heal.html): the cloner, plus colour matching | Works, and fast enough. There are two ways to adapt the colours; see «Matching the colours» below |
| `xphoto` FSR fast | a little better than `cv::inpaint()` on thin lines, but still a blur on wide ones. Not worth rebuilding OpenCV |
| `xphoto` ShiftMap | 2 to 7 s for a stroke, and it copied a flower into the shutters. No |
| **LaMa** (AI) | **clearly the best on wide holes.** On 8 photos at 30, 60 and 100 px: error 13.1, 18.5 and 20.6, detail 90 to 95 %; NS had 21.1, 21.5 and 21.6 on the same photos. But 3 s per fill here, always at 512 × 512 px, and a [model file of 93 MB](https://huggingface.co/opencv/inpainting_lama) |
| MI-GAN (AI, 28 MB) | out: [its authors say](https://github.com/Picsart-AI-Research/MI-GAN#license) that the model is for research or evaluation only, also in free software |

**About LaMa:** your OpenCV 4.14 fails to load it, with an error in one layer. OpenCV 5.1 runs it, with the same scores as ONNX Runtime on 6 photos, but needs 20 to 30 s to load it; ONNX Runtime needs 2 s. The coming 4.15.0 will most likely refuse it too, because the file with the failing layer is unchanged there (read, not tried). So LaMa needs OpenCV 5 or ONNX Runtime, and depends on the engine question that is still open in `opencv-mask-tools-2026-12-29.md` (question 5). OpenCV's page gives the licence as Apache 2.0. According to search summaries it was trained on the Places photo collection, whose terms allow only research and education; look into that before shipping it.

### Matching the colours
This is needed when you choose the source yourself, as with the Cloner. There are two ways, and both work with the DLL you ship:
- **`cv::seamlessClone()`**, OpenCV's function;
- **the colour correction of my texture prototype**: it takes the colour differences around the spot and spreads them smoothly over it.

`cv::seamlessClone()` has three traps, in your 4.14.0 and in 5.1.0 (measured):
1. **It shrinks the mask by 3 px on every side.** A spot of up to 6 px gets nothing. And if the edge of the blemish lies in that border, its colour spreads over the entire spot. The mask must first be grown by 3 px.
2. **It changes pixels around the spot too.** Writing back only the spot protects them, but leaves a step at its edge.
3. **It overwrites the mask it receives.** It must get a copy.

I compared both ways on 24 photos, with 72 spots of each size. The values are for spots of 10, 30 and 100 px, the median of the 72:

| | A. `seamlessClone()` as it is | B. Mask grown by 3 px, everything kept | C. Like B, only the spot written back | D. Correction of the prototype |
|---|---|---|---|---|
| Error inside the spot | 32, 69, 80 | 2.5, 2.3, 4.2 | 2.5, 2.3, 4.2 | **1.2, 1.9, 4.0** |
| Step at the edge | not measured | **8, 7, 8** | 11, 12, 17 | 8, 8, 9 |
| Pixels right beside the spot, largest change | not usable anyway | 17, 28, 54 | none | none |
| Time | 0.2, 0.5, 4 ms | 0.2, 0.6, 5 ms | 0.2, 0.6, 5 ms | 2, 4, 13 ms, in Python |

- **Error inside:** I painted a black blemish and healed it with the same piece of photo under a different light, so the right answer is known. The blemish was 2 px smaller on every side than the stroke.
- **Step at the edge:** 0 would be an invisible edge. The source came from an unrelated place of the photo. With the plain Cloner the step is 43 to 50 levels.

**I suggest D, the correction of the prototype;** the choice is yours.
- Inside the spot, B, C and D are about equal.
- B has the least visible edge, but it changes pixels that the stroke has not touched. Undo and «Paint inside selection» rely on that not happening (section 3).
- Of the two that leave the surroundings alone, D had the smaller step on all 216 spots. The texture fill needs its code anyway.
- C remains a usable second choice, if the three precautions are taken.

**Limits of this comparison:** these are numbers only, I looked at no pictures. The spots had hard edges; a soft brush should hide a part of the step, which I did not measure.

### What newer versions of OpenCV bring
The newest version is 5.1.0, of 6 November 2026. Your 4.14.0 is the newest release of version 4. 4.15.0 was planned for Christmas and is not out yet (30 December). It will be the last regular release of version 4; after it come only critical security fixes.

| Function | In 5.1.0 | Coming in 4.15.0 and 5.2 | Matters for this brush? |
|---|---|---|---|
| `cv::inpaint()` | same pictures, same speed | **same pictures, 2.4 times faster with NS, 1.8 times with Telea** | a little, see below |
| `cv::matchTemplate()` | up to 2 times faster, only in very large search areas | nothing relevant | no: 112 → 111 ms at the size that a 100 px brush needs |
| `cv::filter2D()`, `cv::resize()` | same speed | some speed-ups, not measured | no, they take little of the time |
| `cv::seamlessClone()` | unchanged, with its three traps | up to 1.9 times faster from 100 px, no gain at 30 px; no longer overwrites the mask. The first two traps stay in 4.15.0; a fix for the first is proposed, for version 5 only | only for matching colours |
| `xphoto` | its fill methods are unchanged | nothing | no |
| `dnn` | runs LaMa | nothing found about its loading time | only for an AI fill |

The faster `cv::inpaint()`, measured by compiling the unreleased source of 4.15.0 against your DLL. For 5.2 I only read that it has the same change. The strokes were 120 to 300 px long, with radius 3:

| Stroke width | NS now | NS coming | Telea now | Telea coming |
|---|---|---|---|---|
| 10 px | 1.4 ms | 0.5 ms | 1.3 ms | 0.7 ms |
| 30 px | 3.9 ms | 1.6 ms | 3.4 ms | 1.8 ms |
| 60 px | 12 ms | 4.9 ms | 10 ms | 5.6 ms |
| 100 px | 33 ms | 14 ms | 28 ms | 16 ms |

- All 120 strokes gave the same picture to the pixel, with both methods.
- The gain would mostly help live filling, way B in section 3.
- A bug report of 30 December says that NS repairs one diagonal direction worse than the other. That is true on a test pattern (error 77 against 52). I corrected it in a test copy, as the bug report proposes: on the 120 strokes it changed next to nothing. So it is no reason to wait.

**I suggest building the brush on 4.14.0** and taking 4.15.0 later for the speed. That means rebuilding OpenCV and `qpvmain.dll`. The version is part of the file name, so `opencv_world4150` has to be entered in `qpv-main.vcxproj` and in the list of files at the top of `quick-picto-viewer.ahk`. I expect no other changes in your source code, but did not try. Moving to version 5 only for this brush is not worth it.

---

## 3. What would it entail in QPV?

### The main decision: when is the hole filled?

QPV's brushes finish every dab at once. For inpainting that is the wrong moment: while you follow a scratch, the part ahead is still there, so every dab takes its colour from the scratch.

I measured it. I drew a black or white mark on the same 24 photos and painted over it with a slightly wider brush:

| Width of the mark | Filled at every dab (Telea) | Filled when the button is released (Telea) | The same, with NS | The same, with the texture prototype |
|---|---|---|---|---|
| 3 px | **25.6**, a pale scratch remains; worse on all 24 photos | 8.5 | 8.3 | 8.3 |
| 10 px | 13.9 | 13.4 | 12.6 | 15.4 |
| 30 px | 20.0 | 21.5 | 20.7 | 23.8 |
| 60 px | 25.3 | 23.4 | 22.5 | 26.0 |

For wide marks the moment makes little difference. For thin scratches, the best use of this brush, filling at every dab does not work.

| Way | For | Against |
|---|---|---|
| **A. When the button is released** | correct result, one fill per stroke | you see the repair only at the end. As far as I know, Photoshop's spot healing brush works like this |
| B. Live: refill the entire stroke at every move | the same final result, visible while painting | gets slower as the stroke grows: 0.1 s per move at 100 × 1,200 px, or about 0.04 s with OpenCV 4.15.0 (calculated). The part ahead looks wrong until you cover it |
| C. At every dab | the least work: a new branch in `PaintBrushLarge()` | fails on thin scratches |

I suggest A. B can be added later; it uses the same parts.

### How the stroke would work
1. **While painting,** the dabs lay a translucent colour over the area, through the code of the present soft brush. The DLL already keeps two things per stroke, in blocks of 128 × 128 px: the opacity laid on each pixel (`brushOpacityChunks`), and, for some blending modes, the pixels as they were before (`brushOriginalPixelChunks`). Together they are the mask and the original.
2. **On release,** a new function, for instance `HealBrushStroke()`:
   - puts the original pixels back;
   - splits the mask into separate pieces, so that symmetry does not make it work on the entire image;
   - copies each piece with a small margin into a three-channel image and fills it;
   - writes the result back, mixed by the opacity laid. So Softness, Opacity and pen pressure keep working.
3. **Undo** then records the stroke, as today.

### In `qpvmain.dll`
All in `lib/paint-brush.h`, which can reach the stroke's blocks. I expect 120 to 150 lines for the stroke with OpenCV's fill, and 150 to 200 more for the texture fill.
- **The type number is tested in many places here too.** Tests such as `brushType>=5`, `>=6` and `>=7` would treat type 9 as an effects or deforming brush, and the final `switch` has no branch for it.
- The blocks are used only when `brushType<=5` and airbrush mode is off. Four such tests must also let the new type in. The original pixels are kept only for some blending modes; the new type always needs them.
- Every `cv::` call needs `try`/`catch`, as in `SnapMaskToEdges()`.
- The rows are top-down for normal images and bottom-up for huge ones; the new function must handle both, as the brushes do.

### In the script

**`ActPaintBrushNow()`**
- The new call goes after the loop, but before `ResetBrushOpacityMap()`, which discards the mask, and before `recordBrushUndoLevel()`.
- **The brush needs a stepping of its own.** With «Stepping» at 0, a fast move gets only one dab, under the pointer. For a repair that would leave pieces of the scratch between the dabs. About a quarter of the brush size is right.
- Airbrush mode must be passed on as off, or the DLL keeps no mask.

**The number 9.** New types must go to the end of the list, because the number is saved in the settings. But the script has 38 lines that test `BrushToolType` with `>` or `>=`, and 21 of them mean «smudge, pinch or bulge» or «pinch or bulge». A ninth type would be taken for a deformer:
- with Wetness at 0, painting would stop with «No brush effect to apply»;
- the aspect ratio would be ignored, and the step would be 2 px;
- the Wetness slider would be called «Deform intensity».

So each of the 38 has to be read: 10 are in `ActPaintBrushNow()`, 7 in `updateUIbrushTool()`, the rest in 17 other functions.

The opposite tests, `<` and `<=`, need the same reading, because they would shut the new type out without any message: auto-rotate and the turned outline of the brush (`<=6`), the exact clock of the stroke (`<7`), the random offsets (`<6`).

**The panel and its companions**

| Place | Change |
|---|---|
| `PanelBrushTool()` | the new entry in the list of types; a list for the kind of fill, if you want both |
| `ReadSettingsBrushPanel()` | the allowed range goes from 1–8 to 1–9 |
| `isBrushOptionAvailable()` | Size, Opacity, Softness, Angle: yes. Wetness, Blur strength, Dry-out rate, Texture, Airbrush, Blending mode, colours: no |
| `updateUIbrushTool()` | the same for the controls that it handles by itself, such as Stepping |
| `createLivePreviewBrush()` | the small preview may stay the white spot that the other brushes without colour have |
| collapsed brush toolbar | takes the new name from the list by itself. A list for the kind of fill would need a control of its own there |
| right-click menu (`addMenuBonusesBrushTools()`), status text, `BtnHelpBrushes()` («Eight distinct brush types») | text and a menu entry |
| `help-keyboard-shortcuts.txt`, `general-code-overview.txt` | text |

The alpha mask panels have their own list of types and stay as they are.

### What works without extra effort
- **Undo**, for normal and huge images: the repair changes only pixels that the stroke has touched, and their tiles are saved already.
- **Huge images:** the time depends on the stroke, not on the image.
- **Selection:** «Paint inside selection» keeps the mask inside. The fill may still read colours outside it, which is what one wants near its border.
- **Symmetry**, once the mask is split into pieces.

### What needs care
- **Transparent pixels** have hidden colours that would leak into the repair. Fully transparent pixels should count as part of the hole, without being changed. Opacity itself needs a second fill, only when the area contains transparency.
- **A hole without surroundings**, for instance when the stroke covers the entire image: then leave the image as it is and show a message.
- **The translucent colour must never remain** in the image. The loop has one exit, so the repair always runs; if it fails, it must still put the original pixels back.

### Files, branch, tests
- **Files:** five: `quick-picto-viewer.ahk`, `paint-brush.h`, `general-code-overview.txt`, `help-keyboard-shortcuts.txt`, and this report. By your rule, no new branch. With a new toolbar icon or a header file of its own it would be more than five, and then a branch.
- **`opencv_world4140.dll` stays as it is.** You would have to build `qpvmain.dll`. Script and DLL belong together: with an old DLL the brush would leave its colour on the image.
- **Tests I would run:** normal and huge images, 24 and 32 bits, mirrored views, zoom, selection, symmetry, pen pressure, undo and redo, and the eight present brushes for unchanged results.

### Two by-products
The same function would serve two more tools, if you want them later:
- **«Repair selected area»**: a menu command that fills the selection from its surroundings. No stroke needed, so it is the smallest piece of work here.
- **«Match colours» for the Cloner**: you choose the source as today, and the colours are adapted when the button is released. The method is in section 2, «Matching the colours».

---

## 4. Questions for you

1. **When should the area be filled?** A, when the button is released (my suggestion); B, live; C, at every dab.
2. **What should fill it?** Smooth only (OpenCV); Texture only; or both, with a small list to choose (my suggestion). The texture fill is my own prototype and roughly doubles the DLL code.
3. **How should it be called?** «Healing» (my suggestion, known from other programs), «Repair» or «Inpaint». The collapsed toolbar shows only the first word.
4. **What else belongs to the first version?** Only the list and the right-click menu (my suggestion), or also a keyboard shortcut, a toolbar button, or one of the two by-products? «Match colours» can work in two ways; see «Matching the colours» in section 2.

---

**Test kit:** `.claude/scratch/inpaint-2026-12-30/` on the PC where I work, with a README. The quality tests used OpenCV 4.14.0 for Linux, the version you ship; the speed table comes from your own DLL under Wine, on an i7-7700T. Nothing was tested on Windows. A second kit, `.claude/scratch/opencv-51-functions-2026-12-30/`, holds the tests of the newer versions and of the colour matching. There, 5.1.0 was a Windows DLL built with the same options as yours; LaMa and the colour matching ran in the Linux packages.

**Sources:** [OpenCV's inpainting header](https://github.com/opencv/opencv/blob/4.x/modules/photo/include/opencv2/photo.hpp) · [the `xphoto` header](https://github.com/opencv/opencv_contrib/blob/4.x/modules/xphoto/include/opencv2/xphoto/inpainting.hpp) · [LaMa at OpenCV](https://huggingface.co/opencv/inpainting_lama) · [MI-GAN's licence](https://github.com/Picsart-AI-Research/MI-GAN#license) · [GIMP's Heal tool](https://docs.gimp.org/3.0/en/gimp-tool-heal.html) · [the Kodak photos](https://r0k.us/graphics/kodak/), released for unrestricted usage according to that page · [OpenCV's releases](https://github.com/opencv/opencv/releases) and [change log](https://github.com/opencv/opencv/wiki/OpenCV-Change-Logs#version510) · [the end of 4.x](https://github.com/opencv/opencv/issues/31466) · [faster `inpaint()`](https://github.com/opencv/opencv/pull/30242) · [faster `seamlessClone()`](https://github.com/opencv/opencv/pull/31065) and [its mask fix](https://github.com/opencv/opencv/pull/30452) · [the fix proposed for the 3 px](https://github.com/opencv/opencv/pull/31811) · [the bug report on NS](https://github.com/opencv/opencv/issues/32124)
