extends Control

@onready var lobby_container: VBoxContainer = $CenterContainer/LobbyContainer

# Room information
@onready var room_code_label: Label = lobby_container.get_node("RoomCodeContainer/RoomCodeLabel")

# Player information
@onready var player1_name_label: Label = lobby_container.get_node("PlayerStatusContainer/Player1Panel/Player1Container/Player1NameLabel")
@onready var player1_status_label: Label = lobby_container.get_node("PlayerStatusContainer/Player1Panel/Player1Container/Player1StatusLabel")

@onready var player2_name_label: Label = lobby_container.get_node("PlayerStatusContainer/Player2Panel/Player2Container/Player2NameLabel")
@onready var player2_status_label: Label = lobby_container.get_node("PlayerStatusContainer/Player2Panel/Player2Container/Player2StatusLabel")

# Character selection
@onready var character_container: HBoxContainer = lobby_container.get_node("CharacterSelectionContainer")
@onready var selected_team_label: Label = lobby_container.get_node("SelectedTeamLabel")

# Team slots
@onready var team_slot1: Label = lobby_container.get_node("TeamSlotsContainer/TeamSlot1/SlotLabel")
@onready var team_slot2: Label = lobby_container.get_node("TeamSlotsContainer/TeamSlot2/SlotLabel")
@onready var team_slot3: Label = lobby_container.get_node("TeamSlotsContainer/TeamSlot3/SlotLabel")

# Buttons
@onready var ready_button: Button = lobby_container.get_node("LobbyButtonsContainer/ReadyBtn")
@onready var leave_room_button: Button = lobby_container.get_node("LobbyButtonsContainer/LeaveRoomBtn")

# Lobby status
@onready var status_label: Label = lobby_container.get_node("StatusLabel")

const TEAM_SIZE: int = 3

var selected_team: Array[int] = []
var team_submitted: bool = false
var submission_pending: bool = false

const CHARACTER_NAMES: Array[String] = [
	"Rock",
	"Cloud",
	"Patches",
	"WytheGuy",
	"Zombie Bill"
]

func _ready() -> void:
	status_label.text = "Waiting for team selection..."
	ready_button.disabled = true

	for card in character_container.get_children():
		card.selection_changed.connect(_on_character_selection_changed)

	update_team_display()
	update_character_cards()
	
	NetworkManager.game_state_received.connect(_on_game_state_received)
	room_code_label.text = NetworkManager.room_code

	update_player_status()

func _on_game_state_received(_lines: PackedStringArray) -> void:
	update_player_status()

func _on_character_selection_changed(character_id: int, selected: bool) -> void:
	if team_submitted or submission_pending:
		update_character_cards()
		return

	if selected:
		if selected_team.size() < TEAM_SIZE:
			if not selected_team.has(character_id):
				selected_team.append(character_id)
	else:
		selected_team.erase(character_id)

	update_team_display()
	update_character_cards()
	
func update_team_display() -> void:
	selected_team_label.text = "Your Team (%d/%d)" % [
		selected_team.size(), TEAM_SIZE
	]

	var slots: Array[Label] = [
		team_slot1,
		team_slot2,
		team_slot3
	]

	for i in range(TEAM_SIZE):
		if i < selected_team.size():
			slots[i].text = CHARACTER_NAMES[selected_team[i]]
			slots[i].add_theme_color_override(
				"font_color", Color("#E4D5B2")
			)
		else:
			slots[i].text = "Empty"
			slots[i].add_theme_color_override(
				"font_color", Color("#9CA3AF")
			)

func update_character_cards() -> void:
	var team_full: bool = selected_team.size() >= TEAM_SIZE
	var selection_locked: bool = team_submitted or submission_pending

	for card in character_container.get_children():
		var is_selected: bool = selected_team.has(card.character_id)

		card.set_selected(is_selected)

		card.set_selection_enabled(
			not selection_locked and (is_selected or not team_full)
		)

func update_player_status() -> void:
	room_code_label.text = NetworkManager.room_code

	player1_name_label.text = "Player 1"
	player2_name_label.text = "Player 2"

	if GameState.your_player == 0:
		player1_name_label.text = "Player 1 (You)"
	elif GameState.your_player == 1:
		player2_name_label.text = "Player 2 (You)"

	player1_status_label.text = "Connected"
	player1_status_label.add_theme_color_override(
		"font_color", Color("#6EB88B")
	)

	if GameState.room_status == GameState.RoomStatus.ROOM_WAITING:
		player2_status_label.text = "Waiting for opponent..."
		player2_status_label.add_theme_color_override(
			"font_color", Color("#D6B36A")
		)
	else:
		player2_status_label.text = "Connected"
		player2_status_label.add_theme_color_override(
			"font_color", Color("#6EB88B")
		)

	if GameState.team_ready[0]:
		player1_status_label.text = "Ready for Battle"

	if GameState.team_ready[1]:
		player2_status_label.text = "Ready for Battle"
