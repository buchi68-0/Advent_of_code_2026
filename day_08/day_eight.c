/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 8\n"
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
"";

static wchar_t **get_input(int *out_len)
{
    PyObject *input = read_input("inputs/day_08.txt");

    if (!input) {
        return NULL;
    }
    PyObject *input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);
    if (!input_as_list) return NULL;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, out_len);
    if (!input_as_wstring) {
        return NULL;
    }
    Py_DECREF(input_as_list);
    return input_as_wstring;
}

static wchar_t *parse_actual_seed(wchar_t **input, int *start, int *len)
{
    int i = 0;

    if (!input) return NULL;
    while (input[0][i] != L':') i++;
    i += 2;
    wchar_t *string_returned = PyMem_Calloc(wcslen(&input[0][i]) + 1, sizeof(wchar_t));
    if (!string_returned) return NULL;
    wcscpy(string_returned, &input[0][i]);
    i = 0;
    while (input[1][i] != L':') i++;
    i += 2;
    (*start) = 0;
    while (input[1][i] != L'\0') {
        (*start) *= 10;
        (*start) += (input[1][i] - L'0');
        i++;
    }
    i = 0;
    while (input[2][i] != L':') i++;
    i += 2;
    (*len) = 0;
    while (input[2][i] != L'\0') {
        (*len) *= 10;
        (*len) += (input[2][i] - L'0');
        i++;
    }
    return string_returned;
}

static wchar_t *fill_password(wchar_t *hold_pass, int start, int len)
{
    int size = wcslen(hold_pass);
    int index = 0;

    while (size <= (start + len)) {
        for (int i = index * 2; i >= index; i--) {
            hold_pass[size] = hold_pass[i];
            size++;
        }
        index++;
    }
    return (hold_pass + start - 1);
}

static void part1(void)
{
    int size;
    wchar_t **input = get_input(&size);
    wchar_t *seed;
    int start;
    int len;

    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    seed = parse_actual_seed(input, &start, &len);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    if (!seed) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    wchar_t *hold_password = PyMem_Calloc((start + len) * 2, sizeof(wchar_t));
    if (!hold_password) {
        PyMem_Free(seed);
        if (!PyErr_Occurred()) PyErr_NoMemory();
        return;
    }
    wcscpy(hold_password, seed);
    printf("Day 8, part one answer: %.*ls\n", len, fill_password(hold_password, start, len));
    PyMem_Free(seed);
    PyMem_Free(hold_password);
}

static wchar_t get_char_at_pos(wchar_t *seed, unsigned long long size, unsigned long long seed_size)
{
    /*
     * Method:
     * if size <= seed size, you give the char of the seed
     * else remove seed_size from size
     * you then match size in the Sequence of sum of integers
     * (0, 1, 3, 6, 10, ...)
     * (0 <= size < 1 or 1 <= size < 3; ...)
     * note y, the position size in the sequence
     * (0 => 0, 1 => 1, 2 => 1, 3 => 2, 4 => 2, 5 => 2, 6 => 3, ...)
     * you get z, the position of size in the sub-sequence
     * (0 => 0, 1 => 0, 2 => 1, 3 => 0, 4 => 1, 5 => 2, 6 => 0, ...)
     * the final position in the seed is: 2y - z
     * (call recusively if you get a position greater than or equal to the seed).
     */
    if (size < seed_size) {
        return seed[size];
    }
    unsigned long long x = 0;
    unsigned long long incr = 1;
    unsigned long long y = 0;
    unsigned long long z;
    size -= seed_size;
    while (x + incr <= size) {
        x += incr;
        incr++;
        y++;
    }
    // x is the number in the sum sequence (i.e., 1, 3, 6, 10, ...)
    z = size - x; // x is less than size, and less than y
    return get_char_at_pos(seed, 2 * y - z, seed_size);
}

static void part2(void)
{
    int size;
    wchar_t **input = get_input(&size);
    wchar_t *seed;
    int start;
    int len;

    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    seed = parse_actual_seed(input, &start, &len);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    if (!seed) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    unsigned long long real_start = (unsigned long long)start + 100000000000000ULL - 1ULL;
    unsigned long long seed_size = (unsigned long long)wcslen(seed);

    printf("Day 8, part two answer: ");
    for (int i = 0; i < len; i++) {
        printf("%lc", get_char_at_pos(seed, real_start, seed_size));
        real_start++;
    }
    printf("\n");
    return;
}

#include "../day_00/main.c"

static PyMethodDef day_eight_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 8"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_eight_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_eight",
    .m_doc = "Advent of Code day 8 module.",
    .m_size = -1,
    .m_methods = day_eight_methods,
};

PyMODINIT_FUNC
PyInit_day_eight(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_eight_module);

    if (!module) return NULL;

    return module;
}
