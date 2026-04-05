# Karplus Strong Everything

Music thing modular computer Karplus Strong Everything. This plugin/filter was designed with Neutral labs Scrooge in mind This project has the 2 versions of the code that I demonstrated on my videos.  

https://www.youtube.com/watch?v=3dcufm8HY-0

https://www.youtube.com/watch?v=midf2L9V5rg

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

The `.uf2` file will be in `<project>/build/`.

## Precompiled files

Alternatively, you can grab the Precompiled files from the releases, for more information how to use the see
the music thing modular computer official page.
