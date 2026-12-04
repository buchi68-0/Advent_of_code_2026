/*
 * Advent of Code day 3
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 3\n"
"usage: python -m %ls [<options>]\n"
"Options:\n"
"- 1 => only show answer for the first part\n"
"- 2 => only show answer for the second part\n"
"- -h, --help => show this help\n"
"- -d, --debug => prints time per task\n"
"\n"
"if 1 and 2 are present, both are printed\n"
"By default all 2 parts are done\n"
"\n"
"Goal of the day:\n"
"- Part 1: find squares in a grid (only corners)\n"
"e.g.:\n"
"#...#\n"
".....\n"
".....\n"
".....\n"
"#...#\n"
"this is one square.\n"
"- Part 2: also find the squares, but they can be rotated\n"
"e.g.:\n"
".#...\n"
"....#\n"
".....\n"
"#....\n"
"...#.\n"
"or:\n"
"..#..\n"
".....\n"
"#...#\n"
".....\n"
"..#..\n"
"";

static void part1(void)
{
    PyObject *input = read_input("inputs/day_03.txt");

    if (!input) {
        return;
    }
    PyObject *input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);
    if (!input_as_list) return;
    int size;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, &size);
    if (!input_as_wstring || !input_as_wstring[0]) {
        return;
    }
    Py_DecRef(input_as_list);
    int line_size = (int)wcslen(input_as_wstring[0]);

    unsigned long long nb_squares = 0;

    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < line_size - 1; j++) {
            int max_sq_size = Py_MIN(size - i, line_size - j);
            if (input_as_wstring[i][j] != L'#') continue;
            for (int k = 1; k < max_sq_size; k++) {
                if (input_as_wstring[i + k][j] == L'#' &&
                    input_as_wstring[i][j + k] == L'#' &&
                    input_as_wstring[i + k][j + k] == L'#') {
                    nb_squares++;
                }
            }
        }
    }

    printf("Day 3, part one answer: %llu\n", nb_squares);
    for (int i = 0; i < size; i++) PyMem_Free(input_as_wstring[i]);
    PyMem_Free(input_as_wstring);
}

static void part2(void)
{
    PyObject *input = read_input("inputs/day_03.txt");

    if (!input) {
        return;
    }
    PyObject *input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);
    if (!input_as_list) return;
    int size;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, &size);
    if (!input_as_wstring || !input_as_wstring[0]) {
        return;
    }
    Py_DecRef(input_as_list);
    int line_size = (int)wcslen(input_as_wstring[0]);

    unsigned long long nb_squares = 0;

    for (int i = 0; i < size - 1; i++) {
        for (int j = 0; j < line_size - 1; j++) {
            int max_sq_size = Py_MIN(size - i, line_size - j);
            for (int k = 1; k < max_sq_size; k++) {
                for (int l = 0; l < k; l++) {
                    if (input_as_wstring[i][j + l] == L'#' &&
                        input_as_wstring[i + k - l][j] == L'#' &&
                        input_as_wstring[i + l][j + k] == L'#' &&
                        input_as_wstring[i + k][j + k - l] == L'#') {
                        nb_squares++;
                    }
                }
            }
        }
    }

    printf("Day 3, part two answer: %llu\n", nb_squares);
    for (int i = 0; i < size; i++) PyMem_Free(input_as_wstring[i]);
    PyMem_Free(input_as_wstring);
}

#include "../day_00/main.c"

static PyMethodDef day_three_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 3"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_three_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_three",
    .m_doc = "Advent of Code day 3 module.",
    .m_size = -1,
    .m_methods = day_three_methods,
};

PyMODINIT_FUNC
PyInit_day_three(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_three_module);

    if (!module) return NULL;

    return module;
}
