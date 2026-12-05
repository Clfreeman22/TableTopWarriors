extends Node

const SERVER_HOST: String = "127.0.0.1"
const SERVER_PORT: int = 5000

var tcp: StreamPeerTCP = StreamPeerTCP.new()
var previous_status: int = StreamPeerTCP.STATUS_NONE
var receive_buffer: String = ""
var session_id: int = 0

func _ready() -> void:
	connect_to_server()

func connect_to_server() -> void:
	var error = tcp.connect_to_host(SERVER_HOST, SERVER_PORT)

	if error != OK:
		print("Connection failed: ", error)
		return

	print("Connecting to server...")


func _process(_delta: float) -> void:
	tcp.poll()

	var status = tcp.get_status()

	if status != previous_status:
		previous_status = status

		match status:
			StreamPeerTCP.STATUS_NONE:
				print("Disconnected from server")

			StreamPeerTCP.STATUS_CONNECTING:
				print("Connection in progress")

			StreamPeerTCP.STATUS_CONNECTED:
				print("Connected to server")

			StreamPeerTCP.STATUS_ERROR:
				print("Connection error")

	if status == StreamPeerTCP.STATUS_CONNECTED:
		receive_data()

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

func send_command(command: String) -> void:
	if tcp.get_status() != StreamPeerTCP.STATUS_CONNECTED:
		print("Cannot send command: Not connected")
		return

	var message: String = command + "\n"

	var error = tcp.put_data(message.to_utf8_buffer())

	if error != OK:
		print("Failed to send command: ", error)
		return

	print("Sent: ", command)

func handle_message(message: String) -> void:
	print("Received: ", message)

	var parts: PackedStringArray = message.split(" ", false)

	if parts.is_empty():
		return

	match parts[0]:
		"SESSION":
			if parts.size() == 2:
				session_id = parts[1].to_int()
				print("Session ID: ", session_id)

				send_command("PING")

		"PONG":
			print("Ping successful!")

		"ERROR":
			print("Server error: ", message)

		_:
			print("Unhandled message: ", message)
