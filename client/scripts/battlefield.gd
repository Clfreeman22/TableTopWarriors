extends Control

const CHARACTER_NAMES: Array[String] = [
	"Rock",
	"Cloud",
	"Patches",
	"WytheGuy",
	"Zombie Bill"
]

const GREEN_COLOR: Color = Color("#6EB88B")
const RED_COLOR: Color = Color("#EF4444")
const GOLD_COLOR: Color = Color("#D6B36A")
const GRAY_COLOR: Color = Color("#9CA3AF")
const EMPTY_AP_COLOR: Color = Color("#293548")

enum ActionMode {
	NONE,
	MOVE,
	ATTACK,
	END_TURN
}

var selected_slot: int = -1
var previous_player: int = -1
var action_mode: ActionMode = ActionMode.NONE
var action_pending: bool = false
var awaiting_state_update: bool = false
var pending_action: ActionMode = ActionMode.NONE
var result_displayed: bool = false
var leaving_battle: bool = false

@onready var main_container: VBoxContainer = $MainMargin/MainContainer
@onready var header_container: HBoxContainer = main_container.get_node("HeaderContainer")
@onready var gameplay_container: HBoxContainer = main_container.get_node("GameplayContainer")

# Header
@onready var room_code_label: Label = header_container.get_node("TitleContainer/RoomCodeLabel")
@onready var turn_label: Label = header_container.get_node("TurnPanel/TurnLabel")
@onready var action_points_label: Label = header_container.get_node("ActionPointsContainer/ActionPointsLabel")
@onready var ap_indicators: HBoxContainer = header_container.get_node("ActionPointsContainer/APIndicators")

# Board
@onready var board = gameplay_container.get_node("BoardPanel/Board")

# Sidebar
@onready var sidebar_container: VBoxContainer = gameplay_container.get_node("SidebarPanel/SidebarContainer")
@onready var team_container: VBoxContainer = sidebar_container.get_node("TeamContainer")
@onready var selected_warrior_label: Label = sidebar_container.get_node("SelectedWarriorLabel")

# Statistics
@onready var stats_container: GridContainer = sidebar_container.get_node("StatsContainer")
@onready var health_value_label: Label = stats_container.get_node("HealthValueLabel")
@onready var armor_value_label: Label = stats_container.get_node("ArmorValueLabel")
@onready var movement_value_label: Label = stats_container.get_node("MovementValueLabel")
@onready var attack_range_value_label: Label = stats_container.get_node("AttackRangeValueLabel")
@onready var damage_value_label: Label = stats_container.get_node("DamageValueLabel")

# Gameplay buttons
@onready var action_container: VBoxContainer = sidebar_container.get_node("ActionContainer")
@onready var move_button: Button = action_container.get_node("MoveBtn")
@onready var attack_button: Button = action_container.get_node("AttackBtn")
@onready var end_turn_button: Button = action_container.get_node("EndTurnBtn")
@onready var leave_battle_button: Button = action_container.get_node("LeaveBattleBtn")
@onready var status_label: Label = sidebar_container.get_node("StatusLabel")

# Battle results
@onready var result_overlay: ColorRect = $ResultOverlay
@onready var result_container: VBoxContainer = (result_overlay.get_node("CenterContainer/ResultPanel/ResultContainer"))
@onready var result_title_label: Label = (result_container.get_node("ResultTitleLabel"))
@onready var result_message_label: Label = (result_container.get_node("ResultMessageLabel"))
@onready var return_to_menu_button: Button = (result_container.get_node("ReturnToMenuBtn"))
@onready var leave_battle_dialog: ConfirmationDialog = ($LeaveBattleDialog)

func _ready() -> void:
	GameState.state_updated.connect(_on_state_updated)

	for card in team_container.get_children():
		card.warrior_selected.connect(_on_warrior_selected)

	board.tile_clicked.connect(_on_tile_clicked)

	move_button.toggled.connect(_on_move_toggled)
	attack_button.toggled.connect(_on_attack_toggled)
	end_turn_button.pressed.connect(_on_end_turn_pressed)

	leave_battle_button.pressed.connect(
		_on_leave_battle_pressed
	)

	leave_battle_dialog.confirmed.connect(
		_on_leave_battle_confirmed
	)

	return_to_menu_button.pressed.connect(
		_on_return_to_menu_pressed
	)

	NetworkManager.move_success.connect(_on_move_success)
	NetworkManager.attack_success.connect(_on_attack_success)
	NetworkManager.turn_ended.connect(_on_turn_ended)
	NetworkManager.match_finished.connect(_on_match_finished)
	NetworkManager.server_error.connect(_on_server_error)

	NetworkManager.room_left.connect(_on_room_left)

	NetworkManager.disconnected_from_server.connect(
		_on_disconnected
	)

	result_overlay.hide()

	update_interface()

func update_interface() -> void:
	update_header()
	update_selected_warrior()
	update_team_cards()
	update_action_buttons()

	board.set_selected_warrior(selected_slot)

	if GameState.game_status == GameState.GameStatus.GAME_FINISHED:
		show_battle_result()
		return

	update_turn_status()

	if action_mode == ActionMode.MOVE:
		update_movement_highlights()

	elif action_mode == ActionMode.ATTACK:
		update_attack_highlights()

func update_header() -> void:
	room_code_label.text = "Room: " + NetworkManager.room_code

	if GameState.game_status == GameState.GameStatus.GAME_FINISHED:
		turn_label.text = "Battle Finished"
		turn_label.add_theme_color_override("font_color", GOLD_COLOR)

	elif GameState.game_status != GameState.GameStatus.GAME_ACTIVE:
		turn_label.text = "Waiting for Battle"
		turn_label.add_theme_color_override("font_color", GRAY_COLOR)

	elif GameState.is_your_turn():
		turn_label.text = "Your Turn"
		turn_label.add_theme_color_override("font_color", GREEN_COLOR)

	else:
		turn_label.text = "Opponent's Turn"
		turn_label.add_theme_color_override("font_color", RED_COLOR)

	action_points_label.text = "Action Points: %d/%d" % [
		GameState.action_points,
		GameState.ACTION_POINTS_PER_TURN
	]

	for i in range(ap_indicators.get_child_count()):
		var indicator: ColorRect = ap_indicators.get_child(i)

		if i < GameState.action_points:
			indicator.color = GOLD_COLOR
		else:
			indicator.color = EMPTY_AP_COLOR

func update_team_cards() -> void:
	if GameState.your_player < 0:
		return

	for i in range(team_container.get_child_count()):
		var card = team_container.get_child(i)

		var character: Dictionary = GameState.get_character(
			GameState.your_player,
			i
		)

		if not character.is_empty():
			card.update_card(character)
			card.set_selected(i == selected_slot)

func _on_warrior_selected(slot: int) -> void:
	select_warrior(slot)

func _on_tile_clicked(tile_position: Vector2i) -> void:
	if action_pending:
		return

	var character: Dictionary = GameState.get_character_at(
		tile_position.x,
		tile_position.y
	)

	if not character.is_empty():
		if character["player"] == GameState.your_player:
			select_warrior(character["slot"])

		elif action_mode == ActionMode.ATTACK:
			attempt_attack(tile_position, character)

		return

	if action_mode == ActionMode.MOVE:
		attempt_move(tile_position)

func attempt_move(tile_position: Vector2i) -> void:
	if action_pending:
		return

	if not GameState.is_your_turn():
		return

	if selected_slot < 0:
		return

	if move_button.disabled:
		return

	if not board.is_reachable_tile(tile_position):
		status_label.text = "Invalid destination."
		return

	action_pending = true
	awaiting_state_update = false
	pending_action = ActionMode.MOVE

	clear_action_mode()
	update_action_buttons()

	status_label.text = "Moving warrior..."

	if not NetworkManager.move_character(
		selected_slot,
		tile_position.x,
		tile_position.y
	):
		action_pending = false
		update_interface()
		pending_action = ActionMode.NONE

		status_label.text = "Failed to send movement request."

func attempt_attack(tile_position: Vector2i, target: Dictionary) -> void:

	if action_pending:
		return

	if not GameState.is_your_turn():
		return

	if selected_slot < 0:
		return

	if attack_button.disabled:
		return

	if not board.is_attackable_tile(tile_position):
		status_label.text = "Invalid attack target."
		return

	action_pending = true
	awaiting_state_update = false
	pending_action = ActionMode.ATTACK

	clear_action_mode()
	update_action_buttons()

	status_label.text = "Attacking enemy..."

	if not NetworkManager.attack_character(
		selected_slot,
		target["slot"]
	):
		action_pending = false
		pending_action = ActionMode.NONE

		update_interface()

		status_label.text = "Failed to send attack request."

func _on_move_toggled(pressed: bool) -> void:
	if pressed:
		if move_button.disabled:
			move_button.set_pressed_no_signal(false)
			return

		action_mode = ActionMode.MOVE

		board.clear_attackable_tiles()

		status_label.text = "Select a destination tile."

		update_movement_highlights()

	elif action_mode == ActionMode.MOVE:
		clear_action_mode()

func _on_move_success() -> void:
	if not action_pending:
		return

	if pending_action != ActionMode.MOVE:
		return

	awaiting_state_update = true

	status_label.text = "Updating battlefield..."

func _on_attack_toggled(pressed: bool) -> void:
	if pressed:
		if attack_button.disabled:
			attack_button.set_pressed_no_signal(false)
			return

		action_mode = ActionMode.ATTACK

		board.clear_reachable_tiles()

		update_attack_highlights()

	elif action_mode == ActionMode.ATTACK:
		clear_action_mode()

func _on_server_error(message: String) -> void:
	if leaving_battle:
		leaving_battle = false

		return_to_menu_button.disabled = false

		update_interface()

		status_label.text = "Server error: " + message

		if result_displayed:
			result_message_label.text = "Server error: " + message

		return

	if not action_pending:
		return

	action_pending = false
	awaiting_state_update = false
	pending_action = ActionMode.NONE

	clear_action_mode()
	update_interface()

	status_label.text = "Server error: " + message

func _on_state_updated() -> void:
	if action_pending and awaiting_state_update:

		var completed_action: ActionMode = pending_action

		action_pending = false
		awaiting_state_update = false
		pending_action = ActionMode.NONE

		update_interface()

		match completed_action:
			ActionMode.MOVE:
				status_label.text = "Warrior moved successfully."

			ActionMode.ATTACK:
				status_label.text = "Attack successful."

			ActionMode.END_TURN:
				status_label.text = "Waiting for opponent..."

		return

	update_interface()

func _on_attack_success() -> void:
	if not action_pending:
		return

	if pending_action != ActionMode.ATTACK:
		return

	awaiting_state_update = true

	status_label.text = "Updating battlefield..."

func _on_match_finished(_winner: int) -> void:
	if action_pending and pending_action == ActionMode.ATTACK:
		awaiting_state_update = true

func _on_end_turn_pressed() -> void:
	if action_pending:
		return

	if not GameState.is_your_turn():
		return

	action_pending = true
	awaiting_state_update = false
	pending_action = ActionMode.END_TURN

	clear_action_mode()
	update_action_buttons()

	status_label.text = "Ending turn..."

	if not NetworkManager.end_turn():
		action_pending = false
		pending_action = ActionMode.NONE

		update_interface()

		status_label.text = "Failed to end turn."

func _on_turn_ended(_current_player: int) -> void:
	if not action_pending:
		return

	if pending_action != ActionMode.END_TURN:
		return

	awaiting_state_update = true

	status_label.text = "Updating battlefield..."

func _on_leave_battle_pressed() -> void:
	if action_pending or leaving_battle:
		return

	if GameState.game_status == GameState.GameStatus.GAME_ACTIVE:
		leave_battle_dialog.popup_centered()
	else:
		leave_battle()

func _on_leave_battle_confirmed() -> void:
	leave_battle()

func _on_return_to_menu_pressed() -> void:
	leave_battle()

func _on_room_left() -> void:
	return_to_main_menu()

func _on_disconnected() -> void:
	action_pending = false
	awaiting_state_update = false
	pending_action = ActionMode.NONE

	leaving_battle = false
	result_displayed = true

	clear_action_mode()

	move_button.disabled = true
	attack_button.disabled = true
	end_turn_button.disabled = true
	leave_battle_button.disabled = true

	return_to_menu_button.disabled = false

	leave_battle_dialog.hide()

	result_title_label.text = "DISCONNECTED"

	result_title_label.add_theme_color_override(
		"font_color",
		GRAY_COLOR
	)

	result_message_label.text = "Connection to the server was lost."

	result_overlay.show()

func return_to_main_menu() -> void:
	get_tree().change_scene_to_file(
		"res://scenes/main_menu.tscn"
	)

func leave_battle() -> void:
	if leaving_battle or action_pending:
		return

	if NetworkManager.room_code.is_empty():
		return_to_main_menu()
		return

	leaving_battle = true

	clear_action_mode()
	update_action_buttons()

	leave_battle_button.disabled = true
	return_to_menu_button.disabled = true

	status_label.text = "Leaving battle..."

	if not NetworkManager.leave_room():
		leaving_battle = false

		leave_battle_button.disabled = false
		return_to_menu_button.disabled = false

		update_interface()

		status_label.text = "Failed to leave battle."

		if result_displayed:
			result_message_label.text = "Failed to leave. Please try again."

func select_warrior(slot: int) -> void:
	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		slot
	)

	if character.is_empty():
		return

	if not character["alive"]:
		return

	selected_slot = slot

	clear_action_mode()

	update_interface()

func update_turn_status() -> void:
	if previous_player == GameState.current_player:
		return

	previous_player = GameState.current_player

	clear_action_mode()

	if GameState.game_status != GameState.GameStatus.GAME_ACTIVE:
		return

	if GameState.is_your_turn():
		status_label.text = "Your turn! Select a warrior or action."
	else:
		status_label.text = "Waiting for opponent..."

func update_selected_warrior() -> void:
	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		selected_slot
	)

	if character.is_empty() or not character["alive"]:
		selected_slot = -1
		clear_selected_warrior()
		return

	selected_warrior_label.text = "Selected: " + CHARACTER_NAMES[
		character["type"]
	]

	health_value_label.text = "%d/%d" % [
		character["health"],
		character["max_health"]
	]

	armor_value_label.text = str(character["armor"])
	movement_value_label.text = str(character["movement_range"])
	attack_range_value_label.text = str(character["attack_range"])
	damage_value_label.text = str(character["attack_damage"])

func update_movement_highlights() -> void:
	if action_mode != ActionMode.MOVE:
		board.clear_reachable_tiles()
		return

	if move_button.disabled:
		clear_action_mode()
		return

	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		selected_slot
	)

	if character.is_empty() or not character["alive"]:
		clear_action_mode()
		return

	var start: Vector2i = Vector2i(
		character["x"],
		character["y"]
	)

	var tiles: Array[Vector2i] = Pathfinding.get_reachable_tiles(
		start,
		character["movement_range"]
	)

	board.set_reachable_tiles(tiles)

func update_attack_highlights() -> void:
	if action_mode != ActionMode.ATTACK:
		board.clear_attackable_tiles()
		return

	if attack_button.disabled:
		clear_action_mode()
		return

	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		selected_slot
	)

	if character.is_empty() or not character["alive"]:
		clear_action_mode()
		return

	var tiles: Array[Vector2i] = Combat.get_attackable_tiles(
		character
	)

	board.set_attackable_tiles(tiles)

	if tiles.is_empty():
		status_label.text = "No enemies within attack range."
	else:
		status_label.text = "Select an enemy to attack."

func clear_selected_warrior() -> void:
	selected_warrior_label.text = "No Warrior Selected"

	health_value_label.text = "--"
	armor_value_label.text = "--"
	movement_value_label.text = "--"
	attack_range_value_label.text = "--"
	damage_value_label.text = "--"

	clear_action_mode()

func update_action_buttons() -> void:
	var can_act: bool = (
	GameState.is_your_turn()
	and not action_pending
	and not leaving_battle
	and not result_displayed)

	end_turn_button.disabled = not can_act
	leave_battle_button.disabled = (
	action_pending
	or leaving_battle
	or result_displayed)

	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		selected_slot
	)

	if not can_act or character.is_empty() or not character["alive"]:
		move_button.disabled = true
		attack_button.disabled = true
		return

	move_button.disabled = (
		character["has_moved"]
		or GameState.action_points < 1
	)

	attack_button.disabled = (
		character["has_attacked"]
		or GameState.action_points < 2
	)

func clear_action_mode() -> void:
	action_mode = ActionMode.NONE

	move_button.set_pressed_no_signal(false)
	attack_button.set_pressed_no_signal(false)

	board.clear_reachable_tiles()
	board.clear_attackable_tiles()

	if selected_slot >= 0:
		status_label.text = "Select an action."
	else:
		status_label.text = "Select a warrior..."
	action_mode = ActionMode.NONE

	move_button.set_pressed_no_signal(false)
	attack_button.set_pressed_no_signal(false)

	board.clear_reachable_tiles()

	if selected_slot >= 0:
		status_label.text = "Select an action."
	else:
		status_label.text = "Select a warrior..."

func show_battle_result() -> void:
	if result_displayed or leaving_battle:
		return

	if GameState.game_status != GameState.GameStatus.GAME_FINISHED:
		return

	result_displayed = true

	action_pending = false
	awaiting_state_update = false
	pending_action = ActionMode.NONE

	clear_action_mode()
	update_action_buttons()

	leave_battle_dialog.hide()

	if GameState.winner == GameState.your_player:
		result_title_label.text = "VICTORY!"

		result_title_label.add_theme_color_override(
			"font_color",
			GOLD_COLOR
		)

		result_message_label.text = "You have won the battle!"

	else:
		result_title_label.text = "DEFEAT"

		result_title_label.add_theme_color_override(
			"font_color",
			RED_COLOR
		)

		result_message_label.text = "You have lost the battle."

	result_overlay.show()
