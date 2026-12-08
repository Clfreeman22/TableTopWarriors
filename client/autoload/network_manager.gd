extends Node
signal connected_to_server
signal disconnected_from_server
signal connection_failed
signal session_received(session_id: int)
signal message_received(message: String)
signal game_state_received(lines: PackedStringArray)
signal server_error(message: String)
signal room_created(code: String)
signal room_joined(code: String)
signal team_selected
signal match_started(starting_player: int)
signal move_success
signal attack_success
signal turn_ended(current_player: int)
signal match_finished(winner: int)
signal room_left

const SERVER_HOST: String = "67.207.82.131"
const SERVER_PORT: int = 5000
const STATE_POLL_INTERVAL: float = 0.5
const HEARTBEAT_INTERVAL: float = 30.0

var tcp: StreamPeerTCP = StreamPeerTCP.new()
var previous_status: int = StreamPeerTCP.STATUS_NONE
var receive_buffer: String = ""
var session_id: int = 0
var room_code: String = ""
var receiving_state: bool = false
var state_lines: PackedStringArray = PackedStringArray()
var state_poll_elapsed: float = 0.0
var state_request_pending: bool = false
var heartbeat_elapsed: float = 0.0

func _ready() -> void:
	connect_to_server()

func connect_to_server() -> void:
	var error = tcp.connect_to_host(SERVER_HOST, SERVER_PORT)

	if error != OK:
		print("Connection failed: ", error)
		connection_failed.emit()
		return

	print("Connecting to server...")

func create_room() -> void:
	send_command("CREATE_ROOM")

func join_room(code: String) -> void:
	code = code.strip_edges().to_upper()

	if code.length() != 6:
		server_error.emit("Invalid room code")
		return

	send_command("JOIN_ROOM " + code)

func poll_heartbeat(delta: float) -> void:
	if tcp.get_status() != StreamPeerTCP.STATUS_CONNECTED:
		heartbeat_elapsed = 0.0
		return

	if session_id == 0:
		heartbeat_elapsed = 0.0
		return

	heartbeat_elapsed += delta

	if heartbeat_elapsed >= HEARTBEAT_INTERVAL:
		heartbeat_elapsed = 0.0
		send_command("PING")

func poll_game_state(delta: float) -> void:
	if room_code.is_empty():
		state_poll_elapsed = 0.0
		return

	state_poll_elapsed += delta

	if state_poll_elapsed >= STATE_POLL_INTERVAL:
		state_poll_elapsed = 0.0
		request_game_state()

func request_game_state() -> void:
	if room_code.is_empty():
		return

	if tcp.get_status() != StreamPeerTCP.STATUS_CONNECTED:
		return

	if state_request_pending:
		return

	state_request_pending = send_command("GET_STATE")

func leave_room() -> bool:
	return send_command("LEAVE_ROOM")

func _process(delta: float) -> void:
	tcp.poll()

	var status = tcp.get_status()

	if status != previous_status:
		previous_status = status

		match status:
			StreamPeerTCP.STATUS_NONE:
				print("Disconnected from server")
				session_id = 0
				receive_buffer = ""
				room_code = ""
				receiving_state = false
				state_request_pending = false
				state_poll_elapsed = 0.0
				state_lines.clear()
				disconnected_from_server.emit()

			StreamPeerTCP.STATUS_CONNECTING:
				print("Connection in progress")

			StreamPeerTCP.STATUS_CONNECTED:
				print("Connected to server")
				connected_to_server.emit()

			StreamPeerTCP.STATUS_ERROR:
				print("Connection error")
				session_id = 0
				receive_buffer = ""
				room_code = ""
				receiving_state = false
				state_request_pending = false
				state_poll_elapsed = 0.0
				state_lines.clear()
				connection_failed.emit()

	if status == StreamPeerTCP.STATUS_CONNECTED:
		receive_data()
		poll_game_state(delta)
		poll_heartbeat(delta)
	else:
		heartbeat_elapsed = 0.0

func receive_data() -> void:
	var available: int = tcp.get_available_bytes()

	if available <= 0:
		return

	var data: String = tcp.get_utf8_string(available)

	receive_buffer += data

	while receive_buffer.contains("\n"):
		var newline_index: int = receive_buffer.find("\n")

		var message: String = receive_buffer.substr(0, newline_index)

		receive_buffer = receive_buffer.substr(newline_index + 1)

		handle_message(message.strip_edges())

func select_team(first: int, second: int, third: int) -> void:
	send_command("SELECT_TEAM %d %d %d" % [first, second, third])

func move_character(slot: int, x: int, y: int) -> bool:
	return send_command("MOVE %d %d %d" % [slot, x, y]) 

func attack_character(attacker_slot: int, target_slot: int) -> bool:
	return send_command("ATTACK %d %d" % [attacker_slot, target_slot])

func end_turn() -> bool:
	return send_command("END_TURN")

func quit_game() -> void:
	send_command("QUIT")

func send_command(command: String) -> bool:
	if tcp.get_status() != StreamPeerTCP.STATUS_CONNECTED:
		print("Cannot send command: Not connected")
		return false

	var message: String = command + "\n"

	var error = tcp.put_data(message.to_utf8_buffer())

	if error != OK:
		print("Failed to send command: ", error)
		return false

	if command != "GET_STATE" and command != "PING":
		print("Sent: ", command)

	return true

func handle_message(message: String) -> void:
	if message == "STATE_BEGIN":
		receiving_state = true
		state_lines.clear()
		return

	if receiving_state:
		if message == "STATE_END":
			receiving_state = false
			state_request_pending = false

			var completed_state: PackedStringArray = state_lines.duplicate()
			state_lines.clear()

			game_state_received.emit(completed_state)
		else:
			state_lines.append(message)

		return

	if message != "PONG":
		print("Received: ", message)

	var parts: PackedStringArray = message.split(" ", false)

	if parts.is_empty():
		return

	match parts[0]:
		"SESSION":
			if parts.size() == 2:
				session_id = parts[1].to_int()
				print("Session ID: ", session_id)
				session_received.emit(session_id)

				send_command("PING")

		"PONG":
			pass

		"ERROR":
			state_request_pending = false
			print("Server error: ", message)
			server_error.emit(message)

		"ROOM_CREATED":
			if parts.size() == 2:
				room_code = parts[1]
				room_created.emit(room_code)
				request_game_state()

		"ROOM_JOINED":
			if parts.size() == 2:
				room_code = parts[1]
				room_joined.emit(room_code)
				request_game_state()

		"ROOM_LEFT":
			room_code = ""
			state_request_pending = false
			state_poll_elapsed = 0.0
			room_left.emit()

		"TEAM_SELECTED":
			team_selected.emit()
			request_game_state()

		"MATCH_STARTED":
			if parts.size() == 2:
				match_started.emit(parts[1].to_int())
				request_game_state()

		"MOVE_SUCCESS":
			move_success.emit()
			request_game_state()

		"ATTACK_SUCCESS":
			attack_success.emit()
			request_game_state()

		"TURN_ENDED":
			if parts.size() == 2:
				turn_ended.emit(parts[1].to_int())
				request_game_state()

		"MATCH_FINISHED":
			if parts.size() == 2:
				match_finished.emit(parts[1].to_int())
				request_game_state()

		"GOODBYE":
			tcp.disconnect_from_host()
		_:
			print("Unhandled message: ", message)
	message_received.emit(message)
