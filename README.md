# Software 3D Renderer in C + SDL2

A **simple software 3D renderer** written in C using SDL2, featuring:

- Wavefront OBJ model loading (`.obj` files)
- Perspective projection
- Z-buffer depth handling
- Filled/wireframe triangles
- Backface culling toggle
- Flat lighting (per-face Lambert shading)
- Free camera movement (W/A/S/D/Q/E + arrow keys)

This is a **learning project** demonstrating the basics of a 3D engine pipeline entirely in software.

---

## Features

| Feature | Description |
|---------|-------------|
| **OBJ loader** | Loads vertices and faces from a `.obj` file. Supports triangles and quads. |
| **Camera movement** | FPS-style camera movement in 3D space using keyboard controls. |
| **Flat lighting** | Per-face Lambert shading using a directional light. |
| **Z-buffer** | Ensures correct occlusion when triangles overlap. |
| **Wireframe / filled toggle** | Switch between wireframe and filled triangle rendering at runtime. |
| **Backface culling** | Optionally skip rendering triangles facing away from the camera. |

---

## Controls

| Key | Action |
|-----|-------|
| **W / S** | Move forward / backward |
| **A / D** | Strafe left / right |
| **Q / E** | Move up / down |
| **Arrow Up / Down** | Pitch camera up / down |
| **Arrow Left / Right** | Yaw camera left / right |
| **F** | Toggle filled/wireframe rendering |
| **C** | Toggle backface culling |
| **L** | Toggle flat lighting on/off |
| **ESC** | Quit the program |

---

## Compilation

Require SDL2 installed. Compile with:

```bash
gcc render.c -o render `sdl2-config --cflags --libs` -lm
```

Usage:
```bash
 ./render <OBJ FILENAME>  

 e.g:
./render ./obj/teapot.obj
```


[Teapot demo](teapot.mp4)