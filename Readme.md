# RAYCST

RAYCST is a small raycasting engine for DOS. It renders a first-person view in VGA mode 13h (320x200, 256 colors) and is intended to be compiled and run with Turbo C++ in DOSBox.

![RAYCST engine operation](ray1.png)

## Controls

- `W`: move forward
- `S`: move backward
- `A`: rotate left
- `D`: rotate right
- `Esc`: quit

## Build and Run

Open `RAYCST.PRJ` in Turbo C++ and build the project. Run the resulting program from DOS or DOSBox with VGA support enabled.

## Credits

The raycasting implementation is based on [Raycasting](https://lodev.org/cgtutor/raycasting.html) by **Lode Vandevenne**.

The project code was written by **Mihael Dimec**.
