# Isolating objects with the alpha mask: the options compared

2026-12-29, extended on 2026-12-30 with tests of OpenCV's `dnn` and `ximgproc` modules (sections 5 and 6) and with 60 more photos. The same day the first step was built and measured on 500 photos (section 11).

**Asked:** does OpenCV offer something better suited than the magic wand, or something that refines the mask to match the visual elements the user wants to isolate? Then: research the options online, compare them, and say what each would entail. Then: investigate and test `dnn`, and `ximgproc` with its guided filters and superpixels.

## In short

- **The wand is right for areas of one colour, and wrong for whole objects.** It compares colours with the clicked pixel and knows nothing about edges.
- **OpenCV can do better with what you already ship.** Two of its functions isolate an object from the selection box and snap a rough mask to the edges in the image. Only `qpvmain.dll` needs a rebuild.
- **Small AI models are better at finding whole objects.** With a box around the object, two such models, SAM 2.1 tiny and MobileSAM, reached 0.92 to 0.96 on average, OpenCV 0.88. The gap is largest on the hardest photo: 0.95 against 0.65. They also got a leaf among other leaves right, where OpenCV failed.
- **`dnn`, OpenCV's own AI engine, works in your present version, 4.14.** It gives the same masks as ONNX Runtime and makes `opencv_world4140.dll` 9 MB larger, with no second DLL. It is two to five times slower at reading the picture. Details in section 5.
- **`ximgproc` is not needed for the mask.** Its guided filter snaps no better than what you already ship, and its soft borders are only a little better than a 1 px blur. The one thing worth having is a brush that fills superpixels: about 40 % fewer dabs. Details in section 6.
- **My suggestion:**
  1. ✅ First OpenCV's «Snap mask to edges» and «Remove specks and holes» (built, section 11). The first repairs a mask that is roughly right but some pixels off, typically a painted one. The second cleans up after the wand.
  2. Then a «Smart wand» with SAM 2.1 tiny or MobileSAM. ONNX Runtime is the faster engine, `dnn` the simpler one to ship (question 5).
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
| dab | one touch of the brush |
| superpixels | small pieces of an image that follow its edges; each piece has about one colour |
| guided filter | a blur of the mask that follows the edges of the image |
| match | the area shared by the mask and the true outline, divided by the area of both together; 1.00 is perfect |

## 1. The options at a glance

| Option | What the user does | Average match | Time | What you must add |
|---|---|---|---|---|
| Today's wand, 3 best clicks | clicks, sets the tolerance | 0.76 | 0.04 s a click | nothing |
| **A. Snap to edges** (OpenCV) | paints roughly, presses a button | 0.94, from 0.88 to 0.90 | 0.1 s at 6 MP, 0.5 s at 24 MP | code in `qpvmain.dll` |
| B. Isolate the selection (OpenCV) | selects the object | 0.88 | 0.5 s at 6 MP, 0.9 s at 24 MP | code in `qpvmain.dll` |
| **C. Remove specks and holes** (OpenCV) | presses a button after the wand | 0.82, from 0.76 | 0.07 s at 6 MP, 0.25 s at 24 MP | code in `qpvmain.dll` |
| D. Strokes (OpenCV) | paints a few lines | 0.93 to 0.94 | under 0.5 s | A or B, and a new kind of mask layer |
| **E1. SAM 2.1 tiny** (AI) | a box, or a click | 0.96 box; click 0.51, or 0.95 after choosing among three masks | 1.5 s for the image, then 0.04 s a click; with `dnn` 4 s, then 0.1 s | an engine of 21 MB and a model of 62 to 155 MB; with `dnn` 9 MB and a model of 80 MB or more |
| E2. MobileSAM (AI) | the same | 0.92 box; click 0.75, or 0.94 after choosing | 0.55 s for the image, then 0.04 s a click; with `dnn` 2.6 s, then 0.1 s | an engine of 2 to 21 MB (`dnn`: 9 MB), a model of 27 to 49 MB |
| F. EfficientSAM through OpenCV (AI) | a box | 0.96 on three photos, failed on the fourth | 3.4 s each time | OpenCV rebuilt, a model of 48 MB |
| G. ISNet (AI) | nothing, or selects the object | 0.95 with the box | 1.6 s | an engine of 21 MB, a model of 88 to 176 MB |
| H. BiRefNet lite (AI) | the same | 0.92 with the box | 9 to 21 s here | an engine, a model of 89 to 224 MB |
| **I. Superpixel brush** (`ximgproc`) | paints; each dab fills whole pieces | not comparable: 56 dabs instead of 89 to reach 0.90 | 0.03 s at 1 MP, 0.3 s at 8 MP, once per image | OpenCV rebuilt with a trimmed module, 2 MB |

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

### 60 more photos
Four photos are few, so I repeated the box methods on 60 photos of animals, people, plants, toys and furniture from [AIM-500](https://huggingface.co/datasets/nobg/AIM-500), a public test set with hand-made outlines and transparency. I used its preview version, 1024 px long, and took the first 60 with an opaque main object. The box is exact, taken from the outline.

| Method | Average match | Median | Photos below 0.80 |
|---|---|---|---|
| Grab cut from the box (B) | 0.84 | 0.91 | 20 |
| ISNet | 0.91 | 0.97 | 9 |
| MobileSAM | 0.94 | 0.98 | 5 |
| SAM 2.1 tiny, 62 MB | 0.95 | 0.98 | 4 |
| SAM 2.1 tiny, 78 MB (half precision) and 155 MB | 0.95 | 0.98 | 2 |

- This confirms the order: AI well ahead of grab cut, SAM 2.1 a little ahead of MobileSAM. The two differ in how often they fail, not on the usual photo.
- C changed nothing measurable here for the AI masks. Its gain on the butterfly was that photo's.

Pictures: five sheets on a private page; you have the link. They are not in the repository because the photos belong to others.

## 3. OpenCV, with the DLL you ship

`opencv_world4140.dll` holds the modules core, imgproc and photo. Its export table contains `grabCut`, `watershed`, `distanceTransform`, `connectedComponentsWithStats`, `findContours`, `approxPolyDP` and `IntelligentScissorsMB`.

### A. «Snap mask to edges»
- Works on any painted mask: from the brush, the wand, or a gradient or shape after «Rasterize».
- One setting, the reach. For a mask about 6 px off, 10 px was best. 16 px was worse on three of the four photos.
- Memory: 71 MB at 6 MP, 284 MB at 24 MP.
- **Grab cut in the same strip is better but slower.** On the 60 photos I made careless masks by the same recipe:

| Snapping by | Average match | Time at 1 MP | at 8 MP |
|---|---|---|---|
| nothing, the careless mask | 0.878 | | |
| watershed | 0.937 | 0.03 s | 0.14 s |
| watershed, then guided filter | 0.941 | | |
| grab cut in the strip | **0.957** | 0.3 s | 2.0 s |

  Both improved all 60. Memory for grab cut: 367 MB at 8 MP. See question 4.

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
- A guided filter must stay within about 3 px of the border. Applied more widely, it made dark hair in front of a dark background transparent.
- **Measured on the 60 photos**, whose true transparency is known: average error of the opacity near the border. The second column uses 56 photos; it leaves out those where SAM 2.1's mask matched below 0.90.

| Border | From a perfect hard mask | From SAM 2.1's mask |
|---|---|---|
| hard | 6.6 % | 11.0 % |
| plain blur of 1 px (`GaussianBlur()`, in the DLL you ship) | 4.2 % | 9.9 % |
| guided filter, radius 4 to 8, within 3 px | 3.9 % | 8.9 % |

- **Neither brings back single hairs.** They only soften the edge; the fifth picture sheet shows it on fur.
- So a plain 1 px blur of the border is the cheap first step, and the guided filter an improvement for later. It needs no `ximgproc`: my 25 lines give the same result (section 6).

### What A, B and C entail in the code
- **DLL:** one new export for each of the three, in `lib/open-cv-func.h`, where the other OpenCV functions are. My test versions are about 60 lines; with checks, error handling and the soft border I expect 150 to 200. Every call needs `try`/`catch`, as in `openCVresizeBitmap()`. The image is handed over with three channels, so transparency is ignored.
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
| [SAM 2.1 tiny](https://github.com/facebookresearch/sam2) | clicks, box | [155 MB, or 62 MB compressed](https://huggingface.co/onnx-community/sam2.1-hiera-tiny-ONNX) | Apache 2.0 | best average; tested |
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

**SAM 2.1 or MobileSAM?** On the usual photo they are equal; SAM 2.1 fails less often: 2 to 4 of the 60 photos against 5. It also followed the teeth of the leaf and kept the apple's stem. MobileSAM reads the image in under half the time and needs a third of the memory.

### Which engine

| Engine | Size | How QPV reaches it | For | Against |
|---|---|---|---|---|
| **[ONNX Runtime](https://github.com/microsoft/onnxruntime)** 1.32 | 21 MB | plain C interface, straight from `qpvmain.dll` | MIT, Microsoft, very active. Ran every model tested here | the largest DLL for the processor |
| The same with [DirectML](https://onnxruntime.ai/docs/execution-providers/DirectML-ExecutionProvider.html) | 17 + 19 MB | the same | uses any graphics card with DirectX 12 | its latest package is 1.24.4, not 1.32. Microsoft only maintains it now; new work goes into Windows ML |
| [Windows ML](https://learn.microsoft.com/en-us/windows/ai/new-windows-ml/overview) | small when shared | the same functions, through the Windows App SDK | Windows keeps the engine up to date; graphics cards and AI chips | brings in the Windows App SDK, which QPV does not use; I did not check how an AHK program loads it |
| The engine built into Windows 10 and 11 | none | WinRT, as for text recognition | nothing to download but the model | [reads model formats up to 12](https://learn.microsoft.com/en-us/windows/ai/windows-ml/onnx-versions); the tested models use 15 to 18 and would need converting |
| [vision.cpp](https://github.com/Acly/vision.cpp) 0.3.0 | 2.2 MB in four DLLs; 49 MB more for graphics cards | C++20, while `qpvmain.dll` is C++17: needs a small wrapper DLL | MIT, smallest; does the scaling and preparing itself; used by [Krita's selection plugin](https://github.com/Acly/krita-ai-tools) | 66 stars, last change in April 2026; MobileSAM, not SAM 2.1; one click or one box at a time |
| **OpenCV's own `dnn` module**, 4.14 | 9 MB more in `opencv_world4140.dll` | already linked | Apache 2.0; no second DLL, no loading by hand; same masks as ONNX Runtime | reads the picture 2 to 5 times slower; model files must be converted. See section 5 |
| The same in OpenCV 5.1 | the DLL grows from 46 to 72 MB | already linked, after an upgrade of OpenCV | reads the published model files; as fast as ONNX Runtime on Linux | an upgrade of everything that uses OpenCV; speed on Windows unproven. See section 5 |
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

## 5. OpenCV's `dnn` module, tested

`dnn` is OpenCV's engine for AI models. I built your 4.14.0 for Windows with it, using the options of your own build script, and ran it under Wine. I also tested OpenCV 5.1, released in November 2026, because its `dnn` was rewritten.

### Does it run the models?

| Model | 4.14, file as published | 4.14, file with fixed input sizes | 5.1, file as published |
|---|---|---|---|
| MobileSAM | does not load | **works** | **works** |
| SAM 2.1 tiny | does not load | **works**, also the 78 MB version | reader works; the full decoder fails, the 8-bit one works |
| EfficientSAM | works | | works |
| ISNet | works | | works |
| BiRefNet lite | does not load | not tried | loads in about 37 s; not run, for lack of memory |

- **The masks are the same.** I gave both engines identical input in 26 cases: the largest difference was 0.000. Your Windows build and the Linux build gave the same masks to the pixel.
- **«Fixed input sizes»** means that I rewrote the model file once, with a free tool (`onnxslim`), so that every size in it is a number. QPV would ship the converted files.
- **The number of clicks is part of the size.** A decoder made for two points handles a box or a single click. More clicks need one more file each, about 20 to 25 MB. Filling unused places with «no point» does not work: the box on the butterfly fell from 0.93 to 0.04, in both engines. OpenCV 5.1 and ONNX Runtime take any number.
- **Small photos must be enlarged with `INTER_LINEAR`.** With `INTER_AREA` the butterfly fell from 0.92 to 0.73.

### Speed and memory

Linux, i7-7700T, the best of several runs:

| | ONNX Runtime 1.32 | OpenCV 4.14 | OpenCV 5.1 |
|---|---|---|---|
| MobileSAM, reading the picture | 0.55 s | 2.6 s | 0.53 s |
| SAM 2.1 tiny, reading the picture | 1.5 to 2.1 s | 4.2 s | 1.6 s |
| One click or box | 0.04 to 0.05 s | 0.1 s | 0.1 s |
| EfficientSAM, per click | 1.2 s | 3.4 s | 1.2 s |
| ISNet | 1.0 s | 1.3 s | 1.4 s |
| Memory, MobileSAM | 0.6 GB | 0.9 GB | 0.4 GB |
| Memory, SAM 2.1 tiny | 1.3 GB | 2.7 GB | 1.9 GB |

The memory is that of the picture reader alone.

The Windows builds under Wine: 4.14 needs 2.7 s for MobileSAM and 6.5 s for SAM 2.1; 5.1 needs 1.8 to 2.2 s and 6.6 s. A click takes 0.15 to 0.4 s in both. The SAM 2.1 figure is the half-precision file for 4.14 and the full one for 5.1.

From one thread to the best setting, MobileSAM's reading time changes like this:

| | Linux | Windows build under Wine |
|---|---|---|
| 4.14 | 4.0 to 2.5 s | 3.6 to 2.8 s |
| 5.1 | 1.4 to 0.5 s | 2.0 to 1.8 s |

5.1 does not profit from several threads in the Windows build, and I did not find out whether Wine or the build is the reason. **So the speed of 5.1 on real Windows is open**; only your PC can tell.

### What it would entail

**With 4.14:**
- In your build script: add `dnn` to `BUILD_LIST` and set `WITH_PROTOBUF=ON`. The DLL grows from 45.6 to 54.2 MB. The first build with both changes went through.
- In `qpvmain.dll`: the same four functions as in section 4, but shorter. No loading by hand, no second interface; `cv::Mat` goes in and comes out.
- Model files: 49 MB for MobileSAM; 80 to 92 MB for SAM 2.1 in half precision. The 62 MB version does not load.
- `readNetFromONNX()` and `forward()` throw exceptions, so every call needs `try`/`catch`.
- It suits MobileSAM better than SAM 2.1: 2.6 s once per picture is bearable in a background thread; 4 to 6 s and close to 3 GB are not nice.

**With 5.1:**
- The DLL's source compiles against 5.1 with no new errors: the list of errors from my compiler, which is stricter than Visual Studio, is the same for both versions.
- But every blur, resize and tone mapping in QPV would then run on new code. All of it needs testing again.
- The DLL grows from 45.6 to 72.4 MB; the published model files work as they are, and any number of clicks.
- My view: a lot of testing for one tool, unless you want to move to OpenCV 5 anyway.

## 6. OpenCV's `ximgproc` module, tested

`ximgproc` belongs to OpenCV's extra modules. It holds filters that follow edges, and superpixels.

### Getting it into the DLL
- As published it pulls in five more modules, and the DLL grows from 45.6 to 54.4 MB.
- Without its two files for stereo images it needs only core and imgproc, and the DLL grows to 47.5 MB. That trimmed copy is yours to maintain at every OpenCV update: two source files, two headers and three lines.
- `dnn` and the trimmed `ximgproc` together: 56.1 MB.
- Licence: BSD and Apache 2.0.

### Guided filter and its relatives

**As a snap** (question: does it beat the watershed of A?). The settings were the best on the first four photos; the 60 photos are the test.

| Filter | Four photos | 60 photos |
|---|---|---|
| Watershed, for comparison | 0.936 | 0.937 |
| **Guided filter**, radius 20 | 0.931 | 0.936 |
| Fast global smoother | 0.939 | 0.911, and worse than before on 9 photos |
| Domain transform | 0.930 | not run |
| Weighted median | 0.928 | not run |
| Adaptive manifold | 0.926 | not run |
| Joint bilateral | 0.925 | not run |

The guided filter ties with the watershed. It is slower: 0.7 s against 0.14 s at 8 MP.

**As a soft border:** the best of all filters tested, by a small margin; see «Soft borders» in section 3.

**Against my own 25 lines:** the same result, with a largest difference of 0.004 in the opacity. OpenCV's is three times faster:

| Whole image, Windows build | 8 MP | 24 MP | Memory at 24 MP |
|---|---|---|---|
| My version | 2.2 s | 6.0 s | 3.4 GB |
| `ximgproc` | 0.7 s | 1.9 to 2.5 s | 2.5 GB |
| `ximgproc`, worked out at a quarter of the size | 0.2 s | 0.6 s | 1.2 GB |
| `ximgproc`, only the box around the object | 0.2 s | 0.5 s | 0.6 GB |

A border needs only its own strip, so my version is fast enough there. **The guided filter alone does not justify the module.**

### Superpixels

**Can they replace the snap or the strokes? No.**

| Use | Superpixels | What OpenCV already does |
|---|---|---|
| Careless mask, each piece decided by majority, 60 photos | 0.90, and worse than before on 10 photos | 0.94 (watershed) |
| Whole pieces under the strokes, four photos | 0.78 at best | 0.93 to 0.94 (D) |

**As a brush they help.** Each dab fills the pieces that it covers by more than half, so the paint stops at the edges. A program that knew the right answer placed the dabs, choosing among four brush sizes:

| Dabs needed for a match of 0.90 | Player | Butterfly | Orange | Apple | Together |
|---|---|---|---|---|---|
| Ordinary round brush | 44 | 12 | 12 | 21 | 89 |
| Superpixel brush, pieces of 16 px | 15 | 9 | 12 | 20 | **56** |

The gain is largest on the hardest photo. Pieces of 16 px cannot match better than 0.96, so the last details still need the ordinary brush. Larger pieces need fewer dabs but failed on the player.

**Which kind?** Time in the Windows build under Wine, for about 800 pieces at 1 and 8 MP:

| | 1 MP | 8 MP | Remarks |
|---|---|---|---|
| **ScanSegment** | 0.03 s | 0.33 s | the only one fast enough at full size; 0.8 s at 24 MP |
| SEEDS | 0.17 s | 1.1 s | |
| SLIC, one thread | 0.6 s | 8.7 s | the neatest pieces |
| SLIC, all threads | 13.8 s | 41 s | it starts a parallel loop for every single piece. Seen under Wine; on Linux the same call takes 0.4 s at 1 MP. If real Windows behaves like Wine, it needs `setNumThreads(1)` |
| LSC | 4.1 s | 47 s | |

### Faults found on the way
- `weightedMedianFilter()` corrupts memory when two calls run at the same time. It keeps its tables in shared static variables. One call at a time was fine.
- ScanSegment leaves a few pixels without a piece (35 on the player), and two runs on the same image do not give the same pieces: 17 to 36 % of the border pixels moved, even with one thread. A brush must fill those pixels and keep one result for the whole session. My dab counts come from one run.
- The fast bilateral solver refuses to run without the Eigen library. Not tested.

### What a superpixel brush would entail
- **OpenCV:** a rebuild with the trimmed module.
- **DLL:** two functions: cut the image into pieces and keep the map; fill the pieces under a dab. I guess 100 to 150 lines.
- **Memory:** the map takes 4 bytes per pixel of the mask. That is 24 MB for a 24 MP image, because painted masks have half its size in each direction.
- **Script:** a checkbox «Follow the edges» for the brush on the painting tab, and a slider for the size of the pieces. The map becomes stale with the picture, its effects and the selection, as with the smart wand.
- **My view:** worth it only if you decide against AI. A box with SAM needs one drag where this needs a dozen dabs, and «Snap mask to edges» repairs an ordinary brush's mask in one press.

## 7. Looked at and dropped
- **`cv::floodFill()`**: its one extra is comparing with the neighbouring pixel, not with the clicked one. The best of 168 single clicks per photo gave 0.17, 0.36, 0.34 and 0.78; the wand's best were 0.34, 0.69, 0.64 and 0.88.
- **`IntelligentScissorsMB`**, a path that follows edges like a magnetic lasso: it belongs to the vector editor. After each click it needs 0.3 s at 1 MP but 9.6 s at 24 MP, so only the visible part could be used.
- **Mask to custom shape**, by `findContours()` and `approxPolyDP()`: about 2 ms, 92 to 171 points at a tolerance of 2 px, sharing 97 to 99 % of the area. Not a way to isolate, but a cheap extra: the outline becomes editable in the vector editor.
- **[`alphamat`](https://docs.opencv.org/4.x/dd/d0e/tutorial_alphamat.html)**, another of OpenCV's extra modules: computes hair from a mask with an «undecided» zone. It needs the Eigen library; its page says nothing about speed or memory. Not tested. It is the only part of OpenCV that aims at single hairs.
- **What GIMP does**: its [foreground selection](https://docs.gimp.org/3.0/en/gimp-tool-foreground-select.html) uses such hair methods. Its manual says that the tool needs a lot of memory, is known to crash or slow down with larger images, and that the better of its two methods was removed on Windows because of crashes. I would not follow that road.

## 8. Corrections to the first version
- **The wand was undervalued.** I had stopped at tolerance 140; the slider goes to 255. Three best clicks now give 0.52, 0.75, 0.82 and 0.95, not 0.36, 0.71, 0.82 and 0.93. It still comes behind the OpenCV methods.
- **«Isolate, brush, snap» was overrated.** I had given figures measured with strokes. The real sequence leaves the player at 0.64, not 0.86.

## 9. Not checked
- Nothing ran in QPV or on real Windows. The tests are separate programs on Linux; those of sections 5 and 6 also ran as Windows programs under Wine. Take the times as orders of magnitude.
- vision.cpp, DirectML and Windows ML were not run; what I say about them comes from their own pages and files. OpenCV's `dnn` was run on the processor only.
- The Windows builds of OpenCV, 4.14 included, crashed under Wine when set to exactly two threads; 1, 3, 4, 6 and 8 were fine. I did not establish the cause. QPV itself sets 1, or puts back the number it found (`thumbs-pool.h`).
- My outlines on the four photos are 1 to 2 px exact, so differences of 0.01 mean nothing there. The 60 photos have exact boxes; a user's box is looser. One click was tested on the four photos only.
- The strokes and careless masks were made from my outlines, so they are better placed than some users would manage.
- The tests used masks of the image's size. QPV's painted masks have half of it by default.
- Very noisy photos, and images with transparency.

## 10. Decisions owed

1. ✅ **What to build first?** Decided: A and C. The smart wand is still open.
2. ✅ **Where do the buttons go?** Decided: in the menu of the «More options» button, on the painting tab, visible only with the magic wand.
3. ✅ **Half-opaque areas of a mask:** they keep their opacity. Soft transitions become sharp (section 11).
4. ✅ **Snap: fast or better?** Both, one after the other: grab cut on a reduced copy, then watershed at full size (section 11).
5. **Smart wand: which engine and model?** Averages with a box, on the four photos and on the 60. Times are from Linux:

   | | Four | 60 | Reading the picture | Memory | Added files |
   |---|---|---|---|---|---|
   | a) ONNX Runtime, SAM 2.1, 62 MB | 0.94 | 0.95 | 1.4 s | 1.7 GB | 83 MB |
   | b) ONNX Runtime, MobileSAM | 0.92 | 0.94 | 0.55 s | 0.6 GB | 66 MB |
   | c) OpenCV 4.14 `dnn`, MobileSAM | 0.92 | 0.94 | 2.6 s | 0.9 GB | 58 MB, no new DLL |
   | d) OpenCV 4.14 `dnn`, SAM 2.1 in half precision | 0.96 | 0.95 | 4.5 s | 2.8 GB | 89 MB, no new DLL |
   | e) OpenCV 5.1 `dnn`, MobileSAM | 0.92 | 0.94 | 0.5 s; 1.8 s under Wine | 0.4 GB | 72 MB, no new DLL; all of QPV's OpenCV code to test again |

   I suggest b if speed counts most, and c if you prefer one DLL less. SAM 2.1 fails a little less often, at three times the memory. Changing the model later touches little code.
6. **Smart wand: how do the files arrive?** QPV downloads them at first use after asking, or the user takes an optional ZIP from the release page?
7. **Superpixel brush?** Only if you decide against AI, I suggest.

If you choose B after all, two more questions follow: whether it obeys the «Add / Subtract / Replace» list, and what happens when the selection covers the entire image.

## 11. Built: «Snap mask to edges» and «Remove specks and holes»

✅ Both are in the menu of the «More options» button, on the alpha mask painting tab of all seven panels, while the magic wand is selected. Each asks for its value in a message box, and both work with masks of any size, half or full. `qpvmain.dll` must be rebuilt; `opencv_world4140.dll` stays as it is.

### Is grab cut plus watershed worth it?

**Yes.** Grab cut runs on a copy of at most 0.4 MP, then watershed finds the exact border within a few pixels at full size. Below, «combined» is the code now in the DLL, on the 500 photos of AIM-500, whose true outlines are known:

| Starting mask | Match at the start | Watershed alone | Combined | Better / worse than the start |
|---|---|---|---|---|
| painted carelessly, about 6 px off on a 512 px copy | 0.820 | 0.875 | **0.914** | 497 / 3 |
| painted with care, about 3 px off | 0.885 | 0.901 | **0.931** | 460 / 18 |
| 5 best clicks of the wand, specks removed | 0.716 | 0.701 | **0.748** | 321 / 108 |

- The gain over watershed alone is 0.038 (0.034 to 0.043), 0.030 (0.024 to 0.037) and 0.047 (0.039 to 0.055). In brackets: the range that holds the true value with 95 % certainty.
- With half-size masks the results are within 0.003 of these.
- **On ordinary objects** (423 photos, no glass, smoke or nets), painted masks reach 0.958 and 0.968.
- **It repairs painted masks best.** On wand masks watershed alone does harm. The combination helps on average, but one mask in five ends up worse.
- **The reduced copy costs almost nothing.** Grab cut at full size was only 0.002 better on painted masks and 0.008 on wand masks (57 photos), and takes several times longer.
- **Where it fails:** nets, glass, smoke and furniture with thin legs.

### The two values

- **Snap distance**, 0.5 to 5 % of the mask's longer side, preset to 2 %. Three settings on the 500 photos:

  | Distance | Careless mask | Careful mask | Careful masks made worse |
  |---|---|---|---|
  | 1 % | 0.885 | 0.933 | 4 |
  | 2 % | 0.914 | 0.932 | 18 |
  | 3.1 % | 0.918 | 0.925 | 66 |

  A mask that is already good wants a short distance, a rough one a long distance.
- **Speck size**, 0.002 to 2 % of the mask's area, preset to 0.05 %. From 0.01 to 0.5 % the average hardly changes, but larger sizes delete real parts of some objects.

### Time and memory of the DLL's code, on Linux

| Mask | Snap | Specks | Extra memory while snapping |
|---|---|---|---|
| 1 MP | 0.6 s | 0.02 s | 74 MB |
| 8 MP | 1.0 s | 0.12 s | 196 MB |
| 24 MP | 2.2 s | 0.35 s | 590 MB |

### What happens to grey

- Areas of one opacity keep it, for example where two clicks of the wand at 80 % overlap. The border of an area snaps when the area is on the brighter side of the mask's middle level.
- Soft borders of a brush and gradients become sharp, because otherwise a mask from the «Soft edges brush» would not snap at all. The «Blur strength» slider makes the whole border soft again.

### Faults found while testing, and fixed

- ✅ A mask from a soft brush did not snap.
- ✅ With several opacities, a bright rim appeared and holes survived.
- ✅ A small, thin mask could vanish completely.
- ✅ A second click while it worked used up the only undo level.

### Not checked

- A real Windows: all tests ran in the real program under Wine, with Microsoft's GDI+.
- A build with Visual C++. The source has no new errors with another Windows compiler.

Test kits: `.claude/scratch/opencv-mask-2026-12-29/`, `.claude/scratch/opencv-modules-2026-12-30/` and `.claude/scratch/mask-snap-2026-12-30/` on the Linux machine, each with a `README.md`.
