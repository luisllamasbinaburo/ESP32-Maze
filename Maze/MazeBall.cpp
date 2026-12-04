// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0

#include <math.h>

#include "MazeBall.h"

static float Clamp(float value, float low, float high)
{
	return value < low ? low : (value > high ? high : value);
}

void MazeBall::Reset(const MazeGrid& grid, int cell)
{
	_x = grid.Column(cell) + 0.5f;
	_y = grid.Row(cell) + 0.5f;
	_vx = 0;
	_vy = 0;
}

int MazeBall::Cell(const MazeGrid& grid) const
{
	const int column = (int)Clamp(floorf(_x), 0, grid.Columns() - 1);
	const int row = (int)Clamp(floorf(_y), 0, grid.Rows() - 1);
	return grid.Index(column, row);
}

void MazeBall::Step(const MazeGrid& grid, float gx, float gy, float dt)
{
	if (fabsf(gx) < DEAD_ZONE) gx = 0;
	if (fabsf(gy) < DEAD_ZONE) gy = 0;

	_vx += gx * ACCELERATION * dt;
	_vy += gy * ACCELERATION * dt;

	const float damping = 1 - FRICTION * dt;
	_vx *= damping;
	_vy *= damping;

	const float speed = sqrtf(_vx * _vx + _vy * _vy);
	if (speed > MAX_SPEED)
	{
		_vx *= MAX_SPEED / speed;
		_vy *= MAX_SPEED / speed;
	}

	_x += _vx * dt;
	_y += _vy * dt;

	// The walls are segments on the grid lines. Only the cells around the ball can touch it,
	// and checking every wall as a segment (not as a cell boundary) also handles the wall ends.
	// Two passes settle the ball in corners, where pushing out of one wall can push into another.
	const int column = (int)floorf(_x);
	const int row = (int)floorf(_y);
	for (int pass = 0; pass < 2; pass++)
		for (int r = row - 1; r <= row + 1; r++)
			for (int c = column - 1; c <= column + 1; c++)
			{
				if (c < 0 || r < 0 || c >= grid.Columns() || r >= grid.Rows()) continue;
				if (grid.HasWall(c, r, DIR_NORTH)) CollideSegment(c, r, c + 1, r);
				if (grid.HasWall(c, r, DIR_SOUTH)) CollideSegment(c, r + 1, c + 1, r + 1);
				if (grid.HasWall(c, r, DIR_WEST)) CollideSegment(c, r, c, r + 1);
				if (grid.HasWall(c, r, DIR_EAST)) CollideSegment(c + 1, r, c + 1, r + 1);
			}

	// Safety net: never leave the maze, whatever happens above
	_x = Clamp(_x, RADIUS, grid.Columns() - RADIUS);
	_y = Clamp(_y, RADIUS, grid.Rows() - RADIUS);
}

void MazeBall::CollideSegment(float x0, float y0, float x1, float y1)
{
	// Closest point of the segment to the ball centre
	const float sx = x1 - x0, sy = y1 - y0;
	const float t = Clamp(((_x - x0) * sx + (_y - y0) * sy) / (sx * sx + sy * sy), 0, 1);
	const float dx = _x - (x0 + t * sx);
	const float dy = _y - (y0 + t * sy);
	const float distance2 = dx * dx + dy * dy;
	if (distance2 >= RADIUS * RADIUS || distance2 < 1e-12f) return;

	// Push the ball out along the normal and reflect the normal speed, losing some of it
	const float distance = sqrtf(distance2);
	const float nx = dx / distance, ny = dy / distance;
	_x += nx * (RADIUS - distance);
	_y += ny * (RADIUS - distance);

	const float normalSpeed = _vx * nx + _vy * ny;
	if (normalSpeed < 0)
	{
		_vx -= (1 + BOUNCE) * normalSpeed * nx;
		_vy -= (1 + BOUNCE) * normalSpeed * ny;
	}
}
