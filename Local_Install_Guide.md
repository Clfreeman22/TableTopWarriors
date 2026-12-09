# Local Installation Guide 
This game server is hosted on a public server and can be played by downloading the .exe for your operating system.
However these are the steps to change the server to localhost and play offline.

## System Requirements

The server requires a Linux or compatible POSIX environment. The graphical client can run directly on Windows or Linux.

### Windows — Install WSL

```powershell
wsl --install -d Ubuntu
```

### Server Dependencies

```bash
sudo apt update
sudo apt install -y build-essential cmake git
```
### Client Godot Installation

1. Go to https://godotengine.org/download/
2. Download Godot 4 Standard edition
3. Launch Godot

Do not install the .NET edition client uses standard GDScript not C#

## Download the source code
- Inside Linux Enviroment Terminal

```bash
git clone https://github.com/Clfreeman22/TableTopWarriors.git
cd TableTopWarriors
```
## Build and start the server
- Inside Linux Enviroment Terminal 

```bash
make run
```
Successfull build will print
- TableTopWarriors server listening on port 5000

## Import and run Godot Client

Client is configured to run on public server to change to local server

- Open client/autoload/network_manager.gd
- Change const SERVER_HOST: String = "67.207.82.313"
- to const SERVER_HOST: String = "127.0.0.1"

### Launch Game

1. Launch Godot.
2. Select Import from the Project Manager.
3. Navigate to the TableTopWarriors client directory.
4. Select `project.godot`.
5. Import and open the project.
6. Press `F5`.

### To launch multiple instances locally 
- Required to start a match

1. Open the Debug menu in Godot.
2. Customize Run Instances 
3. Enable multiple instances.
4. Change the instance count to two.
5. Press `F5`.

