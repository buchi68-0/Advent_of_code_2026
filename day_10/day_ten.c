/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 10\n"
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

/* input is multiple regions (char ****), and each region (char ***) composed of multiple grid (char **)*/
static char ****get_input(int *out_len)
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

static void part1(void)
{
    /* goal: count the fewest ammount of steps
     * for each robots (steps S) to go to shelters (setps @)
     * method: use A* on each region
     * hard part: parsing
     */
}

static void part2(void)
{
    /* preshot: part2 is part1, but for each region, all robots follow the same moves
     * (so you have to block the movement of rboots that would go into walls (#))
     * (and use a better A*)
     */
}

#include "../day_00/main.c"

static PyMethodDef day_ten_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 10"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_ten_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_ten",
    .m_doc = "Advent of Code day 10 module.",
    .m_size = -1,
    .m_methods = day_ten_methods,
};

PyMODINIT_FUNC
PyInit_day_ten(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_ten_module);

    if (!module) return NULL;

    return module;
}
