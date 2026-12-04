/***************************************************
Copyright (c) 2020-2026 Luis Llamas
(www.luisllamas.es)

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Affero General Public License as published by
the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU Affero General Public License for more details.

You should have received a copy of the GNU Affero General Public License along with this program.  If not, see <http://www.gnu.org/licenses
****************************************************/

// Tilt maze for the M5StickC Plus.
// The maze is generated on screen, step by step. Then tilt the device to roll the ball to the green goal,
// at the far end of the longest path in the maze. Solve it and a new maze is generated.
//   Button A: new maze (during the generation: finish it now)
//   Button B: switch algorithm (recursive backtracker / Wilson) and generate a new maze

#include <M5Unified.h>
#include <math.h>
#include <vector>

#include "MazeBall.h"
#include "MazeGenerator.h"
#include "MazeGrid.h"

// ---- Configuration ----
constexpr int MAZE_COLUMNS = 9;                    // rows are as many as fit on the screen
constexpr float BACKTRACKER_STEPS_PER_S = 150;     // generation speed
constexpr float WILSON_STEPS_PER_S = 300;          // Wilson needs many more steps (random walks)
constexpr uint32_t PHYSICS_STEP_MS = 10;           // fixed physics step (100 Hz)
constexpr uint32_t MAX_CATCH_UP_MS = 100;          // do not try to catch up after a long stall
constexpr float ACC_SMOOTHING = 0.3f;              // accelerometer low-pass filter, 0..1 (1 = no filter)
constexpr uint32_t SOLVED_MS_PER_CELL = 30;        // solution path animation
constexpr uint32_t SOLVED_HOLD_MS = 1500;          // time showing the solution before the next maze

// ---- Colours (RGB565) ----
constexpr uint16_t COLOR_BACKGROUND = 0x0000;
constexpr uint16_t COLOR_WALL = 0xDEFB;
constexpr uint16_t COLOR_ROCK = 0x2124;
constexpr uint16_t COLOR_HEAD = 0xFFE0;
constexpr uint16_t COLOR_BACKTRACKER = 0x235F;     // the stack, blue
constexpr uint16_t COLOR_WILSON = 0xB01F;          // the random walk, purple
constexpr uint16_t COLOR_GOAL = 0x07E0;
constexpr uint16_t COLOR_START = 0x2945;
constexpr uint16_t COLOR_SOLUTION = 0x05E0;
constexpr uint16_t COLOR_BALL = 0xFA60;

enum class Phase
{
	Generating,
	Playing,
	Solved,
};

M5Canvas canvas(&M5.Display);
MazeGrid grid;
MazeGenerator generator;
MazeBall ball;

Phase phase = Phase::Generating;
MazeAlgorithm algorithm = MazeAlgorithm::Backtracker;
int startCell = 0;
int goalCell = 0;
std::vector<int> solution;
std::vector<CellState> cellStates;

uint32_t lastMillis = 0;
uint32_t phaseStartMs = 0;
uint32_t pendingPhysicsMs = 0;
float pendingGenerationSteps = 0;
float gravityX = 0;
float gravityY = 0;

// Screen layout: square cells, the maze centred on the screen
int cellPx = 0;
int originX = 0;
int originY = 0;

void NewMaze()
{
	const int columns = MAZE_COLUMNS;
	const int rows = (canvas.height() - 1) / cellPx;
	grid.Reset(columns, rows);
	originX = (canvas.width() - columns * cellPx) / 2;
	originY = (canvas.height() - rows * cellPx) / 2;

	generator.Begin(grid, algorithm);
	pendingGenerationSteps = 0;
	phase = Phase::Generating;
}

// The ends of the longest path in the maze. A perfect maze is a tree, and in a tree the farthest
// cell from any cell is one end of the longest path; the farthest cell from that one is the other end.
void StartGame()
{
	startCell = grid.FarthestFrom(0);
	goalCell = grid.FarthestFrom(startCell);
	ball.Reset(grid, startCell);
	pendingPhysicsMs = 0;
	phase = Phase::Playing;
}

void ReadImu()
{
	float ax, ay, az;
	if (!M5.Imu.getAccel(&ax, &ay, &az)) return;

	// Screen x axis = -X of the IMU, screen y axis (downwards) = +Y
	gravityX += (-ax - gravityX) * ACC_SMOOTHING;
	gravityY += (ay - gravityY) * ACC_SMOOTHING;
}

void Update(uint32_t now, uint32_t elapsed)
{
	switch (phase)
	{
	case Phase::Generating:
	{
		const float rate = algorithm == MazeAlgorithm::Backtracker ? BACKTRACKER_STEPS_PER_S : WILSON_STEPS_PER_S;
		pendingGenerationSteps += elapsed * rate / 1000;
		while (pendingGenerationSteps >= 1 && generator.Step()) pendingGenerationSteps -= 1;
		if (generator.IsDone()) StartGame();
		break;
	}

	case Phase::Playing:
		pendingPhysicsMs += elapsed;
		while (pendingPhysicsMs >= PHYSICS_STEP_MS)
		{
			ball.Step(grid, gravityX, gravityY, PHYSICS_STEP_MS / 1000.0f);
			pendingPhysicsMs -= PHYSICS_STEP_MS;
		}
		if (ball.Cell(grid) == goalCell)
		{
			solution = grid.Path(startCell, goalCell);
			phase = Phase::Solved;
			phaseStartMs = now;
		}
		break;

	case Phase::Solved:
		if (now - phaseStartMs > solution.size() * SOLVED_MS_PER_CELL + SOLVED_HOLD_MS) NewMaze();
		break;
	}
}

// ---- Drawing ----

int CellX(int cell) { return originX + grid.Column(cell) * cellPx; }
int CellY(int cell) { return originY + grid.Row(cell) * cellPx; }

void FillCell(int cell, int inset, uint16_t color)
{
	canvas.fillRect(CellX(cell) + inset, CellY(cell) + inset, cellPx + 1 - 2 * inset, cellPx + 1 - 2 * inset, color);
}

void DrawGeneration()
{
	const uint16_t active = generator.Algorithm() == MazeAlgorithm::Backtracker ? COLOR_BACKTRACKER : COLOR_WILSON;
	generator.GetStates(cellStates);
	for (int cell = 0; cell < grid.Count(); cell++)
	{
		switch (cellStates[cell])
		{
		case CellState::Rock: FillCell(cell, 0, COLOR_ROCK); break;
		case CellState::Active: FillCell(cell, 0, active); break;
		case CellState::Head: FillCell(cell, 0, COLOR_HEAD); break;
		case CellState::Carved: break;
		}
	}
}

// Path segments always join neighbouring cells, so each one is a thin rectangle between two centres
void DrawSolution(uint32_t now)
{
	const int half = cellPx / 2;
	const int thickness = cellPx / 5 > 2 ? cellPx / 5 : 2;
	const size_t shown = (now - phaseStartMs) / SOLVED_MS_PER_CELL + 1;
	for (size_t i = 1; i < solution.size() && i < shown; i++)
	{
		const int x0 = CellX(solution[i - 1]) + half, y0 = CellY(solution[i - 1]) + half;
		const int x1 = CellX(solution[i]) + half, y1 = CellY(solution[i]) + half;
		const int left = x0 < x1 ? x0 : x1, top = y0 < y1 ? y0 : y1;
		canvas.fillRect(left - thickness / 2, top - thickness / 2, abs(x1 - x0) + thickness, abs(y1 - y0) + thickness,
		                COLOR_SOLUTION);
	}
}

void DrawWalls()
{
	for (int row = 0; row < grid.Rows(); row++)
		for (int column = 0; column < grid.Columns(); column++)
		{
			const int x = originX + column * cellPx;
			const int y = originY + row * cellPx;
			if (grid.HasWall(column, row, DIR_NORTH)) canvas.drawFastHLine(x, y, cellPx + 1, COLOR_WALL);
			if (grid.HasWall(column, row, DIR_WEST)) canvas.drawFastVLine(x, y, cellPx + 1, COLOR_WALL);
			if (column == grid.Columns() - 1) canvas.drawFastVLine(x + cellPx, y, cellPx + 1, COLOR_WALL);
			if (row == grid.Rows() - 1) canvas.drawFastHLine(x, y + cellPx, cellPx + 1, COLOR_WALL);
		}
}

void Draw(uint32_t now)
{
	canvas.fillScreen(COLOR_BACKGROUND);

	if (phase == Phase::Generating)
	{
		DrawGeneration();
	}
	else
	{
		FillCell(startCell, 2, COLOR_START);
		FillCell(goalCell, 2, COLOR_GOAL);
		if (phase == Phase::Solved) DrawSolution(now);
	}

	DrawWalls();

	if (phase != Phase::Generating)
	{
		const int radius = (int)lroundf(MazeBall::RADIUS * cellPx);
		canvas.fillCircle(originX + lroundf(ball.X() * cellPx), originY + lroundf(ball.Y() * cellPx), radius, COLOR_BALL);
	}

	canvas.pushSprite(0, 0);
}

void setup()
{
	auto cfg = M5.config();
	M5.begin(cfg);
	M5.Display.setRotation(0);

	canvas.setColorDepth(16);
	canvas.createSprite(M5.Display.width(), M5.Display.height());

	cellPx = (canvas.width() - 1) / MAZE_COLUMNS;
	NewMaze();
	lastMillis = millis();
}

void loop()
{
	M5.update();

	if (M5.BtnA.wasPressed())
	{
		if (phase == Phase::Generating) generator.Finish();
		else NewMaze();
	}
	if (M5.BtnB.wasPressed())
	{
		algorithm = algorithm == MazeAlgorithm::Backtracker ? MazeAlgorithm::Wilson : MazeAlgorithm::Backtracker;
		NewMaze();
	}

	const uint32_t now = millis();
	uint32_t elapsed = now - lastMillis;
	lastMillis = now;
	if (elapsed > MAX_CATCH_UP_MS) elapsed = MAX_CATCH_UP_MS;

	ReadImu();
	Update(now, elapsed);
	Draw(now);
}
