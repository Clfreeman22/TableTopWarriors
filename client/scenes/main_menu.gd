extends Control

@onready var create_room_button: Button = $CenterContainer/MenuContainer/CreateRoomBtn
@onready var join_room_button: Button = $CenterContainer/MenuContainer/JoinRoomBtn
@onready var quit_button: Button = $CenterContainer/MenuContainer/QuitBtn
@onready var room_code_input: LineEdit = $CenterContainer/MenuContainer/RoomCodeInput
@onready var status_label: Label = $CenterContainer/MenuContainer/StatusLabel

func _ready() -> void:
	NetworkManager.session_received.connect(_on_session_received)
	NetworkManager.disconnected_from_server.connect(_on_disconnected)
	NetworkManager.connection_failed.connect(_on_connection_failed)
	NetworkManager.room_created.connect(_on_room_created)
	NetworkManager.room_joined.connect(_on_room_joined)
	NetworkManager.server_error.connect(_on_server_error)

	set_menu_enabled(false)

	if NetworkManager.session_id != 0:
		_on_session_received(NetworkManager.session_id)

	elif NetworkManager.tcp.get_status() == StreamPeerTCP.STATUS_ERROR:
		_on_connection_failed()

	else:
		set_status("Connecting to server...", Color("#9CA3AF"))
	
	create_room_button.pressed.connect(_on_create_room_pressed)
	join_room_button.pressed.connect(_on_join_room_pressed)
	quit_button.pressed.connect(_on_quit_pressed)
	room_code_input.text_changed.connect(_on_room_code_changed)

func set_status(message: String, color: Color) -> void:
	status_label.text = message
	status_label.add_theme_color_override("font_color", color)


func set_menu_enabled(enabled: bool) -> void:
	create_room_button.disabled = not enabled
	room_code_input.editable = enabled

	join_room_button.disabled = (
		not enabled or room_code_input.text.length() != 6
	)


func _on_session_received(_session_id: int) -> void:
	set_status("Connected to server", Color("#6EB88B"))
	set_menu_enabled(true)


func _on_disconnected() -> void:
	set_status("Disconnected from server", Color("#EF4444"))
	set_menu_enabled(false)


func _on_connection_failed() -> void:
	set_status("Unable to connect to server", Color("#EF4444"))
	set_menu_enabled(false)

func _on_create_room_pressed() -> void:
	set_status("Creating room...", Color("#9CA3AF"))
	NetworkManager.create_room()


func _on_join_room_pressed() -> void:
	var code: String = room_code_input.text.strip_edges().to_upper()

	set_status("Joining room...", Color("#9CA3AF"))
	NetworkManager.join_room(code)


func _on_quit_pressed() -> void:
	get_tree().quit()


func _on_room_code_changed(new_text: String) -> void:
	join_room_button.disabled = (
		NetworkManager.session_id == 0
		or new_text.strip_edges().length() != 6
	)

func _on_room_created(code: String) -> void:
	set_status("Room created: " + code, Color("#6EB88B"))
	set_menu_enabled(false)


func _on_room_joined(code: String) -> void:
	set_status("Room joined: " + code, Color("#6EB88B"))
	set_menu_enabled(false)


func _on_server_error(message: String) -> void:
	set_status(message, Color("#EF4444"))
