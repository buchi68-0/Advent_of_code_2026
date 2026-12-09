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

static void part1(void)
{
    int size;
    wchar_t **input = get_input(&size);

    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}

}

static void part2(void)
{
    int size;
    wchar_t **input = get_input(&size);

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
