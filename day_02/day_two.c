/*
 * Advent of Code day 2
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 2\n"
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
"- Part 1: you have letters r, o, y, g, b, v.\n"
"going from r to o takes 1 move, and going from r to r takes 6.\n"
"you need to compute the total distance travaled, assuming you start at r\n"
"vbgyor is 30 for example\n"
"- Part 2: you have to re-arrange the letters to have to most distance.\n"
"you still start at red, so, if you're at the red, the most optimal is going to a red tile again.\n"
"'vbgyor' is re-arranged to rvbgyo, since that achieves 6+5+5+5+5+5 so 31 steps\n"
"The part 2 could be done in-place, but i decided to print the sorted string\n"
"";

typedef struct {
    wchar_t dest;
    int position;
} step_t;

step_t STEPS[] = {
    {L'r', 0},
    {L'o', 1},
    {L'y', 2},
    {L'g', 3},
    {L'b', 4},
    {L'v', 5},
    {L'\0', 0},
};

static unsigned long long compute_score_of_wchar_t(wchar_t *string, Py_ssize_t size)
{
    int position = 0;
    unsigned long long total_moved = 0;
    int j = 0;

    for (Py_ssize_t i = 0; i < size; i++) {
        if (string[i] == L'\n' || string[i] == L'\r') {
            break;
        }
        for (j = 0; STEPS[j].dest != L'\0' && STEPS[j].dest != string[i]; j++);
        if (STEPS[j].dest == L'\0') {
            continue; // skip invalid char
        }
        do {
            position++;
            total_moved++;
            if (position >= 6) position %= 6;
        } while (position != STEPS[j].position);
    }
    return total_moved;
}

static void part1(void)
{
    PyObject *input = read_input("inputs/day_02.txt");

    if (!input) {
        return;
    }
    Py_ssize_t size;
    wchar_t *input_as_wstring = PyUnicode_AsWideCharString(input, &size);

    Py_DECREF(input);
    if (!input_as_wstring) {
        return;
    }
    printf("Day 2, part one answer: %llu\n", compute_score_of_wchar_t(input_as_wstring, size));
    PyMem_Free(input_as_wstring);
}

static void part2(void)
{
    PyObject *input = read_input("inputs/day_02.txt");

    if (!input) {
        return;
    }
    int position = 0; // you always start at red
    int j = 0;

    Py_ssize_t size;
    wchar_t *input_as_wstring = PyUnicode_AsWideCharString(input, &size);

    Py_DECREF(input);
    Py_ssize_t counts[6] = {0};


    if (!input_as_wstring) {
        return;
    }
    for (Py_ssize_t i = 0; i < size; i++) {
        if (input_as_wstring[i] == L'\n' || input_as_wstring[i] == L'\r') {
            break;
        }
        for (j = 0; STEPS[j].dest != L'\0' && STEPS[j].dest != input_as_wstring[i]; j++);
        if (STEPS[j].dest == L'\0') {
            continue; // skip invalid char
        }
        counts[STEPS[j].position]++;
    }


    // The optimal way is always:
    // Take your own color, if there isn't any more, go to one less, ...
    Py_ssize_t i = 0;
    position = 0;
    do {
        while (counts[position] != (Py_ssize_t)0) {
            input_as_wstring[i] = STEPS[position].dest;
            counts[position]--;
            i++;
        }
        position--;
        if (position < 0) position += 6;
    } while (position > 0);
    if (i < size) {
        input_as_wstring[i] = '\0';
        size = i;
    }
    fprintf(stderr, "sorted string: %ls\n", input_as_wstring);
    printf("Day 2, part two answer: %llu\n", compute_score_of_wchar_t(input_as_wstring, size));
    PyMem_Free(input_as_wstring);
}

#include "../day_00/main.c"

static PyMethodDef day_one_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 2"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_one_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_two",
    .m_doc = "Advent of Code day 2 module.",
    .m_size = -1,
    .m_methods = day_one_methods,
};

PyMODINIT_FUNC
PyInit_day_two(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_one_module);

    if (!module) return NULL;

    return module;
}
