extends Node

signal state_updated

const BOARD_WIDTH: int = 16
const BOARD_HEIGHT: int = 16
const TEAM_SIZE: int = 3
const MAX_PLAYERS: int = 2
const ACTION_POINTS_PER_TURN: int = 6

enum RoomStatus {
	ROOM_WAITING,
	ROOM_SELECTING,
	ROOM_PLAYING,
	ROOM_FINISHED
}

enum GameStatus {
	GAME_WAITING,
	GAME_ACTIVE,
	GAME_FINISHED
}

enum TileType {
	TILE_EMPTY,
	TILE_WALL
}

enum CharacterType {
	CHARACTER_ROCK,
	CHARACTER_CLOUD,
	CHARACTER_DODGEBALL,
	CHARACTER_WYTHEGUY,
	CHARACTER_ZOMBIE
}

var room_code: String = ""
var room_status: int = RoomStatus.ROOM_WAITING
var game_status: int = GameStatus.GAME_WAITING

var your_player: int = -1
var current_player: int = -1
var action_points: int = 0
var winner: int = -1

var team_ready: Array[bool] = [false, false]
var board: Array = []
var characters: Array[Dictionary] = []

var test_team_submitted: bool = false

func _ready() -> void:
	reset()
	NetworkManager.game_state_received.connect(_on_game_state_received)
	NetworkManager.room_left.connect(clear_state)
	NetworkManager.disconnected_from_server.connect(clear_state)
	NetworkManager.connection_failed.connect(clear_state)

func parse_state(lines: PackedStringArray) -> void:
	reset()

	var i: int = 0

	while i < lines.size():
		var parts: PackedStringArray = lines[i].split(" ", false)

		if parts.is_empty():
			i += 1
			continue

		match parts[0]:
			"ROOM":
				room_code = parts[1]

			"ROOM_STATUS":
				room_status = parts[1].to_int()

			"GAME_STATUS":
				game_status = parts[1].to_int()

			"YOUR_PLAYER":
				your_player = parts[1].to_int()

			"CURRENT_PLAYER":
				current_player = parts[1].to_int()

			"ACTION_POINTS":
				action_points = parts[1].to_int()

			"WINNER":
				winner = parts[1].to_int()

			"TEAM_READY":
				var player_index: int = parts[1].to_int()
				team_ready[player_index] = parts[2].to_int() == 1

			"BOARD":
				i = parse_board(lines, i)

			"CHARACTER":
				parse_character(parts)

			_:
				print("Unknown state field: ", parts[0])

		i += 1

	state_updated.emit()

func parse_board(lines: PackedStringArray, index: int) -> int:
	var dimensions: PackedStringArray = lines[index].split(" ", false)

	var width: int = dimensions[1].to_int()
	var height: int = dimensions[2].to_int()

	if width != BOARD_WIDTH or height != BOARD_HEIGHT:
		push_error("Invalid board dimensions")
		return index

	if index + height >= lines.size():
		push_error("Incomplete board data")
		return index

	for y in range(height):
		var row: String = lines[index + 1 + y]

		if row.length() != width:
			push_error("Invalid board row")
			return index

		for x in range(width):
			board[y][x] = row[x].to_int()

	return index + height

func parse_character(parts: PackedStringArray) -> void:
	if parts.size() != 16:
		push_error("Invalid character data")
		return

	var character: Dictionary = {
		"player": parts[1].to_int(),
		"slot": parts[2].to_int(),
		"type": parts[3].to_int(),
		"x": parts[4].to_int(),
		"y": parts[5].to_int(),
		"health": parts[6].to_int(),
		"max_health": parts[7].to_int(),
		"armor": parts[8].to_int(),
		"movement_range": parts[9].to_int(),
		"attack_range": parts[10].to_int(),
		"attack_damage": parts[11].to_int(),
		"selected": parts[12].to_int() == 1,
		"alive": parts[13].to_int() == 1,
		"has_moved": parts[14].to_int() == 1,
		"has_attacked": parts[15].to_int() == 1
	}

	characters.append(character)

func _on_game_state_received(lines: PackedStringArray) -> void:
	parse_state(lines)

func clear_state() -> void:
	reset()
	state_updated.emit()

func reset() -> void:
	room_code = ""
	room_status = RoomStatus.ROOM_WAITING
	game_status = GameStatus.GAME_WAITING

	your_player = -1
	current_player = -1
	action_points = 0
	winner = -1

	team_ready = [false, false]

	characters.clear()
	board.clear()

	for y in range(BOARD_HEIGHT):
		var row: Array[int] = []

		row.resize(BOARD_WIDTH)
		row.fill(TileType.TILE_EMPTY)

		board.append(row)

func is_your_turn() -> bool:
	return (
		game_status == GameStatus.GAME_ACTIVE
		and your_player != -1
		and current_player == your_player
	)

func board_in_bounds(x: int, y: int) -> bool:
	return (
		x >= 0 and x < BOARD_WIDTH
		and y >= 0 and y < BOARD_HEIGHT
	)

func get_character(player_index: int, character_index: int) -> Dictionary:
	for character in characters:
		if character["player"] == player_index and character["slot"] == character_index:
			return character

	return {}

func print_state() -> void:
	print("--- GAME STATE ---")
	print("Room code: ", room_code)
	print("Room status: ", room_status)
	print("Game status: ", game_status)
	print("Your player: ", your_player)
	print("Current player: ", current_player)
	print("Action points: ", action_points)
	print("Winner: ", winner)
	print("Team ready: ", team_ready)
	print("Is your turn: ", is_your_turn())
	print("Characters: ", characters.size())

	print("--- BOARD ---")

	for y in range(BOARD_HEIGHT):
		var row: String = ""

		for x in range(BOARD_WIDTH):
			row += str(board[y][x])

		print(row)

	print("--- CHARACTERS ---")

	for character in characters:
		print(character)

	print("--- END GAME STATE ---")	

func get_character_at(x: int, y: int) -> Dictionary:
	for character in characters:
		if not character["alive"]:
			continue

		if character["x"] == x and character["y"] == y:
			return character

	return {}
