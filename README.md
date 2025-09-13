# Chess

Instructions for setting up and playing in a networked environment are not yet fully included.

This program was developed as part of a university course project on Software Engineering and Databases. It is based on the original work by cucumberbolts (https://github.com/cucumberbolts/Chess.git), which served as a foundation. The code has been extended and further developed to meet the requirements of the course and to include additional functionalities.


## Overview
A chess GUI written in C++ using ImGui and OpenGL. It supports Windows and Linux and requires OpenGL 4.6.

![](/screenshot.png?raw=true)

## Compiling

### Requirements
- C++ 17
- CMake
- stockfish needs to be added in Chess/engines

Build using CMake in linux:
``` bash
cmake -B build
cmake --build build
```

Build using CMake in windows:
``` bash
cmake -B build -G "MinGW Makefiles"
cmake --build build
```
Or on MSVC (Visual Studio), to build release:
```
cmake --build build --config Release
```
Install Make on MSYS2
```
pacman -S make
```
with json.settings
```
{
    "cmake.sourceDirectory": "C:/Users/example/chess/Chess",
    "cmake.generator": "Unix Makefiles",
    "cmake.buildDirectory": "${workspaceFolder}/build"
}
```
Note: If you modify the resources in the resources/ directory,
run `python embed_resources.py` to regenerate the resource file.


## Credits

Much of the OpenGL rendering code was inspired by [The Cherno's Game Engine Series](https://youtube.com/playlist?list=PLlrATfBNZ98dC-V-N3m0Go4deliWHPFwT).
The bitboard logic for chess move generation is from the [Chess Programming wiki](https://www.chessprogramming.org/Kindergarten_Bitboards).

### Dependencies
- Windowing: [glfw](https://glfw.org/)
- OpenGL bindings: [glad](https://glad.dav1d.de/)
- Texture loading: [stb_image](https://github.com/nothings/stb/)
- Math: [glm](https://github.com/g-truc/glm)
- GUI: [imgui](https://github.com/ocornut/imgui)

### Assets

 - **Chess pieces**:
By jurgenwesterhof (adapted from work of Cburnett) - http://commons.wikimedia.org/wiki/Template:SVG_chess_pieces, CC BY-SA 3.0, https://commons.wikimedia.org/w/index.php?curid=35634436

 - **Font**:
Roboto-Regular.ttf and Roboto-Bold.ttf by Christian Robetson
Apache License 2.0
https://fonts.google.com/specimen/Roboto
Note: Changed file names to roboto_regular.ttf and roboto_bold.ttf

### Preparing for build

You can fetch the entire source with git clone `--recurse-submodules https://...`
To avoid downloading the full repos you could do instead:

```
cd .\dependencies\
git clone --depth 1 https://github.com/glfw/glfw.git
git clone --depth 1 https://github.com/g-truc/glm.git
git clone --depth 1 --branch docking https://github.com/ocornut/imgui.git
```
