// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0

#include <Arduino.h>

#include "MazeGenerator.h"

void MazeGenerator::Begin(MazeGrid& grid, MazeAlgorithm algorithm)
{
	_grid = &grid;
	_algorithm = algorithm;
	_done = false;

	const int count = grid.Count();
	_inMaze.assign(count, 0);
	_outside.resize(count);
	_position.resize(count);
	for (int i = 0; i < count; i++)
	{
		_outside[i] = i;
		_position[i] = i;
	}

	_stack.clear();
	_exitDir.assign(count, -1);
	_walkStart = -1;
	_walker = -1;

	// Both algorithms grow the maze from one random cell
	const int first = random(count);
	AddToMaze(first);
	if (algorithm == MazeAlgorithm::Backtracker) _stack.push_back(first);
	if (_outside.empty()) _done = true;
}

bool MazeGenerator::Step()
{
	if (_done) return false;
	if (_algorithm == MazeAlgorithm::Backtracker) StepBacktracker();
	else StepWilson();
	return !_done;
}

void MazeGenerator::Finish()
{
	while (Step()) {}
}

void MazeGenerator::AddToMaze(int cell)
{
	_inMaze[cell] = 1;

	// Swap-remove from the list of cells outside the maze
	const int index = _position[cell];
	const int last = _outside.back();
	_outside[index] = last;
	_position[last] = index;
	_outside.pop_back();
	_position[cell] = -1;
}

// Depth-first search: carve into a random unvisited neighbour, or step back when there is none
void MazeGenerator::StepBacktracker()
{
	const int cell = _stack.back();

	Direction options[4];
	int count = 0;
	for (Direction dir : MazeGrid::DIRECTIONS)
	{
		const int next = _grid->Neighbor(cell, dir);
		if (next >= 0 && !_inMaze[next]) options[count++] = dir;
	}

	if (count > 0)
	{
		const Direction dir = options[random(count)];
		const int next = _grid->Neighbor(cell, dir);
		_grid->Carve(cell, dir);
		AddToMaze(next);
		_stack.push_back(next);
	}
	else
	{
		_stack.pop_back();
	}

	if (_stack.empty()) _done = true;
}

// Wilson: random walk from a cell outside the maze until it hits the maze, then carve the
// walk without its loops. Uniform spanning tree, so there is no bias in the shape of the maze.
void MazeGenerator::StepWilson()
{
	if (_walker < 0)
	{
		_walkStart = _outside[random((long)_outside.size())];
		_walker = _walkStart;
		return;
	}

	int dirIndex;
	int next;
	do
	{
		dirIndex = random(4);
		next = _grid->Neighbor(_walker, MazeGrid::DIRECTIONS[dirIndex]);
	} while (next < 0);

	// Overwriting the exit direction is what erases a loop when the walk crosses itself
	_exitDir[_walker] = dirIndex;
	_walker = next;

	if (!_inMaze[next]) return;

	// Hit the maze: carve the loop-erased walk
	int cell = _walkStart;
	while (!_inMaze[cell])
	{
		const Direction dir = MazeGrid::DIRECTIONS[_exitDir[cell]];
		_grid->Carve(cell, dir);
		AddToMaze(cell);
		cell = _grid->Neighbor(cell, dir);
	}

	_walker = -1;
	if (_outside.empty()) _done = true;
}

void MazeGenerator::GetStates(std::vector<CellState>& states) const
{
	const int count = _grid->Count();
	states.resize(count);
	for (int i = 0; i < count; i++) states[i] = _inMaze[i] ? CellState::Carved : CellState::Rock;
	if (_done) return;

	if (_algorithm == MazeAlgorithm::Backtracker)
	{
		for (int cell : _stack) states[cell] = CellState::Active;
		states[_stack.back()] = CellState::Head;
	}
	else if (_walker >= 0)
	{
		// Loop-erased walk, from its start to the walker
		int cell = _walkStart;
		for (int i = 0; cell != _walker && i < count; i++)
		{
			states[cell] = CellState::Active;
			cell = _grid->Neighbor(cell, MazeGrid::DIRECTIONS[_exitDir[cell]]);
		}
		states[_walker] = CellState::Head;
	}
}
