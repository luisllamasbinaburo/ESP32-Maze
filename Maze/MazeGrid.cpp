// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0

#include "MazeGrid.h"

const Direction MazeGrid::DIRECTIONS[4] = { DIR_NORTH, DIR_EAST, DIR_SOUTH, DIR_WEST };

void MazeGrid::Reset(int columns, int rows)
{
	_columns = columns;
	_rows = rows;
	_open.assign(columns * rows, 0);
}

int MazeGrid::Neighbor(int cell, Direction dir) const
{
	const int column = Column(cell);
	const int row = Row(cell);
	switch (dir)
	{
	case DIR_NORTH: return row > 0 ? cell - _columns : -1;
	case DIR_SOUTH: return row < _rows - 1 ? cell + _columns : -1;
	case DIR_EAST: return column < _columns - 1 ? cell + 1 : -1;
	case DIR_WEST: return column > 0 ? cell - 1 : -1;
	}
	return -1;
}

bool MazeGrid::HasWall(int column, int row, Direction dir) const
{
	if (column < 0 || row < 0 || column >= _columns || row >= _rows) return true;
	return !IsOpen(Index(column, row), dir);
}

void MazeGrid::Carve(int cell, Direction dir)
{
	const int next = Neighbor(cell, dir);
	if (next < 0) return;
	_open[cell] |= dir;
	_open[next] |= Opposite(dir);
}

void MazeGrid::Distances(int from, std::vector<int>& distances) const
{
	distances.assign(Count(), -1);
	std::vector<int> queue;
	queue.reserve(Count());
	queue.push_back(from);
	distances[from] = 0;

	for (size_t head = 0; head < queue.size(); head++)
	{
		const int cell = queue[head];
		for (Direction dir : DIRECTIONS)
		{
			if (!IsOpen(cell, dir)) continue;
			const int next = Neighbor(cell, dir);
			if (distances[next] >= 0) continue;
			distances[next] = distances[cell] + 1;
			queue.push_back(next);
		}
	}
}

int MazeGrid::FarthestFrom(int from) const
{
	std::vector<int> distances;
	Distances(from, distances);
	int farthest = from;
	for (int i = 0; i < Count(); i++)
		if (distances[i] > distances[farthest]) farthest = i;
	return farthest;
}

std::vector<int> MazeGrid::Path(int from, int to) const
{
	// Walk back from 'to', always to a neighbour one step closer to 'from'
	std::vector<int> distances;
	Distances(from, distances);

	std::vector<int> path;
	if (distances[to] < 0) return path;

	int cell = to;
	path.push_back(cell);
	while (cell != from)
	{
		for (Direction dir : DIRECTIONS)
		{
			if (!IsOpen(cell, dir)) continue;
			const int next = Neighbor(cell, dir);
			if (distances[next] == distances[cell] - 1)
			{
				cell = next;
				break;
			}
		}
		path.push_back(cell);
	}

	std::vector<int> forward(path.rbegin(), path.rend());
	return forward;
}

Direction MazeGrid::Opposite(Direction dir)
{
	switch (dir)
	{
	case DIR_NORTH: return DIR_SOUTH;
	case DIR_SOUTH: return DIR_NORTH;
	case DIR_EAST: return DIR_WEST;
	default: return DIR_EAST;
	}
}
