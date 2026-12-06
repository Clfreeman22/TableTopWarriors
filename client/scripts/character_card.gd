extends PanelContainer

signal selection_changed(character_id: int, selected: bool)

@export var character_id: int = 0
@export var character_name: String = "Rock"
@export var character_texture: Texture2D

@export var health: int = 150
@export var armor: int = 5
@export var movement_range: int = 3
@export var attack_range: int = 2
@export var attack_damage: int = 20

@onready var name_label: Label = $CardContainer/CharacterNameLabel
@onready var character_image: TextureRect = $CardContainer/CharacterImage

@onready var health_label: Label = $CardContainer/StatsContainer/HealthValueLabel
@onready var armor_label: Label = $CardContainer/StatsContainer/ArmorValueLabel
@onready var movement_label: Label = $CardContainer/StatsContainer/MovementValueLabel
@onready var attack_range_label: Label = $CardContainer/StatsContainer/AttackRangeValueLabel
@onready var damage_label: Label = $CardContainer/StatsContainer/DamageValueLabel

@onready var select_button: Button = $CardContainer/SelectBtn

func _ready() -> void:
	update_card()
	select_button.toggled.connect(_on_selection_toggled)


func update_card() -> void:
	name_label.text = character_name
	character_image.texture = character_texture

	health_label.text = str(health)
	armor_label.text = str(armor)
	movement_label.text = str(movement_range)
	attack_range_label.text = str(attack_range)
	damage_label.text = str(attack_damage)


func _on_selection_toggled(selected: bool) -> void:
	if selected:
		select_button.text = "Selected"
	else:
		select_button.text = "Select"

	selection_changed.emit(character_id, selected)

func set_selected(selected: bool) -> void:
	select_button.set_pressed_no_signal(selected)

	if selected:
		select_button.text = "Selected"
	else:
		select_button.text = "Select"

func set_selection_enabled(enabled: bool) -> void:
	select_button.disabled = not enabled
