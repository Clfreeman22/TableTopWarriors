extends PanelContainer

signal warrior_selected(slot: int)

const CHARACTER_NAMES: Array[String] = [
	"Rock",
	"Cloud",
	"Patches",
	"WytheGuy",
	"Zombie Bill"
]

const READY_COLOR: Color = Color("#6EB88B")
const USED_COLOR: Color = Color("#65758A")
const SELECTED_COLOR: Color = Color("#D6B36A")
const DEFAULT_BORDER_COLOR: Color = Color("#65758A")

var character_slot: int = -1
var alive: bool = false
var card_style: StyleBoxFlat
var health_fill_style: StyleBoxFlat

@onready var character_portrait: TextureRect = $CardContainer/CharacterPortrait
@onready var name_label: Label = $CardContainer/InfoContainer/NameHealthContainer/CharacterNameLabel
@onready var health_label: Label = $CardContainer/InfoContainer/NameHealthContainer/HealthLabel
@onready var health_bar: ProgressBar = $CardContainer/InfoContainer/HealthBar
@onready var move_status_label: Label = $CardContainer/InfoContainer/ActionStatusContainer/MoveStatusLabel
@onready var attack_status_label: Label = $CardContainer/InfoContainer/ActionStatusContainer/AttackStatusLabel

func _ready() -> void:
	card_style = get_theme_stylebox("panel").duplicate() as StyleBoxFlat
	add_theme_stylebox_override("panel", card_style)
	
	health_fill_style = health_bar.get_theme_stylebox("fill").duplicate() as StyleBoxFlat
	health_bar.add_theme_stylebox_override("fill", health_fill_style)
	
func update_card(character: Dictionary) -> void:
	if character.is_empty():
		return

	character_slot = character["slot"]
	alive = character["alive"]

	name_label.text = CHARACTER_NAMES[character["type"]]

	health_label.text = "%d/%d HP" % [
		character["health"],
		character["max_health"]
	]

	health_bar.max_value = character["max_health"]
	health_bar.value = character["health"]

	update_health_color()

	update_action_status(
		character["has_moved"],
		character["has_attacked"]
	)

	if alive:
		modulate = Color.WHITE
	else:
		modulate = Color("#777777")
		set_selected(false)

func update_health_color() -> void:
	var health_ratio: float = health_bar.value / health_bar.max_value

	if health_ratio > 0.5:
		health_fill_style.bg_color = Color("#6EB88B")
	elif health_bar.value > 25:
		health_fill_style.bg_color = Color("#D6B36A")
	elif health_bar.value <= 25:
		health_fill_style.bg_color = Color("#EF4444")


func update_action_status(has_moved: bool, has_attacked: bool) -> void:
	move_status_label.text = "Move"
	attack_status_label.text = "Attack"

	move_status_label.add_theme_color_override(
		"font_color",
		USED_COLOR if has_moved or not alive else READY_COLOR
	)

	attack_status_label.add_theme_color_override(
		"font_color",
		USED_COLOR if has_attacked or not alive else READY_COLOR
	)

func set_selected(selected: bool) -> void:
	if selected and alive:
		card_style.border_color = SELECTED_COLOR
	else:
		card_style.border_color = DEFAULT_BORDER_COLOR

func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseButton:
		if event.button_index == MOUSE_BUTTON_LEFT and event.pressed:
			if alive and character_slot >= 0:
				warrior_selected.emit(character_slot)
				accept_event()
