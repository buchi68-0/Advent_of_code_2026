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

> [!IMPORTANT]
> the compilation might not use the right version if you don't activate venv
>
> So make sure your activated environment is the one that your python command will use.

> [!TIP]
> The compiled binaries are of the form `<filename>.cpython-<python version>-<arch>-<os>.<lib extension>`
>
> Thus you can check the "`<python version>`" part,
> for example 313,
> to check if the libraries have been compiled correctly

## Compilation

The compilation of each individual modules will be made using cmake

here's how you'd compile one day:

```bash
cmake -S day_01 -B day_01/build && cmake --build day_01/build
```

and here's how you'd compile everything:

```bash
cmake -S . -B build-all && cmake --build build-all --parallel
```

To compile only one day, pass its directory name with `AOC_DAY`:

```bash
cmake -S . -B build-selected -DAOC_DAY=day_01 && cmake --build build-selected --parallel
```

> [!NOTE]
> Use a different build directory when changing the CMake source directory;
>
> CMake cannot reuse a build cache previously configured for a different source tree.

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
python -m day_01 2 # does only the second part
```

## AI Usage for this project

Since the CPython language is kind of obscure, just when you learn it,
I do use AI, but only to know how C API python calls work, **NOT FOR THE ACTUAL PUZZLES**

Here's an example of prompts I made (day 1):

| Prompt | Answer |
| --- | --- |
| How to get a function from a module | PyObject_GetAttr or PyObject_GetAttrString, like any object |
| How do I use a custom key for the sorted builtin | use the "key" key-word argument for sorted |
| Compiler says I gave `PyObject (*)(PyObject *)` for the builtin func, why ? | you need to make a Callable |
| How do I make a Callable from C func | Use PyCFunction_New, using a PyModuleDef with your C func, using METH_O since it takes only one arg |

Here's an example of things NOT made using AI (day 1):

- Using dicts to count for each keys their occurence
- using the 2-uple list returned by "PyDict_Items" to get a pair of key and number of occurences
- using the sorted builtin, which uses only the second item of the 2-uple for sorting
- using the key-word "reversed" with Py_True for phase 1, so the first 3 elements are the more frequent
- copying the part1 for part2, but changing the "reversed" keyword to Py_False since I need the smallest first

I also do use AI for the CMakeLists.txt
