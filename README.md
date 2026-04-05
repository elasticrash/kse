# KSE

Music thing modular computer Karplus Strong Everything. This project has the 2 versions of the code that I demonstrated on my videos.  

## Prerequisites to build from source

- `cmake`
- `make`
- ARM GCC toolchain 
- pico-sdk cloned at `../pico-sdk` 

```sh
git clone https://github.com/raspberrypi/pico-sdk ../pico-sdk
cd ../pico-sdk && git submodule update --init
```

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
