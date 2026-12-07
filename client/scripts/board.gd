extends Control

const BOARD_WIDTH: int = 16
const BOARD_HEIGHT: int = 16

const LIGHT_TILE_COLOR: Color = Color("#354354")
const DARK_TILE_COLOR: Color = Color("#293548")
const GRID_COLOR: Color = Color("#141922")
const WALL_COLOR: Color = Color("#10151C")
const WALL_BORDER_COLOR: Color = Color("b7d3f7ff")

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

func draw_board() -> void:
	for y in range(BOARD_HEIGHT):
		for x in range(BOARD_WIDTH):
			draw_tile(x, y)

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

func server_to_display(x: int, y: int) -> Vector2i:
	if GameState.your_player == 1:
		return Vector2i(BOARD_HEIGHT - 1 - y, x)

	return Vector2i(y, BOARD_WIDTH - 1 - x)

func display_to_server(x: int, y: int) -> Vector2i:
	if GameState.your_player == 1:
		return Vector2i(y, BOARD_HEIGHT - 1 - x)

	return Vector2i(BOARD_WIDTH - 1 - y, x)
