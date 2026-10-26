# ARIAL Player 🎬

**A**synchronous **R**asterization & **I**nterleaved **A**lgorithm **L**oader

ARIAL is a high-performance, native Wayland media player written in pure C11. It leverages **GTK4** for a modern, client-side decorated (CSD) user interface and embeds the powerful **libmpv** engine directly into a `GtkGLArea` using OpenGL/EGL hardware acceleration.

![C11](https://img.shields.io/badge/Language-C11-blue.svg)
![GTK4](https://img.shields.io/badge/Toolkit-GTK4-green.svg)
![Wayland](https://img.shields.io/badge/Display-Wayland-orange.svg)
![License](https://img.shields.io/badge/License-GPLv2-blue.svg)

## ✨ Features

* **Wayland Native:** Zero X11/XWayland overhead. Renders directly to Wayland surfaces.
* **Embedded Render API:** Video is rendered directly into the GTK4 widget tree via `mpv_render_context` and OpenGL Framebuffer Objects (FBOs), rather than spawning a separate window.
* **Precision Seeking:** Implements exact-millisecond seeking (`absolute+exact`) with UI debouncing to prevent slider rubber-banding.
* **Advanced Playback Controls:** Granular speed control (0.25× to 4.00×), volume/mute management, and subtitle loading.
* **Modern UI:** Custom GTK4 HeaderBar integration (CSD) with a sleek, dark CSS-driven aesthetic.

## 📦 Dependencies

To build ARIAL, you need a C11 compiler, CMake, and the development headers for GTK4 and libmpv.

**On Ubuntu/Debian:**
```bash```
sudo apt update
sudo apt install build-essential cmake pkg-config libgtk-4-dev libmpv-dev libepoxy-dev libegl-dev

# 1. Clone the repository
git clone https://github.com/Playfulbug/arial-player.git
cd arial-player

# 2. Configure the build directory
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 3. Compile the project using all available CPU cores
cmake --build build -j$(nproc)

# 4. Run the player
./build/arial-player

Architecture
src/player.c: The core playback engine. Manages the libmpv lifecycle, OpenGL render context bridging, and asynchronous property observation.
src/ui.c: The GTK4 frontend. Handles the window composition, Wayland fractional scaling, FBO resolution, and thread-safe UI updates via GLib idle callbacks.
src/app.c: Application lifecycle and global CSS styling injection.

