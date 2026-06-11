<div align="center">

# 🎨 Raster Clip Studio

### Midpoint Line Rasterization + Cohen–Sutherland Line Clipping

**CSE 4201 — Computer Graphics | Department of CSE, RUET**

![Language](https://img.shields.io/badge/Language-C%2B%2B11-blue?logo=cplusplus)
![Graphics](https://img.shields.io/badge/Graphics-OpenGL%20%2F%20freeglut-green?logo=opengl)
![Platform](https://img.shields.io/badge/Platform-Linux%20%7C%20Windows-lightgrey)
![Course](https://img.shields.io/badge/Course-CSE%204201-orange)

<br>

<img src="../Report/Screenshots/1.png" alt="Raster Clip Studio — main interface" width="850">

*An interactive 2D application that shows, pixel by pixel, how a mathematical line becomes raster output — and how clipping changes what you see.*

</div>

---

## 📑 Table of Contents

- [Overview](#-overview)
- [Features](#-features)
- [Setup & Installation](#%EF%B8%8F-setup--installation)
- [How to Run](#-how-to-run)
- [Controls](#-controls)
- [The Algorithms](#-the-algorithms)
- [Test Cases & Screenshots](#-test-cases--screenshots)
- [Demo Video](#-demo-video)
- [Requirement Mapping](#-requirement-mapping)
- [Submission Structure](#-submission-structure)
- [Author](#-author)
- [References & AI Declaration](#-references--ai-declaration)

---

## 🔭 Overview

**Raster Clip Studio** lets a user create line segments, visualize their rasterized pixels using the **slope-independent Midpoint Line Algorithm** (Bresenham family, all 8 octants), define a rectangular clipping window, and display the clipped result using the **Cohen–Sutherland** line clipping algorithm with live **4-bit region codes (outcodes)**.

Everything the algorithms compute is made visible:

- 🟦 **Blue cells** — pixels selected by the midpoint algorithm for the original line
- 🟩 **Green cells** — pixels of the clipped segment
- 🟥 **Red line** — thin geometric reference line (reference display only — *never* the algorithmic output)
- ⬛ **Black rectangle** — the clipping window
- 🟪 **Purple labels** — the 4-bit outcodes beside P1 and P2
- 📋 **Step Log panel** — every step *k*, the tested decision variable *d*, and the selected pixel (**E / N / NE**)

---

## ✨ Features

| | Feature | Description |
|---|---|---|
| 📐 | **All-octant midpoint rasterization** | Gentle, steep, positive, negative, horizontal and vertical lines — integer arithmetic only, no division anywhere |
| ✂️ | **Cohen–Sutherland clipping** | Trivial accept / trivial reject via bitwise OR & AND, iterative boundary intersection, outcodes displayed on screen |
| 🎬 | **Step-by-step animation** | Watch the decision variable *d* choose **E** or **NE** one pixel at a time (`a` → `SPACE` / `p`) |
| 📋 | **Live step-log panel** | On-screen table of `k, pixel(x,y), d, pick` — the same log is printed to the terminal as evidence |
| 🖱️ | **Mouse + keyboard input** | Click endpoints on the grid, or type exact coordinates in the terminal (`i` / `k`) |
| 🧪 | **8 preset test cases** | Keys `1`–`8` cover every edge case — no source editing ever required |
| 🔍 | **Pixel hover info** | Move the mouse over the grid to see the cell coordinates |
| 📚 | **Multiple-line mode** | Draw any number of lines on the same scene |
| 📸 | **Screenshot export** | Press `s` to save the current frame |
| 🧹 | **Reset / clear** | Press `c` to clear the scene instantly |

---

## ⚙️ Setup & Installation

### 🐧 Linux (Ubuntu / Debian)

```bash
sudo apt-get update
sudo apt-get install build-essential freeglut3-dev
```

### 🪟 Windows (MinGW / Code::Blocks)

Install [freeglut for MinGW](https://www.transmissionzero.co.uk/software/freeglut-devel/) and make sure `freeglut.dll` is next to the executable or on `PATH`.

---

## 🚀 How to Run

```bash
# Linux
g++ Code/2003127_CG_Assignment_code.cpp -o raster -lglut -lGLU -lGL
./raster

# Windows
g++ Code/2003127_CG_Assignment_code.cpp -o raster.exe -lfreeglut -lopengl32 -lglu32
raster.exe
```

> 💡 **Keep the terminal visible while running** — the full pixel log (with decision-variable values) and the typed-input prompts appear there. The program runs from the submitted files directly; no hidden local paths are required.

---

## 🎮 Controls

| Key / Action | Function |
|---|---|
| `Left-click` ×2 | Set endpoints **P1**, **P2** of a new line (snapped to grid pixels) |
| `w` + 2 clicks | Define the **clipping window** by two opposite corners |
| `l` | Return to line-drawing mode |
| `i` | Type exact endpoints `x1 y1 x2 y2` in the terminal |
| `k` | Type exact window `xmin ymin xmax ymax` in the terminal |
| `1` – `8` | Load preset **test cases 1–8** |
| `a` | Toggle **step-by-step animation** |
| `SPACE` / `p` | Advance one step / auto-play the animation |
| `s` | Export a **screenshot** |
| `g` / `h` | Toggle grid / help bar |
| `c` | **Clear / reset** the scene |
| `ESC` | Quit |

---

## 🧮 The Algorithms

### 1️⃣ Slope-Independent Midpoint Line Algorithm

After plotting pixel `(x, y)`, the next pixel is either **E**`(x+1, y)` or **NE**`(x+1, y+1)`. The implicit line function is evaluated at the **midpoint** between the two candidates, giving a purely integer decision variable:

```text
d0  = 2·Δy − Δx          (initial value)
d ≤ 0  →  choose E ,  d += 2·Δy
d > 0  →  choose NE,  d += 2·(Δy − Δx)
```

For **steep lines** (|Δy| > |Δx|) the roles of x and y are swapped (candidates **N** / **NE**), and sign variables `sx, sy = ±1` extend the same loop to **all 8 octants** — including horizontal and vertical lines, with **zero divisions**, so no division-by-zero case can exist.

**Hand-verified:** for the line (25,16)–(48,32): `Δx=23, Δy=16, d0=9` → NE, E, NE, NE… — exactly what the step-log panel shows.

### 2️⃣ Cohen–Sutherland Line Clipping

Each endpoint gets a 4-bit **outcode** (Top–Bottom–Right–Left):

```text
1001 | 1000 | 1010          OR  = 0000  →  trivial ACCEPT
-----+------+-----          AND ≠ 0000  →  trivial REJECT
0001 | 0000 | 0010          otherwise   →  intersect a boundary,
-----+------+-----                         replace the outside endpoint,
0101 | 0100 | 0110                         recompute code, repeat
```

The intersection with a vertical boundary `x = xb` is `y = y1 + (y2−y1)·(xb−x1)/(x2−x1)`, and symmetrically for horizontal boundaries.

---

## 🧪 Test Cases & Screenshots

All cases use the standard window **[18, 12] – [55, 38]** and are loaded with one key press.

| # | Key | Condition | Input line | Outcodes P1, P2 | Result |
|---|---|---|---|---|---|
| 1 | `1` | Completely **inside** | (25,16)–(48,32) | `0000`, `0000` | Trivial accept — unchanged |
| 2 | `2` | Completely **outside** | (3,14)–(10,34) | `0001`, `0001` | Trivial reject |
| 3 | `3` | Crossing **one boundary** | (35,20)–(70,33) | `0000`, `0010` | Clipped → (35,20)–(55,27.43) |
| 4 | `4` | Crossing **two boundaries** | (8,18)–(40,44) | `0001`, `1000` | Clipped → (18,26.13)–(32.63,38) |
| 5 | `5` | **Horizontal** line | (6,25)–(68,25) | `0001`, `0010` | Clipped → (18,25)–(55,25) |
| 6 | `6` | **Vertical** line | (30,3)–(30,44) | `0100`, `1000` | Clipped → (30,12)–(30,38) |
| 7 | `7` | **Steep** positive slope (m=10/3) | (24,4)–(36,44) | `0100`, `1000` | Clipped → (26.40,12)–(34.20,38) |
| 8 | `8` | **Negative** slope (m=−1/2) | (10,40)–(62,14) | `1001`, `0010` | Clipped → (18,36)–(55,17.50) |

<br>

<table>
  <tr>
    <td align="center"><img src="../Report/Screenshots/1.png" width="420"><br><b>Case 1</b> — fully inside · trivial accept (0000/0000)</td>
    <td align="center"><img src="../Report/Screenshots/2.png" width="420"><br><b>Case 2</b> — fully outside · trivial reject (AND ≠ 0000)</td>
  </tr>
  <tr>
    <td align="center"><img src="../Report/Screenshots/3.png" width="420"><br><b>Case 3</b> — crosses right boundary · intersection at (55, 27.43)</td>
    <td align="center"><img src="../Report/Screenshots/4.png" width="420"><br><b>Case 4</b> — crosses two boundaries · clipped in two iterations</td>
  </tr>
  <tr>
    <td align="center"><img src="../Report/Screenshots/5.png" width="420"><br><b>Case 5</b> — horizontal line · no division by zero</td>
    <td align="center"><img src="../Report/Screenshots/6.png" width="420"><br><b>Case 6</b> — vertical line · steep branch, N-steps only</td>
  </tr>
  <tr>
    <td align="center"><img src="../Report/Screenshots/7.png" width="420"><br><b>Case 7</b> — steep slope (m = 10/3) · continuous N/NE raster</td>
    <td align="center"><img src="../Report/Screenshots/8.png" width="420"><br><b>Case 8</b> — negative slope · outcode 1001 resolved iteratively</td>
  </tr>
</table>

> 🖼️ Screenshots are stored in `Report/Screenshots/` as `1.png` … `8.png`. If this README is placed at the **root of a GitHub repository**, change the image paths from `../Report/Screenshots/` to `Report/Screenshots/`.

### Sample terminal log (evidence, Case 1)

```text
Midpoint raster of (25,16)-(48,32): 24 pixels
  k   pixel(x,y)     d   pick
  0   (25,16)        9   --
  1   (26,17)        9   NE
  2   (27,17)       -5   E
  3   (28,18)       27   NE
  4   (29,19)       13   NE
  ...
Outcodes: P1 = 0000   P2 = 0000
ACCEPTED -> clipped segment (25.00,16.00)-(48.00,32.00)
```

---

## 🎥 Demo Video

A short screen-recorded demo, **`2003127_Demo.mp4`** (at the root of the submission ZIP), shows:

1. Launching the application and the themed interface
2. Preset test cases `1`–`8` with their outcodes and accept/reject status
3. The step-by-step animation of the decision variable (`a` → `p`)
4. Redefining the clipping window with `w` and drawing a line by mouse
5. The terminal pixel log and screenshot export (`s`)

---

## ✅ Requirement Mapping

| Req. | Assignment requirement | Where it is implemented |
|---|---|---|
| **R1** | Endpoint input, clip-window input, pixel grid | Mouse clicks + `i`/`k` typed input; labeled raster grid |
| **R2** | Midpoint algorithm for all octants + pixel log | `midpointLine()` — single slope-independent routine; on-screen step-log panel + terminal log |
| **R3** | Clipping with visual distinction + outcodes | `cohenSutherlandClip()`; red/blue/black/green color scheme; outcodes beside P1/P2 |
| **R4** | ≥5 cases without editing source, legend, reset | 8 presets (`1`–`8`) + unlimited mouse/typed cases; legend; `c` reset |
| **R5** | Creative extension | Step animation of *d*, live step-log panel, hover info, multi-line mode, screenshot export, themed UI |

> ⚠️ The built-in `GL_LINES` is used **only** for the thin red *reference* line, as explicitly permitted — all algorithmic output comes from the student-implemented routines.

---

## 📁 Submission Structure

```text
2003127_CG_Assignment.zip
├── Code/
│   └── 2003127_CG_Assignment_code.cpp      # full commented source (single file)
├── Report/
│   ├── 2003127_CG_Assignment_Report.pdf    # assignment report
│   └── Screenshots/
│       ├── 1.png ... 8.png                 # the eight test cases
├── README/
│   └── README.md                           # this file
└── 2003127_Demo.mp4                        # short screen-recorded demo
```

---

## 👤 Author

| | |
|---|---|
| **Name** | Hasibul Hasan |
| **Roll** | 2003127 |
| **Section** | C |
| **Session** | 2020–2021 |
| **Course** | CSE 4201 — Computer Graphics |
| **Submitted to** | Md. Sozib Hossain, Assistant Professor, Dept. of CSE, RUET |

---

## 📚 References & AI Declaration

1. Z. Xiang and R. A. Plastock, *Schaum's Outline of Theory and Problems of Computer Graphics*, 2nd ed., McGraw-Hill, 2000 — Ch. 3 (Scan Conversion) and Ch. 5 (Two-Dimensional Viewing & Clipping).
2. freeglut documentation — <http://freeglut.sourceforge.net/>

**Academic integrity / AI usage:** the algorithms follow the formulations of the course textbook above; the AI assistant **Claude (Anthropic)** was used to help structure, refine, and document the code and report, after which all material was studied, hand-verified against manual calculations, and is fully understood by the author. Guidance from the course teacher during lab sessions is gratefully acknowledged.

<div align="center">

⭐ *Built for classroom demonstration — every pixel decision is visible.* ⭐

</div>
