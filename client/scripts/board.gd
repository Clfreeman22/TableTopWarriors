extends Control

signal tile_clicked(position: Vector2i)

const BOARD_WIDTH: int = 16
const BOARD_HEIGHT: int = 16

const LIGHT_TILE_COLOR: Color = Color("#354354")
const DARK_TILE_COLOR: Color = Color("#293548")
const GRID_COLOR: Color = Color("#141922")
const WALL_COLOR: Color = Color("#10151C")
const WALL_BORDER_COLOR: Color = Color("b7d3f7ff")
const FRIENDLY_COLOR: Color = Color("#315F91")
const FRIENDLY_BORDER_COLOR: Color = Color("#91BDF2")
const ENEMY_COLOR: Color = Color("#913F43")
const ENEMY_BORDER_COLOR: Color = Color("#F2A0A0")
const SELECTED_COLOR: Color = Color("#D6B36A")
const MOVE_HIGHLIGHT_COLOR: Color = Color("#6EB88B")
const ATTACK_HIGHLIGHT_COLOR: Color = Color("#EF4444")

const CHARACTER_INITIALS: Array[String] = [
	"R",
	"C",
	"P",
	"W",
	"Z"
]

var selected_slot: int = -1

var reachable_tiles: Array[Vector2i] = []
var attackable_tiles: Array[Vector2i] = []
var tile_size: float = 40.0
var board_offset: Vector2 = Vector2.ZERO

func _ready() -> void:
	resized.connect(_on_resized)
	GameState.state_updated.connect(_on_state_updated)

	update_board_dimensions()

func _on_resized() -> void:
	update_board_dimensions()

func _on_state_updated() -> void:
	queue_redraw()

func set_reachable_tiles(tiles: Array[Vector2i]) -> void:
	reachable_tiles = tiles
	queue_redraw()

func clear_reachable_tiles() -> void:
	reachable_tiles.clear()
	queue_redraw()

func draw_movement_highlights() -> void:
	for tile in reachable_tiles:
		var display_position: Vector2i = server_to_display(
			tile.x,
			tile.y
		)

		var tile_position: Vector2 = board_offset + Vector2(
			display_position.x * tile_size,
			display_position.y * tile_size
		)

		var tile_rect: Rect2 = Rect2(
			tile_position,
			Vector2(tile_size, tile_size)
		)

		var highlight_color: Color = MOVE_HIGHLIGHT_COLOR
		highlight_color.a = 0.35

		draw_rect(
			tile_rect.grow(-1),
			highlight_color
		)

		draw_circle(
			tile_rect.get_center(),
			tile_size * 0.10,
			MOVE_HIGHLIGHT_COLOR
		)

func update_board_dimensions() -> void:
	tile_size = floor(min(
		size.x / BOARD_WIDTH,
		size.y / BOARD_HEIGHT
	))

	var board_size: Vector2 = Vector2(
		BOARD_WIDTH * tile_size,
		BOARD_HEIGHT * tile_size
	)

	board_offset = (size - board_size) / 2.0

	queue_redraw()

func _draw() -> void:
	draw_board()
	draw_movement_highlights()
	draw_attack_highlights()
	draw_characters()

func draw_board() -> void:
	for y in range(BOARD_HEIGHT):
		for x in range(BOARD_WIDTH):
			draw_tile(x, y)

func draw_characters() -> void:
	for character in GameState.characters:
		if character["alive"]:
			draw_character(character)

func draw_character(character: Dictionary) -> void:
	var display_position: Vector2i = server_to_display(
		character["x"],
		character["y"]
	)

	var center: Vector2 = board_offset + Vector2(
		(display_position.x + 0.5) * tile_size,
		(display_position.y + 0.5) * tile_size
	)

	var radius: float = tile_size * 0.36

	var friendly: bool = (
		character["player"] == GameState.your_player
	)

	var fill_color: Color = FRIENDLY_COLOR if friendly else ENEMY_COLOR
	var border_color: Color = FRIENDLY_BORDER_COLOR if friendly else ENEMY_BORDER_COLOR

	draw_circle(center, radius, fill_color)

	draw_arc(
		center,
		radius,
		0.0,
		TAU,
		32,
		border_color,
		2.0,
		true
	)

	draw_character_initial(character, center)
	draw_character_health(character, center)

	if friendly and character["slot"] == selected_slot:
		draw_selection_outline(center)

func draw_character_initial(character: Dictionary, center: Vector2) -> void:
	var initial: String = CHARACTER_INITIALS[character["type"]]

	var font: Font = get_theme_default_font()
	var font_size: int = int(tile_size * 0.45)

	var text_size: Vector2 = font.get_string_size(
		initial,
		HORIZONTAL_ALIGNMENT_LEFT,
		-1,
		font_size
	)

	var text_position: Vector2 = center + Vector2(
		-text_size.x / 2.0,
		(font.get_ascent(font_size) - font.get_descent(font_size)) / 2.0
	)

	draw_string(
		font,
		text_position,
		initial,
		HORIZONTAL_ALIGNMENT_LEFT,
		-1,
		font_size,
		Color.WHITE
	)

func draw_character_health(character: Dictionary, center: Vector2) -> void:
	var bar_width: float = tile_size * 0.75
	var bar_height: float = tile_size * 0.08

	var health_ratio: float = (
		float(character["health"]) /
		float(character["max_health"])
	)

	var bar_position: Vector2 = center + Vector2(
		-bar_width / 2.0,
		tile_size * 0.38
	)

	var background_rect: Rect2 = Rect2(
		bar_position,
		Vector2(bar_width, bar_height)
	)

	draw_rect(background_rect, Color("#141922"))

	var health_color: Color = Color("#6EB88B")

	if float(character["health"]) <= 25:
		health_color = Color("#EF4444")
	elif health_ratio <= 0.5:
		health_color = Color("#D6B36A")

	var health_rect: Rect2 = Rect2(
		bar_position,
		Vector2(bar_width * health_ratio, bar_height)
	)

	draw_rect(health_rect, health_color)

func draw_selection_outline(center: Vector2) -> void:
	var outline_size: float = tile_size * 0.90

	var outline_rect: Rect2 = Rect2(
		center - Vector2(outline_size, outline_size) / 2.0,
		Vector2(outline_size, outline_size)
	)

	draw_rect(
		outline_rect,
		SELECTED_COLOR,
		false,
		2.0
	)

func set_selected_warrior(slot: int) -> void:
	selected_slot = slot
	queue_redraw()

func draw_tile(x: int, y: int) -> void:
	var display_position: Vector2i = server_to_display(x, y)

	var tile_position: Vector2 = board_offset + Vector2(
		display_position.x * tile_size,
		display_position.y * tile_size
	)

	var tile_rect: Rect2 = Rect2(
		tile_position,
		Vector2(tile_size, tile_size)
	)

	var tile_color: Color = LIGHT_TILE_COLOR

	if (display_position.x + display_position.y) % 2 != 0:
		tile_color = DARK_TILE_COLOR

	draw_rect(tile_rect, tile_color)

	if GameState.board[y][x] == GameState.TileType.TILE_WALL:
		draw_rect(tile_rect, WALL_COLOR)
		draw_rect(tile_rect.grow(-2), WALL_BORDER_COLOR, false, 2.0)

	draw_rect(tile_rect, GRID_COLOR, false, 1.0)

func is_reachable_tile(tile_position: Vector2i) -> bool:
	return reachable_tiles.has(tile_position)

func set_attackable_tiles(tiles: Array[Vector2i]) -> void:
	attackable_tiles = tiles
	queue_redraw()

func clear_attackable_tiles() -> void:
	attackable_tiles.clear()
	queue_redraw()

func is_attackable_tile(tile_position: Vector2i) -> bool:
	return attackable_tiles.has(tile_position)

func draw_attack_highlights() -> void:
	for tile in attackable_tiles:
		var display_position: Vector2i = server_to_display(
			tile.x,
			tile.y
		)

		var tile_position: Vector2 = board_offset + Vector2(
			display_position.x * tile_size,
			display_position.y * tile_size
		)

		var tile_rect: Rect2 = Rect2(
			tile_position,
			Vector2(tile_size, tile_size)
		)

		var highlight_color: Color = ATTACK_HIGHLIGHT_COLOR
		highlight_color.a = 0.25

		draw_rect(tile_rect.grow(-1), highlight_color)

		draw_rect(
			tile_rect.grow(-2),
			ATTACK_HIGHLIGHT_COLOR,
			false,
			3.0
		)

func mouse_to_tile(mouse_position: Vector2) -> Vector2i:
	if tile_size <= 0:
		return Vector2i(-1, -1)

	var local_position: Vector2 = mouse_position - board_offset

	var tile_x: int = int(floor(local_position.x / tile_size))
	var tile_y: int = int(floor(local_position.y / tile_size))

	if tile_x < 0 or tile_x >= BOARD_WIDTH:
		return Vector2i(-1, -1)

	if tile_y < 0 or tile_y >= BOARD_HEIGHT:
		return Vector2i(-1, -1)

	return display_to_server(tile_x, tile_y)

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_LEFT and event.pressed:

			var tile: Vector2i = mouse_to_tile(event.position)

			if tile == Vector2i(-1, -1):
				return

			tile_clicked.emit(tile)
			accept_event()

func server_to_display(x: int, y: int) -> Vector2i:
	if GameState.your_player == 1:
		return Vector2i(BOARD_HEIGHT - 1 - y, x)

	return Vector2i(y, BOARD_WIDTH - 1 - x)

func display_to_server(x: int, y: int) -> Vector2i:
	if GameState.your_player == 1:
		return Vector2i(y, BOARD_HEIGHT - 1 - x)

	return Vector2i(BOARD_WIDTH - 1 - y, x)
