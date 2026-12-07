class_name Combat
extends RefCounted

static func has_line_of_sight(start: Vector2i, target: Vector2i) -> bool:
	if start == target:
		return false

	if start.x != target.x and start.y != target.y:
		return false

	var direction: Vector2i = Vector2i(
		signi(target.x - start.x),
		signi(target.y - start.y)
	)

	var current: Vector2i = start + direction

	while current != target:
		if not GameState.board_in_bounds(current.x, current.y):
			return false

		if GameState.board[current.y][current.x] == GameState.TileType.TILE_WALL:
			return false

		if not GameState.get_character_at(current.x, current.y).is_empty():
			return false

		current += direction

	return true

static func can_attack(attacker: Dictionary, target: Dictionary) -> bool:

	if attacker.is_empty() or target.is_empty():
		return false

	if not attacker["alive"] or not target["alive"]:
		return false

	if attacker["player"] == target["player"]:
		return false

	var start: Vector2i = Vector2i(
		attacker["x"],
		attacker["y"]
	)

	var destination: Vector2i = Vector2i(
		target["x"],
		target["y"]
	)

	var distance: int = (
		absi(destination.x - start.x)
		+ absi(destination.y - start.y)
	)

	if distance > attacker["attack_range"]:
		return false

	return has_line_of_sight(start, destination)

static func get_attackable_tiles(attacker: Dictionary) -> Array[Vector2i]:

	var targets: Array[Vector2i] = []

	for character in GameState.characters:
		if can_attack(attacker, character):
			targets.append(
				Vector2i(character["x"], character["y"])
			)

	return targets
