# Isolating objects with the alpha mask: the options compared

2026-12-29. Tests and online research; no application code was changed. This replaces the first version of the same day, which covered OpenCV only and had wrong figures for the wand (see «Corrections»).

**Asked:** does OpenCV offer something better suited than the magic wand, or something that refines the mask to match the visual elements the user wants to isolate? Then: research the options online, compare them, and say what each would entail.

## In short

- **The wand is right for areas of one colour, and wrong for whole objects.** It compares colours with the clicked pixel and knows nothing about edges.
- **OpenCV can do better with what you already ship.** Two of its functions isolate an object from the selection box and snap a rough mask to the edges in the image. Only `qpvmain.dll` needs a rebuild.
- **Small AI models are better at finding the object**, not at tracing its border. MobileSAM found a leaf among other leaves from one click, where OpenCV failed. Its border is rounded off on large photos; OpenCV's snap repairs that.
- **My suggestion, in two stages:**
  1. OpenCV: «Snap mask to edges», «Remove specks and holes», «Isolate object in selection».
  2. Later, if you want it: a «Smart wand» with MobileSAM, as an optional download of about 30 MB. The snap from stage 1 is needed for it anyway.

## Words used here

| Word | Meaning |
|---|---|
| grab cut | `cv::grabCut()`: learns the colours of the object and of its surroundings, then finds the cheapest border between them. Needs a box or strokes |
| watershed | `cv::watershed()`: grows known areas until they meet; they meet at the strongest edges |
| strokes | brush lines that mean «this is the object» or «this is background» |
| snap | everything deeper inside the mask than the reach stays white, everything farther outside stays black, and watershed decides the strip between |
| reach | how far from the mask's present border the new one is searched, in image pixels |
| model | a file with a trained neural network |
| engine | the library that runs a model |
| match | the area shared by the mask and the true outline, divided by the area of both together; 1.00 is perfect |

## 1. The options at a glance

| Option | What the user does | Average match | Time | What you must add | Windows 7 |
|---|---|---|---|---|---|
| Today's wand, 3 best clicks | clicks, sets the tolerance | 0.76 | 0.04 s a click | nothing | yes |
| **A. Snap to edges** (OpenCV) | paints roughly, presses a button | 0.94, from 0.90 | 0.1 s at 6 MP, 0.5 s at 24 MP | code in `qpvmain.dll` | yes |
| **B. Isolate the selection** (OpenCV) | selects the object | 0.88 | 0.5 s at 6 MP, 0.9 s at 24 MP | code in `qpvmain.dll` | yes |
| **C. Remove specks and holes** (OpenCV) | presses a button after the wand | 0.82, from 0.76 | 0.07 s at 6 MP, 0.25 s at 24 MP | code in `qpvmain.dll` | yes |
| D. Strokes (OpenCV) | paints a few lines | 0.93 to 0.94 | under 0.5 s | A or B, and a new kind of mask layer | yes |
| **E. MobileSAM** (AI) | one click, or a box | 0.75 click, 0.92 box | 0.55 s for the image, then 0.04 s a click | a DLL and a 27 MB model | needs your own build |
| F. EfficientSAM through OpenCV (AI) | a box | 0.72 | 1.1 s each time | OpenCV rebuilt, a 48 MB model | probably |
| G. ISNet (AI) | nothing, or selects the object | 0.95 with the box | 1.6 s | a 21 MB engine and a model of 88 to 176 MB | not with today's engine |
| H. BiRefNet lite (AI) | the same | 0.92 with the box | 9 to 21 s here | the same kind of parts, or the engine of E | depends on the engine |

Averages hide the failures. The next table shows them.

## 2. The test

Four photos: a football player, a butterfly, an orange wedge, an apple. I traced their outlines by hand. Every method had to find the same outline.

| Method | Player | Butterfly | Orange | Apple |
|---|---|---|---|---|
| Wand, 1 best click | 0.34 | 0.69 | 0.64 | 0.88 |
| Wand, 3 best clicks | 0.52 | 0.75 | 0.82 | 0.95 |
| Wand, 10 best clicks | 0.73 | 0.79 | 0.90 | 0.98 |
| Wand, 3 best clicks, then C | 0.58 | 0.89 | 0.86 | 0.95 |
| B: grab cut from the box | 0.65 | 0.96 | 0.95 | 0.97 |
| B, then the brush on the mistakes, then A | **0.64** | 0.97 | 0.95 | 0.97 |
| D: strokes, grab cut | 0.88 | 0.96 | 0.95 | 0.98 |
| D: strokes, watershed | 0.87 | 0.96 | 0.95 | 0.95 |
| A mask painted carelessly, about 6 px off | 0.79 | 0.91 | 0.94 | 0.96 |
| The same, then A | 0.85 | 0.96 | 0.96 | 0.97 |
| E: MobileSAM, one click | **0.06** | 0.97 | 0.98 | 0.98 |
| E: MobileSAM, box | 0.95 | **0.77** | 0.97 | 0.98 |
| F: EfficientSAM, box | 0.94 | **0.00** | 0.97 | 0.98 |
| G: ISNet, selection box, no other hint | 0.89 | 0.95 | 0.97 | 0.98 |
| H: BiRefNet lite, selection box | 0.89 | 0.97 | 0.85 | 0.99 |

- **The wand got every advantage.** A program that knew the right answer tried 3,060 clicks per photo (90 positions, 17 tolerances up to the slider's 255, two algorithms) and kept the best. A person would do worse.
- **The leaf, 8 megapixels**, a red leaf in front of blurred red ones: grab cut and the wand both keep a piece of a blurred leaf. MobileSAM gets it right from one click and from the box. ISNet gets it nearly right. I judged this one by eye.

**What the failures look like**
- Grab cut on the player keeps the grass and the ball, and loses the hair. It goes by colour alone, and the box reached almost to the bottom of the photo, so little grass was left outside it.
- Correcting that with six short background strokes and four object strokes, then snapping, did not help. The brush only repairs what it covers. With a hard photo you need D or E, or patience.
- MobileSAM with one click on the player finds the print on his shirt. A click can mean the shirt, the print or the man; the box says which.
- MobileSAM with the box around the butterfly lets in a part of the leaf behind it. The box was nearly as large as the photo.
- Antennae and stems get lost with most methods. ISNet keeps the antennae.

Pictures: three sheets on a private page; you have the link. They are not in the repository because the photos belong to others.

## 3. Stage 1: OpenCV, with the DLL you ship

`opencv_world4140.dll` holds the modules core, imgproc and photo. Its export table contains `grabCut`, `watershed`, `distanceTransform`, `connectedComponentsWithStats`, `findContours`, `approxPolyDP` and `IntelligentScissorsMB`.

### A. «Snap mask to edges»
- Works on any painted mask: from the brush, the wand, or a gradient or shape after «Rasterize».
- One slider, the reach. For a mask about 6 px off, 10 px was best. 16 px was worse on three of the four photos.
- Memory: 71 MB at 6 MP, 284 MB at 24 MP.
- Grab cut instead of watershed did better on the player (0.88 against 0.85) and the same elsewhere, but it was over ten times slower on the small photos.

### B. «Isolate object in selection»
- **At full size grab cut is unusable**: 12.6 s for one pass of five and 1.2 GB at 6 MP. On a copy reduced to 0.25 MP, followed by A at full size, it takes under a second, and the match changed by 0.01 at most. Memory with a soft border: 142 MB at 6 MP, 407 MB at 24 MP.
- **It must see surroundings.** The mask covers exactly the selection box, so the function has to read a margin of the image around it. When the box covers the entire image, OpenCV throws an exception.
- **It is moody on hard photos.** With more or less surroundings, or another random start, the player went from 0.53 to 0.79 and the orange from 0.88 to 0.95. The random start can be fixed with `cv::setRNGSeed()`, so that two presses give the same result.

### C. «Remove specks and holes»
- Drops white islands and fills black holes below a chosen size. The cheapest of the three, and it helps the wand most: the butterfly went from 0.75 to 0.89.
- Growing or shrinking the mask by some pixels is nearly free with the same code.
- Memory: 32 MB at 6 MP, 118 MB at 24 MP.

### D. Strokes
- Good on all four photos, with no AI. But a mask only knows «visible» and «hidden», and strokes need «undecided» as well. That means a second bitmap, its own undo, its own display and new brush colours.

### Soft borders
- The usual method, a guided filter (a blur of the mask that follows the edges of the image), works, but only within about 3 px of the border. Applied more widely, it made dark hair in front of a dark background transparent. Over the whole image it also took 4 s and 2.7 GB at 24 MP. The version limited to the border strip is not written yet.

### What stage 1 entails in the code
- **DLL:** three new exports in `lib/open-cv-func.h`, where the other OpenCV functions are. My test versions are about 60 lines; with checks, error handling and the limited soft border I expect 150 to 200. Every call needs `try`/`catch`, as in `openCVresizeBitmap()`. The image is handed over with three channels, so transparency is ignored.
- **Script:** `ActAlphaMaskWandNow()` already does what the buttons need. It picks the bitmap or the transformed object, finds the area with `getAlphaMaskImageBox()`, applies viewport effects on a copy, scales to the mask's size, and hands over to `replaceUserPaintedAlpha()` for the undo step. Those parts become a shared function, not a second copy.
- **Controls:** in `uiADDalphaMaskTabs()`, so all seven panels get them.
- **Files:** the script, `open-cv-func.h` and `general-code-overview.txt`. No new branch.
- **Grey levels:** A, B and C as tested write pure black or white, apart from a soft border. A mask with half-opaque areas (soft brush, «Dynamic opacity», two clicks at 50 %) would lose them. See question 5.

## 4. Stage 2: AI models

### Why they are better at finding the object
They were trained on many objects; OpenCV only sees colours and edges. [A 2025 comparison](https://arxiv.org/pdf/2506.14686) (table 7, read directly) counts the clicks needed for a match of 0.85 on the GrabCut photo set: 7.98 for classic graph cuts, 11.36 for the random walker, 1.2 to 1.6 for recent networks.

### Which model

| Model | Input | File size | Licence | Verdict |
|---|---|---|---|---|
| [MobileSAM](https://github.com/ChaoningZhang/MobileSAM) | click or box | [27 MB](https://huggingface.co/Acly/MobileSAM-GGUF) or [28 + 17 MB](https://huggingface.co/Acly/MobileSAM), by engine | Apache 2.0 | **best fit**; tested |
| [EfficientSAM](https://huggingface.co/opencv/image_segmentation_efficientsam) | click or box | 48 MB, or 21 MB compressed | Apache 2.0 | tested; reads the image again at every click |
| [SAM 2.1 tiny](https://github.com/facebookresearch/sam2) | click or box | [134 + 21 MB, or 67 + 11 MB](https://huggingface.co/onnx-community/sam2.1-hiera-tiny-ONNX) | Apache 2.0 | newer than MobileSAM; not tested |
| [EdgeSAM](https://github.com/chongzhou96/EdgeSAM) | click or box | not looked up | non-commercial | avoid |
| [SAM 3](https://huggingface.co/facebook/sam3) | also words | 3.4 GB | Meta's own | too large |
| [ISNet](https://github.com/xuebinqin/DIS) | none | [176 MB, or 88 MB](https://huggingface.co/onnx-community/ISNet-ONNX) | code Apache 2.0; the converted file I tested is labelled AGPL 3.0 | tested; sort out the licence first |
| [BiRefNet lite](https://github.com/ZhengPeng7/BiRefNet) | none | [224 MB, or 115 MB](https://huggingface.co/onnx-community/BiRefNet_lite-ONNX), [89 MB](https://huggingface.co/Acly/BiRefNet-GGUF) | MIT | tested: 9 to 21 s and 11 GB of memory here; only with a graphics card |
| [MODNet](https://github.com/ZHKKKe/MODNet) | none | [26 MB](https://huggingface.co/Xenova/modnet) | Apache 2.0 | portraits only; not tested |
| [RMBG 2.0](https://huggingface.co/briaai/RMBG-2.0) | none | 1 GB, smaller versions exist | non-commercial, according to search summaries | avoid |

Models without input decide by themselves what the main object is. They suit a «Remove background» command more than a mask tool.

### Which engine

| Engine | Size | How `qpvmain.dll` or the script reaches it | Windows 7 | Notes |
|---|---|---|---|---|
| [vision.cpp](https://github.com/Acly/vision.cpp) 0.3.0 | 2.2 MB in four DLLs; 49 MB more for graphics cards | C++20 interface, while `qpvmain.dll` is C++17. A small wrapper DLL with plain C functions is needed | the published build no, your own build probably | MIT. Runs MobileSAM and BiRefNet. Used by [Krita's selection plugin](https://github.com/Acly/krita-ai-tools). Small project: 66 stars, last change in April 2026 |
| [ONNX Runtime](https://github.com/microsoft/onnxruntime) 1.32 | 21 MB | plain C interface | **no** | MIT, Microsoft. Runs nearly every model. [Its page](https://onnxruntime.ai/docs/get-started/with-windows.html) lists Windows 8.1 and later |
| OpenCV's own `dnn` module | not measured | already linked | as today, if built as today | Needs `dnn` added to `BUILD_LIST` in your build script. OpenCV's own collection offers [EfficientSAM](https://huggingface.co/opencv/image_segmentation_efficientsam) for it; its demo asks for version 4.10 or later |
| [ncnn](https://github.com/Tencent/ncnn) | 14 MB | C++ and C | not settled | BSD. Its own model format; I found no ready MobileSAM |
| [Windows' own AI functions](https://learn.microsoft.com/en-us/windows/ai/apis/image-object-extractor) | none | WinRT | no | **Ruled out**: the app must be an MSIX package, and only Copilot+ PCs have them |

How I checked Windows 7: I listed the Windows functions that each published DLL needs.
- `onnxruntime.dll` needs `CreateFile2` and `GetSystemTimePreciseAsFileTime`. Microsoft documents both as Windows 8 and later, so Windows 7 refuses to load it.
- vision.cpp needs `SetThreadInformation`, also Windows 8. Its source leaves that call out when it is built for Windows 7, as you already build OpenCV.
- The published vision.cpp also contains AVX2 instructions. Processors without them (before about 2013) probably need another build.

### Speed of MobileSAM
- Here, with ONNX Runtime on an i7-7700T: 0.54 to 0.57 s to read the image once, then 34 to 94 ms per click or box. The image is always reduced to 1024 px, so 24 MP costs about the same.
- vision.cpp's authors publish 0.67 s for reading and one mask, on a Ryzen 5 5600X; ONNX Runtime took 0.81 s there.
- Memory: about 550 MB for the whole test program.

### Its border needs stage 1
The mask comes from a grid of 256 x 256. On the 8 MP leaf the teeth of the edge were rounded off, and A brought them back in 0.13 s. On the four small photos snapping gained nothing: the player went from 0.95 to 0.94, the others stayed.

### What a «Smart wand» entails
- A fourth brush type in `BrushToolType`, next to «Magic wand», with the same «Add / Subtract / Replace» list.
- A wrapper DLL with four functions: load the model, read the image, mask from a point or a box, free.
- The image is read once per picture and kept until the picture, its effects or the selection change. That needs a key like the ones the previews use.
- vision.cpp's ready functions take one point or one box, not «here, but not there». Excluding clicks need its lower-level functions or ONNX Runtime.
- A download on first use, or an optional file in the ZIP. Your DLLs are 74 MB together today; this adds about 30 MB.
- When the files are missing or cannot be loaded, the option is greyed out.

## 5. Looked at and dropped
- **`cv::floodFill()`**: its one extra is comparing with the neighbouring pixel, not with the clicked one. The best of 168 single clicks per photo gave 0.17, 0.36, 0.34 and 0.78; the wand's best were 0.34, 0.69, 0.64 and 0.88.
- **`IntelligentScissorsMB`**, a path that follows edges like a magnetic lasso: it belongs to the vector editor. After each click it needs 0.3 s at 1 MP but 9.6 s at 24 MP, so only the visible part could be used.
- **Mask to custom shape**, by `findContours()` and `approxPolyDP()`: about 2 ms, 92 to 171 points at a tolerance of 2 px, sharing 97 to 99 % of the area. Not a way to isolate, but a cheap extra: the outline becomes editable in the vector editor.
- **OpenCV's extra modules** (`ximgproc`, [`alphamat`](https://docs.opencv.org/4.x/dd/d0e/tutorial_alphamat.html)): a rebuild of OpenCV. The first adds a guided filter, which took me 25 lines without it. The second computes hair from a mask with an «undecided» zone; its page says nothing about speed or memory.
- **What GIMP does**: its [foreground selection](https://docs.gimp.org/3.0/en/gimp-tool-foreground-select.html) uses such hair methods. Its manual says that the tool needs a lot of memory, is known to crash or slow down with larger images, and that the better of its two methods was removed on Windows because of crashes. I would not follow that road.

## 6. Corrections to the first version
- **The wand was undervalued.** I had stopped at tolerance 140; the slider goes to 255. Three best clicks now give 0.52, 0.75, 0.82 and 0.95, not 0.36, 0.71, 0.82 and 0.93. It still comes behind the OpenCV methods.
- **«Isolate, brush, snap» was overrated.** I had given figures measured with strokes. The real sequence leaves the player at 0.64, not 0.86.

## 7. Not checked
- Nothing ran in QPV or on Windows. The tests are separate Linux programs, and your Windows build of OpenCV comes from another compiler. Take the times as orders of magnitude.
- vision.cpp was not run; its figures come from its own page. MobileSAM was run through ONNX Runtime, and EfficientSAM too, not through OpenCV.
- Four small photos and one large one are few. My outlines are 1 to 2 px exact, so differences of 0.01 mean nothing.
- The strokes and careless masks were made from my outlines, so they are better placed than some users would manage.
- The tests used masks of the image's size. QPV's painted masks have half of it by default.
- Very noisy photos, and images with transparency.

## 8. Decisions owed

1. **What to build first?** I suggest A, B and C together, as buttons.
2. **Where do the buttons go?** a) On the painting tab, visible with every brush type. b) As entries in the brush type list. c) Only in the menu. I suggest a: they act on the whole mask, not at a click.
3. **«Isolate» on an existing mask:** replace it, or follow the «Add / Subtract / Replace» list? I suggest the list, so that two objects can be isolated one after the other.
4. **The selection is the entire image:** a message that a smaller selection is needed, or a thin frame counted as background? I suggest the message; the frame is wrong whenever the object touches the edge.
5. **Half-opaque areas of a mask:** a) become black or white, with a soft border as an option; b) are kept outside the strip that A works on. I suggest b for A and C, and a for B, which makes a new mask.
6. **AI at all?** If yes: must it work on Windows 7? With Windows 7 I suggest vision.cpp, built by you; without it, ONNX Runtime is the safer project.

Test kit: `.claude/scratch/opencv-mask-2026-12-29/` on the Linux machine, with a `README.md`.
