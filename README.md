# SimulasiBilliard

Aplikasi simulasi billiard 2D berbasis C++ dan SFML 2.4.2.

## Development Environment
- Visual Studio 2022
- C++
- SFML 2.4.2
- Windows x64

## Setup
1. Install SFML 2.4.2.
2. Buka SimulasiBilliard.sln menggunakan Visual Studio 2022.
3. Pastikan konfigurasi menggunakan x64.
4. Sesuaikan SFML Include Directories dan Library Directories.
5. Build dan jalankan project.

## Project Scope
- Local multiplayer untuk dua pemain.
- Aturan sederhana 8-ball.
- Mouse dan keyboard sebagai perangkat input.
- Main menu, gameplay inti, dan replay.

## Chaos / No-Turn Mode

Chaos / No-Turn is a second local two-player mode selectable from the main menu. It keeps the 8-ball objective and group assignment rules, while allowing each player to control an independent cue ball. Either player may take a shot when their own cue ball is ready, even while other balls are still moving. A player cannot start another shot while their previous shot is unresolved.

### Controls

| Player | Aim | Charge and shoot | Fine aim | Faster aim |
| --- | --- | --- | --- | --- |
| Player 1 (starts left) | A / D | Hold and release Space | Left Shift | Left Ctrl |
| Player 2 (starts right) | Left / Right Arrow | Hold and release Enter | Right Shift | Right Ctrl |

Fine aim reduces rotation speed. Faster aim increases it. Each modifier only affects its assigned player. The two cue balls have distinct colors and start on opposite sides of the rack, aimed inward.

### Rules and foul handling

- Players are assigned Solid or Striped balls when a group ball is first pocketed. The other player receives the opposite group.
- A player must first contact a ball from their assigned group. If all of that player's group balls are cleared, the 8-ball is a legal first contact.
- No object ball contact, a wrong first contact, or pocketing the cue ball is a foul.
- A foul locks out only the player who committed it for five seconds. It does not award ball-in-hand placement.
- Pocketed object balls are credited to the owner of their group. Pocketing the 8-ball before clearing the player's group, or during a foul, gives the win to the opponent.
- Each cue ball returns to its own starting position after being pocketed.
