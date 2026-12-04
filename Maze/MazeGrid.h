// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0
//
// Rectangular grid of cells. Every cell stores which of its four sides are open (a passage)
// instead of storing walls, so a fresh grid is all walls and generating a maze means carving.

#pragma once

#include <stdint.h>
#include <vector>

enum Direction : uint8_t
{
	DIR_NORTH = 1,
	DIR_EAST = 2,
	DIR_SOUTH = 4,
	DIR_WEST = 8,
};

class MazeGrid
{
public:
	static const Direction DIRECTIONS[4];

	// Resizes the grid and closes every wall
	void Reset(int columns, int rows);

	int Columns() const { return _columns; }
	int Rows() const { return _rows; }
	int Count() const { return _columns * _rows; }

	int Index(int column, int row) const { return row * _columns + column; }
	int Column(int cell) const { return cell % _columns; }
	int Row(int cell) const { return cell / _columns; }

	// Neighbouring cell in that direction, or -1 outside the grid
	int Neighbor(int cell, Direction dir) const;

	// The border of the grid is always a wall
	bool HasWall(int column, int row, Direction dir) const;
	bool IsOpen(int cell, Direction dir) const { return (_open[cell] & dir) != 0; }

	// Opens the passage between a cell and its neighbour (on both sides)
	void Carve(int cell, Direction dir);

	// Breadth-first search over the passages. distances[i] = steps from 'from', -1 if unreachable
	void Distances(int from, std::vector<int>& distances) const;

	// Cell with the longest path from 'from'
	int FarthestFrom(int from) const;

	// Cells from 'from' to 'to', both included
	std::vector<int> Path(int from, int to) const;

	static Direction Opposite(Direction dir);

private:
	int _columns = 0;
	int _rows = 0;
	std::vector<uint8_t> _open;
};
