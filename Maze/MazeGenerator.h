// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0
//
// Maze generators that run one step at a time, so the screen can show them working.
// Both produce a "perfect" maze: a spanning tree of the grid, with exactly one path between any two cells.
//
//  - Backtracker: depth-first search with a stack. Fast, long winding corridors, few dead ends.
//  - Wilson: loop-erased random walks. Slow at first, but every possible maze is equally likely.

#pragma once

#include <stdint.h>
#include <vector>

#include "MazeGrid.h"

enum class MazeAlgorithm : uint8_t
{
	Backtracker,
	Wilson,
};

// How a cell looks while the maze is being generated
enum class CellState : uint8_t
{
	Rock,     // not part of the maze yet
	Carved,   // part of the maze
	Active,   // on the backtracker stack / on the current random walk
	Head,     // the cell being processed now
};

class MazeGenerator
{
public:
	void Begin(MazeGrid& grid, MazeAlgorithm algorithm);

	// Advances one step. Returns false when the maze is complete
	bool Step();

	// Runs until the maze is complete
	void Finish();

	bool IsDone() const { return _done; }
	MazeAlgorithm Algorithm() const { return _algorithm; }

	void GetStates(std::vector<CellState>& states) const;

private:
	void StepBacktracker();
	void StepWilson();
	void AddToMaze(int cell);

	MazeGrid* _grid = nullptr;
	MazeAlgorithm _algorithm = MazeAlgorithm::Backtracker;
	bool _done = true;

	std::vector<uint8_t> _inMaze;
	std::vector<int> _outside;   // cells not in the maze yet, in no particular order
	std::vector<int> _position;  // index of each cell in _outside, -1 once in the maze

	// Backtracker
	std::vector<int> _stack;

	// Wilson: each cell remembers the direction the walk last left it by. Following those
	// directions from the start of the walk gives the walk with its loops already erased.
	std::vector<int8_t> _exitDir;
	int _walkStart = -1;
	int _walker = -1;
};
