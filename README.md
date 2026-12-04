<div align="center">

# 🌀 ESP32 Maze

**A tilt maze for the M5StickC Plus. Watch the maze being carved, then roll the ball to the exit.**

[![Platform](https://img.shields.io/badge/platform-ESP32-orange.svg)](#-hardware)
[![Device](https://img.shields.io/badge/device-M5StickC%20Plus-FF6A13.svg)](#-hardware)
[![Framework](https://img.shields.io/badge/framework-Arduino-00979D.svg)](https://www.arduino.cc/)
[![License](https://img.shields.io/badge/license-AGPL--3.0-blue.svg)](LICENSE)

<img src="docs/images/demo.gif" alt="M5StickC Plus: a maze is carved step by step, a ball rolls through it to the green goal and the solution path is drawn" width="300">

<sub>Simulated, at twice the real speed. The ball is driven by an autopilot that tilts a virtual device.</sub>

</div>

---

A classic wooden tilt maze, on the screen of an M5StickC Plus. Every maze is new: it is generated on
screen, step by step, so you can see the algorithm working. Then the accelerometer takes over: tilt the
device and the ball rolls, bounces off the walls and slows down by itself.

The goal is not in a random place. The game finds the **longest path** in the maze and puts the ball at
one end and the goal at the other, so every maze is as long as it can be.

## ✨ Features

- 🧱 Two maze generators, animated: **recursive backtracker** and **Wilson's algorithm**.
- 🎯 Start and goal at the two ends of the longest path, found with two breadth-first searches.
- ⚽ Ball physics with gravity from the IMU, friction, a speed limit and bouncy walls.
- ✅ The solution is drawn when you reach the goal, and a new maze starts.
- 📐 The maze fits the screen: 9 columns and as many rows as fit (9x17 on the StickC Plus).
- 🖥️ PC simulator that runs the real sketch and generates every image in this README.

## 🧠 How it works

### The maze

The maze is a grid of cells that starts with every wall closed. Each cell stores which of its four sides
are open, and generating the maze means carving passages between neighbouring cells. Both generators
produce a *perfect* maze: a spanning tree of the grid, with no loops and exactly one path between any two
cells.

<table>
<tr>
<td align="center" width="50%"><img src="docs/images/generation-backtracker.gif" alt="Recursive backtracker: a blue corridor grows through the grey cells, backs up at dead ends and branches again" width="200"></td>
<td align="center" width="50%"><img src="docs/images/generation-wilson.gif" alt="Wilson's algorithm: a purple random walk wanders over the grey cells until it touches the maze, then becomes part of it" width="200"></td>
</tr>
<tr>
<td><b>Recursive backtracker.</b> A depth-first search: from the current cell, carve into a random
unvisited neighbour and move there. With no unvisited neighbour left, step back (the blue cells are the
stack). Fast, with long winding corridors and few dead ends.</td>
<td><b>Wilson's algorithm.</b> Start a random walk from a cell outside the maze and keep walking until it
touches the maze. Then carve the walk with its loops removed (purple), and start again. Slow at first, when
the maze is tiny, but every possible maze is <b>equally likely</b>.</td>
</tr>
</table>

Wilson's loop erasure costs nothing: each cell remembers only the direction the walk last left it by.
When the walk crosses itself, that direction is overwritten, and following the directions from the start
of the walk skips the loop.

Both generators run one step at a time, so the sketch can draw the maze between steps and control the
speed (`BACKTRACKER_STEPS_PER_S`, `WILSON_STEPS_PER_S`).

### Start and goal

In a tree, the cell farthest from *any* cell is one end of the longest path. So a breadth-first search from
the first cell gives the start, and a second one from the start gives the goal. On the 9x17 maze of the
StickC Plus that path is usually 80 to 120 cells long with the backtracker.

### The ball

Positions are in cell units. Every 10 ms the gravity measured by the accelerometer accelerates the ball,
friction slows it down and its speed is limited, so it never moves more than a fraction of its radius in a
step. Then the ball is checked against the walls of the 3x3 cells around it. Each wall is a segment, not a
cell border, so the ball also bounces off the ends of the walls. When it overlaps a wall it is pushed out
along the normal, and the normal speed is reversed and reduced (`BOUNCE`).

## 🔌 Hardware

| Device | Status |
|---|---|
| M5StickC Plus | 🟡 Compiles, not tested yet |
| M5StickC Plus2 | 🟡 Compiles, not tested |
| M5StickC | 🟡 Compiles, not tested (80x160: smaller cells) |

It needs the IMU of the StickC family, and the screen in portrait orientation. Other M5Stack boards are not
supported: their IMU axes are oriented differently.

## 🎮 Controls

Hold the device with the screen facing up and button A below the screen.

| Input | Action |
|---|---|
| Tilt | Rolls the ball |
| Button A (front) | New maze. During the generation: finish it now |
| Button B (side) | Switch algorithm (backtracker / Wilson) and start a new maze |

Reach the green cell to solve the maze. The solution is drawn and a new maze is generated.

## 🚀 Getting started

1. Install the [Arduino IDE](https://www.arduino.cc/en/software).
2. Add the ESP32 boards: *File → Preferences → Additional boards manager URLs*:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
   Then *Tools → Board → Boards Manager*, search **esp32** (by Espressif Systems) and install it.
   Tested with version **4.0.0**.
3. *Tools → Manage Libraries*, search **M5Unified** and install it (version **0.3.1** or later).
   Accept installing its dependency **M5GFX**.
4. Select the board in *Tools → Board → esp32*: **M5StickCPlus** (or **M5StickCPlus2**, **M5StickC**).
5. Open `Maze/Maze.ino`, select the port and click **Upload**.

With `arduino-cli`:

```
arduino-cli compile -b esp32:esp32:m5stack_stickc_plus Maze
arduino-cli upload -b esp32:esp32:m5stack_stickc_plus -p <port> Maze
```

## ⚙️ Configuration

In [`Maze.ino`](Maze/Maze.ino):

| Constant | Default | Meaning |
|---|---|---|
| `MAZE_COLUMNS` | 9 | Columns. Rows are as many as fit on the screen |
| `BACKTRACKER_STEPS_PER_S` | 150 | Generation speed of the backtracker |
| `WILSON_STEPS_PER_S` | 300 | Generation speed of Wilson's algorithm (it needs more steps) |
| `ACC_SMOOTHING` | 0.3 | Accelerometer low-pass filter, 0 to 1 (1 = no filter) |
| `SOLVED_MS_PER_CELL` / `SOLVED_HOLD_MS` | 30 / 1500 | Solution animation |
| `COLOR_*` | | Colours, RGB565 |

The feel of the ball is in [`MazeBall.h`](Maze/MazeBall.h):

| Constant | Default | Meaning |
|---|---|---|
| `RADIUS` | 0.28 | Ball radius, in cells |
| `ACCELERATION` | 30 | Cells/s² per g of tilt |
| `MAX_SPEED` | 7 | Cells/s |
| `FRICTION` | 1.2 | Rolling resistance, 1/s |
| `BOUNCE` | 0.35 | Fraction of the speed kept when hitting a wall |
| `DEAD_ZONE` | 0.03 | Tilt ignored, in g, so the ball stays still on a table |

## 🖥️ Simulator

[`tools/simulator`](tools/simulator) compiles the real sketch on a PC against a fake M5Unified, lets an
autopilot play, and writes the three GIFs of this README. Requires CMake and a C++17 compiler:

```
cmake -S tools/simulator -B tools/simulator/build
cmake --build tools/simulator/build --config Release
tools/simulator/build/Release/maze_sim docs/images
```

On Linux and macOS the executable is `tools/simulator/build/maze_sim`. More details in the
[simulator README](tools/simulator/README.md).

## 📁 Project structure

```
Maze/
├── Maze.ino              # M5Unified: IMU, buttons, game phases and drawing
├── MazeGrid.h/.cpp       # grid of cells, passages and breadth-first search
├── MazeGenerator.h/.cpp  # recursive backtracker and Wilson's algorithm, step by step
└── MazeBall.h/.cpp       # ball physics and collisions with the walls
tools/simulator/          # PC simulator that generates the images
docs/images/              # README images
```

## 📄 License

[GNU Affero General Public License v3.0](LICENSE).

Made by [Luis Llamas](https://www.luisllamas.es).
