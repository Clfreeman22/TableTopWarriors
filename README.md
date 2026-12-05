# TableTopWarriors

TableTopWarriors is a multiplayer, turn-based tactical strategy game in which two players control teams of three unique characters. Players compete on a grid-based battlefield, strategically managing movement, attacks, positioning, and action points to eliminate the opposing team.

The game uses an authoritative client-server architecture, with a server written in C and a planned graphical client developed using Godot.

## Game Mechanics

- Two-player multiplayer matches
- Private rooms with randomly generated six-character room codes
- 16 x 16 battlefield with obstacles
- Three characters per player
- Five unique character classes
- Randomly selected starting player
- Six action points per turn
- Movement costs one action point
- Attacks cost two action points
- Each character can move and attack once per turn
- Armor reduces incoming damage and decreases when attacked
- Walls and living characters obstruct movement and line of sight
- Victory is achieved by eliminating the opposing team
- Disconnecting during an active match results in a forfeit

## Characters

| Character | Health | Armor | Movement Range | Attack Range | Damage |
|---|---:|---:|---:|---:|---:|
| Rock | 150 | 5 | 3 | 2 | 20 |
| Cloud | 90 | 1 | 6 | 5 | 15 |
| Dodgeball | 100 | 2 | 5 | 7 | 25 |
| WytheGuy | 110 | 3 | 4 | 4 | 20 |
| Zombie | 130 | 2 | 3 | 1 | 30 |

## Technology Stack

| Component | Technology |
|---|---|
| Server | C17 |
| Client | Godot 4 / GDScript (planned) |
| Networking | TCP sockets |
| Concurrency | POSIX threads and mutexes |
| Network I/O | CS:APP |
| Build System | CMake and Make |
| Testing | CTest |

## Server Architecture

The server maintains the game state and validates all player actions.

The server is divided into independent modules:

| Module | Responsibility |
|---|---|
| main | Server initialization, connections, and client threads |
| command_handler | Command processing and server responses |
| room | Room creation, membership, and lifecycle management |
| session | Client session management |
| protocol | Command parsing, validation, and state serialization |
| game_state | Board, characters, movement, and turn management |
| pathfinding | Movement validation and shortest-path calculation |
| combat | Attack validation, damage, armor, and victory conditions |
| csapp | Networking and robust I/O utilities |

## Project Structure

```text
TableTopWarriors/
├── client/
├── server/
│   ├── include/
│   │   ├── combat.h
│   │   ├── command_handler.h
│   │   ├── csapp.h
│   │   ├── game_state.h
│   │   ├── pathfinding.h
│   │   ├── protocol.h
│   │   ├── room.h
│   │   └── session.h
│   ├── src/
│   │   ├── combat.c
│   │   ├── command_handler.c
│   │   ├── csapp.c
│   │   ├── game_state.c
│   │   ├── main.c
│   │   ├── pathfinding.c
│   │   ├── protocol.c
│   │   ├── room.c
│   │   └── session.c
│   ├── tests/
│   │   ├── test_combat.c
│   │   ├── test_game_state.c
│   │   ├── test_protocol.c
│   │   ├── test_room.c
│   │   └── test_session.c
│   └── CMakeLists.txt
├── .gitignore
├── Makefile
└── README.md
```
