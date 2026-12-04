// ESP32-Maze - Copyright (c) 2020-2026 Luis Llamas (www.luisllamas.es) - AGPL-3.0
//
// A ball rolling through the maze under the gravity measured by the IMU.
// Positions are in cell units: cell (c, r) spans [c, c + 1] x [r, r + 1].

#pragma once

#include "MazeGrid.h"

class MazeBall
{
public:
	static constexpr float RADIUS = 0.28f;        // cells
	static constexpr float ACCELERATION = 30.0f;  // cells/s^2 per g of tilt
	static constexpr float MAX_SPEED = 7.0f;      // cells/s
	static constexpr float FRICTION = 1.2f;       // 1/s, rolling resistance
	static constexpr float BOUNCE = 0.35f;        // fraction of the speed kept when hitting a wall
	static constexpr float DEAD_ZONE = 0.03f;     // g, ignores a device lying almost flat

	// Places the ball, stopped, at the centre of a cell
	void Reset(const MazeGrid& grid, int cell);

	// gx, gy: gravity along the screen axes, in g. dt in seconds (keep it small, about 10 ms)
	void Step(const MazeGrid& grid, float gx, float gy, float dt);

	float X() const { return _x; }
	float Y() const { return _y; }
	int Cell(const MazeGrid& grid) const;

private:
	void CollideSegment(float x0, float y0, float x1, float y1);

	float _x = 0.5f;
	float _y = 0.5f;
	float _vx = 0;
	float _vy = 0;
};
