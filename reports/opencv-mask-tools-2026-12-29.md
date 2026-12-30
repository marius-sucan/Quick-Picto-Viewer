# OpenCV for isolating objects with the alpha mask

2026-12-29. An analysis with tests; no application code was changed.

**Asked:** does OpenCV offer something better suited than the magic wand, or something that refines the mask to match the visual elements the user wants to isolate?

## In short

- **For flat colours the wand is the right tool.** OpenCV's own flood fill did no better in the test.
- **For whole objects OpenCV has something better**, and `opencv_world4140.dll` already contains it. With only a rectangle around the object it matched or beat three perfect wand clicks on all four test objects.
- **Refining works too.** A carelessly painted mask can be snapped to the edges in the image: about 0.1 s for a large leaf on an 8-megapixel photo.
- **My suggestion:** three buttons on the painting tab. «Snap mask to edges», «Isolate object in selection», «Remove specks and holes». They need a rebuild of `qpvmain.dll` only.
- Hair and other thin parts stay the weak spot. AI models are the usual answer to that, and OpenCV as you build it cannot run them.

## Words used here

| Word | Meaning |
|---|---|
| flood fill | what the wand does: starts at the clicked pixel and spreads over similar colours |
| grab cut | `cv::grabCut()`. Learns the colours of the object and of its surroundings, then finds the cheapest border between them. Needs a rectangle or a few strokes |
| watershed | `cv::watershed()`. Grows known areas until they meet; they meet at the strongest edges |
| reach | how far from the mask's present border the new border is searched, in image pixels |
| guided filter | a blur of the mask that follows the edges of the image, so the border gets soft where the image is soft |
| match | area shared by the mask and the true outline, divided by the area of both together. 1.00 is perfect |

## Why the wand cannot isolate most objects

`decideColorsEqual()` compares each pixel with one colour, the clicked one. A player in a striped shirt has a dozen colours, and some of them are in the crowd behind too. More tolerance adds the crowd before it completes the player. Edges play no part in the decision.

## The test

Four photos: a football player, a butterfly, an orange wedge, an apple. I traced their outlines by hand. The wand is today's `FloodFillAlphaMask()`, compiled from the source. For the wand, a program tried 2,520 clicks per photo (90 positions, 14 tolerances, two algorithms; adding inside the object, subtracting outside) and kept the best ones. A person would do worse.

Match with the true outline:

| Method | What the user does | Player | Butterfly | Orange | Apple |
|---|---|---|---|---|---|
| Wand | 1 best click | 0.24 | 0.65 | 0.64 | 0.76 |
| Wand | 3 best clicks | 0.36 | 0.71 | 0.82 | 0.93 |
| Wand | 10 best clicks | 0.56 | 0.76 | 0.89 | 0.99 |
| Wand, 3 clicks, specks and holes removed | 3 clicks, 1 button | 0.41 | 0.88 | 0.86 | 0.93 |
| **Grab cut** | selects the object | 0.65 | 0.96 | 0.95 | 0.97 |
| Grab cut | selects it, a few strokes | 0.88 | 0.96 | 0.95 | 0.98 |
| Watershed | a few strokes | 0.87 | 0.96 | 0.95 | 0.95 |
| Careless mask, about 6 px off | paints it | 0.79 | 0.91 | 0.94 | 0.96 |
| **Careless mask, snapped by watershed** | 1 button | 0.85 | 0.96 | 0.96 | 0.97 |
| Careless mask, snapped by grab cut | 1 button | 0.88 | 0.96 | 0.96 | 0.98 |

Pictures (local, not in the repository, because the photos belong to others): `.claude/scratch/opencv-mask-2026-12-29/sheet1.png` and `sheet2.png`.

**Where it fails:**
- The player: with the rectangle alone, grab cut keeps the grass and the ball, and loses the hair. A few strokes fix most of it, but the ball stays.
- A red leaf in front of blurred red leaves (8 megapixels): a piece of the blurred leaf stays in. The wand leaks there too, and leaves holes in the leaf.
- Grab cut is moody on hard photos. With another amount of surroundings to look at, or another random start, the player went from 0.53 to 0.79 and the orange from 0.88 to 0.95. The butterfly and the apple hardly moved.
- Thin parts get lost: the butterfly's antennae, the stem of the apple.

## Speed

One run at a time on this machine (i7-7700T), Linux build of OpenCV 4.14. Your Windows build comes from another compiler and uses Intel's libraries, so take these as orders of magnitude.

| Step | 6 MP | 24 MP |
|---|---|---|
| Wand, one click | 5 to 11 ms | 11 to 35 ms |
| Grab cut at full size | 12.6 s for one pass of five, 1.2 GB | not run; it would need about 4.7 GB |
| Grab cut on a 0.25 MP copy, then watershed for the border at full size | 0.5 s | 0.9 s |
| Snap to edges by watershed | not run | 0.5 s |
| Remove specks and holes | not run | 0.25 s |

- **The reduced copy costs almost no accuracy:** on the four photos the match changed by 0.01 at most.
- Grab cut and watershed each use a single processor core.
- A soft border by the guided filter must be worked out only near the border. Over the whole image it took 4 s and 2.7 GB at 24 MP. That restricted version is not written yet.

## What could be built

### Group 1: only `qpvmain.dll` is rebuilt

**A. «Snap mask to edges».** Works on any painted mask: brush, wand, gradient or shape after «Rasterize».
- Everything deeper than the reach inside the mask stays white, everything farther outside stays black. Watershed decides the strip between them.
- One slider: the reach. 10 px was best for a mask that was about 6 px off; 16 px was worse on three of the four photos.
- Optional soft border, 3 px wide. Applied more widely, it made dark hair in front of a dark background transparent.

**B. «Isolate object in selection».** The rectangle is the selection you already have.
- Grab cut needs to see surroundings. The mask covers exactly the selection box, so the function must also read a margin of the image around it.
- When the box covers the entire image, or the area is inverted, there are no surroundings, and OpenCV stops with an exception. Either a thin frame along the image's edge counts as background, or the button says that a selection is needed.
- The random start must be fixed (`cv::setRNGSeed()`), otherwise two presses can give two results.

**C. «Remove specks and holes».** Drops white islands and fills black holes below a chosen size. The cheapest one, and it makes the wand itself better: the butterfly went from 0.71 to 0.88.
- Growing or shrinking the mask by some pixels is nearly free with the same code (`cv::distanceTransform()`).

**D. Strokes: green for the object, red for the background.** The best result on hard photos, but the largest change in the interface: a mask has only «visible» and «hidden» today, and strokes need a third state, «undecided».
- B, then the brush on the wrong places, then A gives nearly the same without any new state: 0.86, 0.97, 0.95 and 0.98, measured with the strokes given to grab cut instead of the brush.

**E. Mask to custom shape.** `cv::findContours()` and `cv::approxPolyDP()` turn a mask into a vector path in about 2 ms: 92 to 171 points at a tolerance of 2 px, sharing 97 to 99 % of the area. The shape could then be edited in the vector editor and used as a selection.

**F. A path that follows edges** (`IntelligentScissorsMB`, the «magnetic lasso»). It belongs to the vector editor, not to the mask. After each click it needs 0.3 s at 1 MP but 9.6 s at 24 MP, so it would have to work on the visible part only.

### Group 2: OpenCV is rebuilt with its extra modules
`ximgproc` has a ready guided filter and superpixels (small patches of similar colour that a brush could paint whole). Not worth it for now: the guided filter took about 25 lines without it.

### Group 3: AI models
- One click on an object, or none at all. They recognize what a thing is, where OpenCV only sees colours and edges, so I expect them to do better on the player and on hair. Nothing was run.
- Your OpenCV has no `dnn` module. ONNX Runtime would be the usual engine: another DLL, plus model files.
- Sizes from search summaries, not checked: [MobileSAM](https://huggingface.co/Heliosoph/sam-onnx) about 28 + 16 MB; [a compressed BiRefNet lite](https://huggingface.co/moonbox-dev/BiRefNet_lite-ONNX) 82 MB.
- [ONNX Runtime's page](https://onnxruntime.ai/docs/get-started/with-windows.html) lists Windows 8.1 and later, according to a search summary. QPV's README promises Windows 7, so this would have to be optional.

### Looked at and dropped
- `cv::floodFill()`: its one extra is comparing with the neighbouring pixel instead of the clicked one. The best of 112 single clicks per photo gave 0.17, 0.25, 0.32 and 0.78, against 0.24, 0.65, 0.64 and 0.76 for the wand.
- `pyrMeanShiftFiltering()`, `Canny()`, `kmeans()`: building blocks, not tools. Not tested.

## What A, B and C change in the code

- **DLL:** a new header beside `flood-fill.h`, with three exports. The test versions are about 60 lines; with checks, error handling and the soft border limited to the strip I expect 150 to 200. Every call needs `try`/`catch`, as in `openCVresizeBitmap()`. The image must be handed over with three channels, so transparency is ignored.
- **Script:** `ActAlphaMaskWandNow()` already does what these buttons need: it picks the bitmap or the transformed object, finds the area with `getAlphaMaskImageBox()`, applies the viewport effects on a copy, scales to the mask's size, and hands over to `replaceUserPaintedAlpha()` with one undo step. Those parts should become a shared function instead of a second copy.
- **Controls:** on the painting tab in `uiADDalphaMaskTabs()`, so all seven panels get them.
- **Files:** the script, the new header, the two project files and `general-code-overview.txt`. Five, so no new branch.
- **Huge images:** masks are not available there, so nothing changes.

## Not checked
- Nothing ran in QPV or on Windows. The tests are a separate Linux program.
- Four small photos (about 500 px) and one of 8 megapixels are few. The 6 and 24 MP images are that photo resized.
- The strokes and the careless masks were made from my outlines, so they are better placed than some users would manage. The outlines are 1 to 2 px exact, and so are the scores: differences of 0.01 mean nothing.
- Very noisy photos, and images with transparency.

## Decisions owed

1. **Which ones?** I suggest A, B and C together. They support each other: isolate, correct with the brush, snap. D and F only if you miss them later.
2. **Where do the controls go?** a) Buttons on the painting tab, visible with every brush type. b) New entries in the brush type list, next to «Magic wand». c) Only in the menu. I suggest a: they act on the whole mask, not at a click.
3. **«Isolate» on an existing mask:** replace it, or follow the wand's «Add / Subtract / Replace» list? I suggest the list, so that two objects can be isolated one after the other.
4. **No surroundings** (the selection is the entire image): use a thin frame as background, or show a message? I suggest the message; the frame is wrong whenever the object touches the edge.
5. **Soft border:** a check box, off at first? I suggest yes, because the mask's own blur exists too.

Kit: `.claude/scratch/opencv-mask-2026-12-29/` (`README.md` there).
