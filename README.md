# buchi68-0's advent of code answers

## Description

This git page are my personnal answers of the advent of code, for the year 2026

here's the page for advent of code 2026: [https://adventofcode.com/2026](https://adventofcode.com/2026)

## Code

All the exercises will be made in CPython
which means you need both a C compiler, and a python interpreter.

normally, if I do everything right, each day should be executable using python -m

No python dependencies will be needed directly

To run everything, I personnaly use uv, but you can use any environment.

A python version 3.12+ may be required, and 3.14 may not be usable.

However, my code could be basic enough to work in these versions

### Using uv to use the project

(assuming you have uv)

```bash
uv init --python 3.13.9
uv venv
source .venv/bin/activate
```

then just run python -m day_01

the compilation might not use the right version if you don't activate venv

## Compilation

The compilation of each individual modules will be made using cmake

here's how you'd compile one day:

```bash
cmake -S day_01 -B build && cmake --build build --parallel
```

and here's how you'd compile everything:

```bash
cmake -S . -B build && cmake --build build --parallel
```

## Usage

As said above, the puzzles could be launched via python -m

```bash
python -m day_01
```

running a day as is will give the answer for both parts

you can also define the parts to execute, by putting "1" or "2" as arguments

the -h flag will describe the puzzle

a -d flag will display the time of each answers

```bash
python -m day_01 1 # does only the first part
python -m day_02 2 # does only the second part
```
