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
	ATTACK
}

var selected_slot: int = -1
var action_mode: ActionMode = ActionMode.NONE
var action_pending: bool = false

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

func _ready() -> void:
	GameState.state_updated.connect(_on_state_updated)

	for card in team_container.get_children():
		card.warrior_selected.connect(_on_warrior_selected)

	update_interface()

func _on_state_updated() -> void:
	update_interface()

func update_interface() -> void:
	update_header()
	update_team_cards()
	update_selected_warrior()
	update_action_buttons()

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
	action_mode = ActionMode.NONE

	move_button.set_pressed_no_signal(false)
	attack_button.set_pressed_no_signal(false)

	update_interface()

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

func clear_selected_warrior() -> void:
	selected_warrior_label.text = "No Warrior Selected"

	health_value_label.text = "--"
	armor_value_label.text = "--"
	movement_value_label.text = "--"
	attack_range_value_label.text = "--"
	damage_value_label.text = "--"

	action_mode = ActionMode.NONE

	move_button.set_pressed_no_signal(false)
	attack_button.set_pressed_no_signal(false)

func update_action_buttons() -> void:
	move_button.disabled = true
	attack_button.disabled = true
	end_turn_button.disabled = true

	if not GameState.is_your_turn() or action_pending:
		return

	end_turn_button.disabled = false

	var character: Dictionary = GameState.get_character(
		GameState.your_player,
		selected_slot
	)

	if character.is_empty() or not character["alive"]:
		return

	move_button.disabled = (
		character["has_moved"]
		or GameState.action_points < 1
	)

	attack_button.disabled = (
		character["has_attacked"]
		or GameState.action_points < 2
	)
