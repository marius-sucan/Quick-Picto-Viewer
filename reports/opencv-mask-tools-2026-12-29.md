# Isolating objects with the alpha mask: the options compared

2026-12-29. Tests and online research; no application code was changed. This replaces the first version of the same day, which covered OpenCV only and had wrong figures for the wand (see «Corrections»).

**Asked:** does OpenCV offer something better suited than the magic wand, or something that refines the mask to match the visual elements the user wants to isolate? Then: research the options online, compare them, and say what each would entail.

## In short

- **The wand is right for areas of one colour, and wrong for whole objects.** It compares colours with the clicked pixel and knows nothing about edges.
- **OpenCV can do better with what you already ship.** Two of its functions isolate an object from the selection box and snap a rough mask to the edges in the image. Only `qpvmain.dll` needs a rebuild.
- **Small AI models are better at finding whole objects.** With a box around the object, two such models, SAM 2.1 tiny and MobileSAM, reached 0.92 to 0.96 on average, OpenCV 0.88. The gap is largest on the hardest photo: 0.95 against 0.65. They also got a leaf among other leaves right, where OpenCV failed.
- **My suggestion:**
  1. First OpenCV's «Snap mask to edges» and «Remove specks and holes». The first repairs a mask that is roughly right but some pixels off, typically a painted one. The second cleans up after the wand, and after SAM 2.1 as well.
  2. Then a «Smart wand» with one of these two models through ONNX Runtime, as an optional download of 66 to 176 MB. Which of the two is a close call (question 4).
  3. «Isolate object in selection» with OpenCV only if you do not want AI. The smart wand does the same job, and does it better on hard photos.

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

| Option | What the user does | Average match | Time | What you must add |
|---|---|---|---|---|
| Today's wand, 3 best clicks | clicks, sets the tolerance | 0.76 | 0.04 s a click | nothing |
| **A. Snap to edges** (OpenCV) | paints roughly, presses a button | 0.94, from 0.90 | 0.1 s at 6 MP, 0.5 s at 24 MP | code in `qpvmain.dll` |
| B. Isolate the selection (OpenCV) | selects the object | 0.88 | 0.5 s at 6 MP, 0.9 s at 24 MP | code in `qpvmain.dll` |
| **C. Remove specks and holes** (OpenCV) | presses a button after the wand | 0.82, from 0.76 | 0.07 s at 6 MP, 0.25 s at 24 MP | code in `qpvmain.dll` |
| D. Strokes (OpenCV) | paints a few lines | 0.93 to 0.94 | under 0.5 s | A or B, and a new kind of mask layer |
| **E1. SAM 2.1 tiny** (AI) | a box, or a click | 0.96 box; click 0.51, or 0.95 after choosing among three masks | 1.5 s for the image, then 0.04 s a click | an engine of 21 MB, a model of 62 to 155 MB |
| E2. MobileSAM (AI) | the same | 0.92 box; click 0.75, or 0.94 after choosing | 0.55 s for the image, then 0.04 s a click | an engine of 2 to 21 MB, a model of 27 to 45 MB |
| F. EfficientSAM through OpenCV (AI) | a box | 0.96 on three photos, failed on the fourth | 1.1 s each time | OpenCV rebuilt, a model of 48 MB |
| G. ISNet (AI) | nothing, or selects the object | 0.95 with the box | 1.6 s | an engine of 21 MB, a model of 88 to 176 MB |
| H. BiRefNet lite (AI) | the same | 0.92 with the box | 9 to 21 s here | an engine, a model of 89 to 224 MB |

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
| E2: MobileSAM, one click | **0.06** | 0.97 | 0.98 | 0.98 |
| E2: MobileSAM, box | 0.95 | **0.77** | 0.97 | 0.98 |
| E2: MobileSAM, one click, best of its four masks | 0.83 | 0.97 | 0.98 | 0.98 |
| E1: SAM 2.1 tiny, one click | **0.01** | 0.97 | **0.08** | 0.99 |
| E1: SAM 2.1 tiny, one click, best of its three masks | 0.88 | 0.97 | 0.96 | 0.99 |
| E1: SAM 2.1 tiny, box | 0.95 | 0.92 | 0.98 | 0.99 |
| E1: SAM 2.1 tiny, box, then C | 0.96 | 0.96 | 0.98 | 0.99 |
| E1: SAM 2.1 tiny, box, then A | 0.94 | 0.95 | 0.98 | 0.98 |
| E1: SAM 2.1 tiny, 62 MB version, box | 0.95 | 0.83 | 0.98 | 0.99 |
| E1: the same, then C | 0.96 | 0.89 | 0.98 | 0.99 |
| E1: SAM 2.1 tiny, box and 12 clicks | 0.94 | 0.96 | 0.97 | 0.98 |
| F: EfficientSAM, box | 0.94 | **0.00** | 0.97 | 0.98 |
| G: ISNet, selection box, no other hint | 0.89 | 0.95 | 0.97 | 0.98 |
| H: BiRefNet lite, selection box | 0.89 | 0.97 | 0.85 | 0.99 |

- **The wand got every advantage.** A program that knew the right answer tried 3,060 clicks per photo (90 positions, 17 tolerances up to the slider's 255, two algorithms) and kept the best. A person would do worse.
- **The leaf, 8 megapixels**, a red leaf in front of blurred red ones: grab cut and the wand both keep a piece of a blurred leaf. MobileSAM and SAM 2.1 get it right from one click and from the box. ISNet gets it nearly right. I judged this one by eye.

**What the failures look like**
- Grab cut on the player keeps the grass and the ball, and loses the hair. It goes by colour alone, and the box reached almost to the bottom of the photo, so little grass was left outside it.
- Correcting that with six short background strokes and four object strokes, then snapping, did not help. The brush only repairs what it covers. With a hard photo you need D or E, or patience.
- **One click is ambiguous.** On the player both SAM models find the print on his shirt; on the orange SAM 2.1 finds one segment. A click can mean the print, the shirt or the man. The models do offer the right object as another candidate, so the tool must let the user step through them, or draw a box.
- The box around the butterfly was nearly as large as the photo. MobileSAM lets in a part of the leaf behind it; SAM 2.1 leaves small holes and specks, and C removes most of them (0.92 to 0.96). C does nothing for MobileSAM's error, which is one large piece. EfficientSAM picks the wrong one of its three candidates; the best of them scores 0.81. I prepared the image in two ways and it failed with both.
- Antennae and stems get lost with most methods. ISNet keeps the antennae, SAM 2.1 the stem of the apple.

Pictures: four sheets on a private page; you have the link. They are not in the repository because the photos belong to others.

## 3. OpenCV, with the DLL you ship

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

### What A, B and C entail in the code
- **DLL:** one new export for each of the three, in `lib/open-cv-func.h`, where the other OpenCV functions are. My test versions are about 60 lines; with checks, error handling and the limited soft border I expect 150 to 200. Every call needs `try`/`catch`, as in `openCVresizeBitmap()`. The image is handed over with three channels, so transparency is ignored.
- **Script:** `ActAlphaMaskWandNow()` already does what the buttons need. It picks the bitmap or the transformed object, finds the area with `getAlphaMaskImageBox()`, applies viewport effects on a copy, scales to the mask's size, and hands over to `replaceUserPaintedAlpha()` for the undo step. Those parts become a shared function, not a second copy.
- **Controls:** in `uiADDalphaMaskTabs()`, so all seven panels get them.
- **Files:** the script, `open-cv-func.h` and `general-code-overview.txt`. No new branch.
- **Grey levels:** A, B and C as tested write pure black or white, apart from a soft border. A mask with half-opaque areas (soft brush, «Dynamic opacity», two clicks at 50 %) would lose them. See question 3.

## 4. AI models

### Why they are better at finding the object
They were trained on many objects; OpenCV only sees colours and edges. [A 2025 comparison](https://arxiv.org/pdf/2506.14686) (table 7, read directly) counts the clicks needed for a match of 0.85 on the GrabCut photo set: 7.98 for classic graph cuts, 11.36 for the random walker, 1.2 to 1.6 for recent networks.

### Which model

| Model | Input | File size | Licence | Verdict |
|---|---|---|---|---|
| [SAM 2.1 tiny](https://github.com/facebookresearch/sam2) | clicks, box | [155 MB, or 62 MB compressed](https://huggingface.co/onnx-community/sam2.1-hiera-tiny-ONNX) | Apache 2.0 | best average, by one photo; tested |
| [MobileSAM](https://github.com/ChaoningZhang/MobileSAM) | clicks, box | [45 MB](https://huggingface.co/Acly/MobileSAM), or [27 MB](https://huggingface.co/Acly/MobileSAM-GGUF) for vision.cpp | Apache 2.0 | smallest and quickest; tested |
| [EfficientSAM](https://huggingface.co/opencv/image_segmentation_efficientsam) | clicks, box | 48 MB, or 21 MB compressed | Apache 2.0 | tested; reads the image again at every click |
| [SAM 3](https://huggingface.co/facebook/sam3) | also words | 3.4 GB | Meta's own | too large to ship; wants a strong graphics card |
| [EdgeSAM](https://github.com/chongzhou96/EdgeSAM) | clicks, box | not looked up | non-commercial | the licence is the problem |
| [ISNet](https://github.com/xuebinqin/DIS) | none | [176 MB, or 88 MB](https://huggingface.co/onnx-community/ISNet-ONNX) | code Apache 2.0; the converted file I tested is labelled AGPL 3.0 | tested; good for «Remove background»; sort out the licence first |
| [BiRefNet lite](https://github.com/ZhengPeng7/BiRefNet) | none | [224 MB, or 115 MB](https://huggingface.co/onnx-community/BiRefNet_lite-ONNX), [89 MB](https://huggingface.co/Acly/BiRefNet-GGUF) | MIT | tested: 9 to 21 s and 11 GB of memory here; only with a graphics card |
| [MODNet](https://github.com/ZHKKKe/MODNet) | none | [26 MB](https://huggingface.co/Xenova/modnet) | Apache 2.0 | portraits only; not tested |
| [RMBG 2.0](https://huggingface.co/briaai/RMBG-2.0) | none | 1 GB, smaller versions exist | non-commercial, according to search summaries | the licence is the problem |

Models without input decide by themselves what the main object is. They suit a «Remove background» command more than a mask tool.

**SAM 2.1 in smaller files:** the 62 MB version had the same box results except on the butterfly (0.83 instead of 0.92), which makes its average 0.94. With C afterwards it reaches 0.95. Where nothing else is said, the tables show the 155 MB version. A 33 MB version fell to 0.68 there and was slower.

**SAM 2.1 or MobileSAM?** With a box they are equal on three of the four photos; the difference in the averages comes from the butterfly alone. SAM 2.1 also followed the teeth of the leaf and kept the apple's stem. MobileSAM reads the image in under half the time and needs a third of the memory. Four photos cannot settle this.

### Which engine

| Engine | Size | How QPV reaches it | For | Against |
|---|---|---|---|---|
| **[ONNX Runtime](https://github.com/microsoft/onnxruntime)** 1.32 | 21 MB | plain C interface, straight from `qpvmain.dll` | MIT, Microsoft, very active. Ran every model tested here | the largest DLL for the processor |
| The same with [DirectML](https://onnxruntime.ai/docs/execution-providers/DirectML-ExecutionProvider.html) | 17 + 19 MB | the same | uses any graphics card with DirectX 12 | its latest package is 1.24.4, not 1.32. Microsoft only maintains it now; new work goes into Windows ML |
| [Windows ML](https://learn.microsoft.com/en-us/windows/ai/new-windows-ml/overview) | small when shared | the same functions, through the Windows App SDK | Windows keeps the engine up to date; graphics cards and AI chips | brings in the Windows App SDK, which QPV does not use; I did not check how an AHK program loads it |
| The engine built into Windows 10 and 11 | none | WinRT, as for text recognition | nothing to download but the model | [reads model formats up to 12](https://learn.microsoft.com/en-us/windows/ai/windows-ml/onnx-versions); the tested models use 15 to 18 and would need converting |
| [vision.cpp](https://github.com/Acly/vision.cpp) 0.3.0 | 2.2 MB in four DLLs; 49 MB more for graphics cards | C++20, while `qpvmain.dll` is C++17: needs a small wrapper DLL | MIT, smallest; does the scaling and preparing itself; used by [Krita's selection plugin](https://github.com/Acly/krita-ai-tools) | 66 stars, last change in April 2026; MobileSAM, not SAM 2.1; one click or one box at a time |
| OpenCV's own `dnn` module | not measured | already linked | no second engine | `dnn` must be added to `BUILD_LIST`; its [ready example](https://huggingface.co/opencv/image_segmentation_efficientsam) is EfficientSAM, which reads the image again at every click. I did not check whether it runs the other models |
| [ncnn](https://github.com/Tencent/ncnn) | 14 MB | C++ and C | BSD, active | its own model format; I found no ready SAM model |
| [Windows' object extractor](https://learn.microsoft.com/en-us/windows/ai/apis/image-object-extractor) | none | WinRT | the model comes with Windows | the app must be an MSIX package, which QPV is not |

**Which Windows each one needs**, for information; I did not rank by it:
- ONNX Runtime 1.32 calls functions that arrived with Windows 8; its page lists 8.1 and later. DirectML arrived with Windows 10 version 1903.
- vision.cpp as published needs Windows 8. Its source leaves that call out when built for Windows 7.
- If the engine is loaded only when the tool is used, QPV itself starts everywhere as today, and the tool is greyed out where the engine cannot load. The text recognition panel is a precedent: it needs Windows 10.

### Speed and memory
Measured with ONNX Runtime on an i7-7700T, processor only. The image is always reduced to 1024 px, so 24 MP costs about the same.

| | Reading the image, once | Each click or box | Memory of the test program |
|---|---|---|---|
| MobileSAM | 0.55 s | 0.03 to 0.09 s | 0.55 GB |
| SAM 2.1 tiny, 62 MB | 1.4 s | 0.03 to 0.04 s | 1.7 GB |
| SAM 2.1 tiny, 155 MB | 1.5 s | 0.03 to 0.04 s | 1.9 GB |

Graphics cards were not tested. vision.cpp's authors report 19 ms instead of 669 ms for MobileSAM on an RTX 4070.

### The border
- **MobileSAM** rounded off the teeth of the 8 MP leaf; A brought them back in 0.13 s.
- **SAM 2.1** followed the teeth by itself. Snapping it added dark slivers next to the leaf, so A should stay a separate button and not run by itself.
- On the small photos snapping gained nothing for MobileSAM: the player went from 0.95 to 0.94.

### What a «Smart wand» entails
- **A fourth brush type** in `BrushToolType`, next to «Magic wand», with the same «Add / Subtract / Replace» list.
- **Input:** a click, or a dragged box. A key or button steps through the candidates of the last click («print, shirt, man»). Later, extra clicks for «this too» and «not this»; both models accept them.
- **DLL:** four functions: load the model, read the image, masks from clicks or a box, free. With ONNX Runtime they fit into `qpvmain.dll`, in a new header; I guess 250 to 350 lines, because scaling, colour preparation and choosing the candidate are ours to write.
- **The image is read once** and kept until the picture, its effects or the selection change. That needs a key like the ones the previews use. The first click waits 0.5 to 1.5 s, so reading belongs in a background thread when the tool is chosen.
- **Loading:** `qpvmain.dll` must not be linked to `onnxruntime.dll` in the normal way, or QPV's own DLL would fail to load wherever the file is missing. It has to use `LoadLibrary()` and the one entry point `OrtGetApiBase()`, when the tool is first used.
- **Download:** on first use, or an optional file on the release page. Your DLLs are 74 MB together today. The engine and the model add 66 MB (MobileSAM), 83 MB or 176 MB (SAM 2.1).
- **Files changed:** at least six with the new header and the project files, so by your rule this work gets its own branch.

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
- All models were run through ONNX Runtime. vision.cpp, DirectML, Windows ML and OpenCV's `dnn` were not run; what I say about them comes from their own pages and files.
- Four small photos and one large one are few. My outlines are 1 to 2 px exact, so differences of 0.01 mean nothing.
- The strokes and careless masks were made from my outlines, so they are better placed than some users would manage.
- The tests used masks of the image's size. QPV's painted masks have half of it by default.
- Very noisy photos, and images with transparency.

## 8. Decisions owed

1. **What to build first?** a) A and C, then the smart wand. b) A, B and C, no AI. c) The smart wand first. I suggest a.
2. **Where do the buttons go?** a) On the painting tab, visible with every brush type. b) As entries in the brush type list. c) Only in the menu. I suggest a: they act on the whole mask, not at a click.
3. **Half-opaque areas of a mask:** a) become black or white, with a soft border as an option; b) are kept outside the strip that A works on. I suggest b.
4. **Smart wand: which model?** I lean towards SAM 2.1 at 62 MB, because its mistakes are small and C repairs most of them. It is a close call; the best test would be a handful of your own photos.

   | | Average with a box | the same, then C | Reading the image | Memory |
   |---|---|---|---|---|
   | SAM 2.1 tiny, 155 MB | 0.96 | 0.97 | 1.5 s | 1.9 GB |
   | SAM 2.1 tiny, 62 MB | 0.94 | 0.95 | 1.4 s | 1.7 GB |
   | MobileSAM, 45 MB | 0.92 | 0.92 | 0.55 s | 0.55 GB |

5. **Smart wand: which engine?** ONNX Runtime for the processor, or the DirectML version, which also uses graphics cards? I suggest the first. DirectML was not tested, and compressed models may gain little from it.
6. **Smart wand: how do the files arrive?** QPV downloads them at first use after asking, or the user takes an optional ZIP from the release page?

If you choose B after all, two more questions follow: whether it obeys the «Add / Subtract / Replace» list, and what happens when the selection covers the entire image.

Test kit: `.claude/scratch/opencv-mask-2026-12-29/` on the Linux machine, with a `README.md`.
