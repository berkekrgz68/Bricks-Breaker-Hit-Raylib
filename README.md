# 🧱 Bricks Breaker Hit (Raylib)

A dynamic, neon-styled 2D arcade game built from scratch using **C** and the **Raylib** graphics programming library. 

This project goes beyond basic game mechanics, implementing custom physics sub-stepping, dynamic memory management via Linked Lists, and persistent data storage for level progression and high scores.

## 🚀 Key Technical Features

* **Dynamic Entity Management:** Uses custom **Linked Lists** (`BrickNode`) to efficiently manage, spawn, and destroy bricks during runtime without memory leaks.
* **Precision Physics & Collision:** Implements sub-stepping (100 steps per frame) for the game loop to ensure accurate, high-speed AABB and circle-to-rectangle collision detection without tunneling.
* **File I/O & Persistence:** * Reads custom level designs from `.txt` files parsing matrix grids.
  * Saves unlocked levels, stars, and infinite-mode high scores to `.dat` and `.txt` files.
* **Advanced Mechanics:** Features multiple game modes (Normal Progression & Infinite), particle effects for block destruction, and special bricks (Row Bombs, Column Bombs, Extra Balls, and Distributors).
* **State Machine Architecture:** Clean game state management (`GAME_MENU`, `GAME_AIMING`, `GAME_ACTIVE`, `GAME_MOVING_BRICKS`, etc.) for seamless transitions.

## 🎮 Controls

* **Mouse (Left Click):** Aim and launch the balls.
* **[P] Key:** Pause / Resume the game.
* **[T] Key:** Recall all active balls and skip the current turn.
* **[F11] / [ALT+ENTER]:** Toggle Fullscreen.

## 🛠️ Built With

* **Language:** C (Standard C99)
* **Framework:** [Raylib](https://www.raylib.com/) 
* **Core Concepts Applied:** Data Structures (Linked Lists), File Handling, Trigonometry-based Vector Math, Memory Management.

## 📸 Preview
*(Add a short GIF or screenshot of your game here to show off the neon graphics and particle effects!)*

---
*Developed as an academic and personal portfolio project to solidify core computer science concepts through practical application.*
