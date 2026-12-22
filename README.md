# gc-dsp-progs

Matching C and C++ sources of DSP programs from the GameCube's SDK. They compile to exactly the
original programs.

| Folder | Program | Language |
| --- | --- | --- |
| `card` | Computes the answer to a memory card's challenge (CARD library) | C++ |
| `gba` | Computes the key for starting a program on a Game Boy Advance over the link cable (GBA library) | C |

## Building

This needs [gc-audiator](https://github.com/PrimeDecomp/gc-audiator), a C and C++ compiler for the
DSP. By default it is expected to be built next to this repository, in `../gc-audiator/build`:

```sh
make                                 # builds everything and checks it
make TOOLS=/path/to/gc-audiator/build
make LEVEL=s                         # another optimization level, the result is the same
```

The original programs are not included, only their checksums.

## Known problems

The `gba` program takes its constants out of the DSP's coefficient ROM. The free replacement of that
ROM that comes with Dolphin has 0 in the low byte of word 0x71b, where this program needs 2, so with
it the key is wrong for palette speeds below 0. The original ROM is not affected.

## Credits

* [Dolphin](https://github.com/dolphin-emu/dolphin): what the parameters of the `gba` program mean
  (`Source/Core/Core/HW/DSPHLE/UCodes/GBA.cpp`), its documentation of the DSP, and the interpreter
  that the programs were tested with.
* [gc-dspassembler](https://github.com/PrimeDecomp/gc-dspassembler): the disassembler.
* [LLVM and Clang](https://llvm.org): what gc-audiator is made of.

## License

[CC0 1.0 Universal](LICENSE)
