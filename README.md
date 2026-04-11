# Karplus Strong Everything

Music thing modular computer Karplus Strong Everything.

This project has the 3 different algorithms
* kse_1_0: more plucky (https://www.youtube.com/watch?v=3dcufm8HY-0)
* kse_1_2: less plucky more noise (https://www.youtube.com/watch?v=midf2L9V5rg)
* bow: drone to bowed instrument (https://www.youtube.com/watch?v=y3ctTAjSaGU&t)

They are under the same project as they are quite similar.

kse is more traditional inspired Karplus-strong
bow is less traditional

## Prerequisites to build from source

- `cmake`
- `make`
- ARM GCC toolchain 
- pico-sdk cloned at `../../pico-sdk` 

## Build

Each project has a `build.sh` script:

```sh
cd kse_1_0
./build.sh
```

```sh
cd kse_1_2
./build.sh
```

```sh
cd bow
./build.sh
```

The `.uf2` file will be in `<project>/build/`.

## Precompiled files

Alternatively, you can grab the Precompiled files from the releases, for more information how to use the see
the music thing modular computer official page.
