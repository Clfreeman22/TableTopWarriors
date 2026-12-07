class_name Pathfinding
extends RefCounted

const DIRECTIONS: Array[Vector2i] = [
	Vector2i(0, -1),
	Vector2i(0, 1),
	Vector2i(-1, 0),
	Vector2i(1, 0)
]


static func is_walkable(position: Vector2i) -> bool:
	if not GameState.board_in_bounds(position.x, position.y):
		return false

	if GameState.board[position.y][position.x] == GameState.TileType.TILE_WALL:
		return false

	if not GameState.get_character_at(position.x, position.y).is_empty():
		return false

	return true


static func get_reachable_tiles(
	start: Vector2i,
	movement_range: int
) -> Array[Vector2i]:

	var reachable: Array[Vector2i] = []
	var queue: Array[Vector2i] = [start]
	var distances: Dictionary = {start: 0}

	var front: int = 0

	while front < queue.size():
		var current: Vector2i = queue[front]
		front += 1

		var distance: int = distances[current]

		if distance >= movement_range:
			continue

		for direction in DIRECTIONS:
			var neighbor: Vector2i = current + direction

			if distances.has(neighbor):
				continue

			if not is_walkable(neighbor):
				continue

			distances[neighbor] = distance + 1

			queue.append(neighbor)
			reachable.append(neighbor)

	return reachable
