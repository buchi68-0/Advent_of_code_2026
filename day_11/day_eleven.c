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

static void part1(void)
{
    PyObject *module = PyImport_ImportModule("day_11.day_eleven_parser");

    if (!module) return;
    PyObject *solver = PyObject_GetAttrString(module, "solve");
    Py_DECREF(module);
    if (!solver) return;
    PyObject *new_tuple = Py_BuildValue("(i)", 2026);

    PyObject_Call(solver, new_tuple, NULL);
    Py_DECREF(new_tuple);
    return;
}

static void part2(void)
{
    /* you'd have to go backwards
     * you have a list of possible values (up to this point)
     * then reversly apply them to the previous line.
     * if this line has a condition, for each value (that would reach 2026) you'd have to check if multiple values can go there
     * e.g.
     * acc = acc + 5 if acc < 1996
     * acc = acc + 26
     * here, when going backwards, you have "2026 = acc + 26" or "acc = 2000"
     * so your list's [2000]
     * then a condition strucks. there are two possible values: acc and acc + 5
     * here, you notice that 2000 doesn't respect the condition, so it stays.
     * you also can see that 2000 - 5 (1995) does respect the condition, so it gets added
     * the solution: [2000, 1995]
     */
    return;
}

#include "../day_00/main.c"

static PyMethodDef day_eleven_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 10"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_eleven_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_eleven",
    .m_doc = "Advent of Code day 10 module.",
    .m_size = -1,
    .m_methods = day_eleven_methods,
};

PyMODINIT_FUNC
PyInit_day_eleven(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_eleven_module);

    if (!module) return NULL;

    return module;
}
