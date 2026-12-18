# 🎯 Counter-Block 3D (OpenStrike 3D)

![C++](https://img.shields.io/badge/Language-C++-00599C?style=for-the-badge&logo=cplusplus)
![OpenGL](https://img.shields.io/badge/Graphics-OpenGL-5586A4?style=for-the-badge&logo=opengl)
![Platform](https://img.shields.io/badge/Platform-Windows-0078D6?style=for-the-badge&logo=windows)

A 3D low-poly tactical First-Person Shooter inspired by **Counter-Strike**, built from scratch in **C++** using **OpenGL** and **FreeGLUT** as a Computer Graphics final project.

---

## ✨ Key Features
- 🗺️ **3 Architectural Maps:** *Dust Town* (Desert), *Urban Streets* (Italy style), and *Military Outpost*.
- 🖥️ **Interactive Dashboard:** Mouse-clickable squad selection (**Counter-Terrorists** vs **Terrorists**) & map cards.
- 💡 **Dynamic Lighting Controls:** Toggleable Day/Night sun light (`L`), indoor attenuation, and player Spotlight Flashlight (`F`).
- 🔫 **Tactical Combat:** Desert Eagle & Combat Knife (`1` / `2`), circular AWP-style sniper scope, recoil, muzzle flash, wall bullet holes, and blood particles.
- 📡 **HUD & Mini-Radar:** Real-time rotating 2D radar, dynamic crosshair, health bar, ammo counter, and killfeed banner.
- 💀 **3D Death Camera:** Smooth switch to 3rd-person orbit view when eliminated.
- 🔊 **Multi-Channel Audio:** Real-time `.wav` sound effects via Windows MCI (`data/`).

---

## 🎮 Controls

| Key / Input | Action |
| :--- | :--- |
| `W` `A` `S` `D` | Move |
| `Space` | Jump |
| `Mouse` | Aim |
| `Left Click` | Shoot / Knife Slash |
| `Right Click` or `Z` | Circular Sniper Scope Zoom |
| `1` / `2` | Switch Weapon (Pistol / Knife) |
| `R` | Reload |
| `F` | Toggle Flashlight (Spotlight) |
| `L` | Toggle Day / Night Lighting |
| `V` | Switch 1st / 3rd Person View |
| `ESC` | Pause Menu |
| `F11` | Toggle Fullscreen |

---

## 🚀 How to Run
- **⚡ Quick Play:** Download the repository and double-click `Counter-Block 3D.exe` *(keep `freeglut.dll` and the `data/` folder in the same directory)*.
- **🛠️ Compile in Dev-C++:** Link with `-lopengl32 -lfreeglut -lglu32 -lwinmm`.
