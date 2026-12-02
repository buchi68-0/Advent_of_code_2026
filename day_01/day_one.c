/*
 * Advent of Code day 1
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 1\n"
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
"Find the 3 most common (phase 1) or 3 least common (phase 2)"
" values in a list, and multiply these values\n"
"";

static PyObject *builtins_module;
static PyObject *key_func;

static PyObject *read_input(void)
{
    PyObject *f = PyObject_CallFunction(PyObject_GetAttrString(builtins_module, "open"), "s", "inputs/day_01.txt");
    PyObject *r;

    if (!f) {
        return NULL;
    }
    r = PyObject_CallMethod(f, "read", NULL);
    PyObject_CallMethod(f, "close", NULL);
    if (!r) {
        return NULL;
    }
    return r;
}

static PyObject *dict_value_sort(PyObject *Py_UNUSED(self), PyObject *arg)
{
    // arg is the tuple (key, value)
    PyObject *value = PyTuple_GetItem(arg, 1);

    if (value == NULL)
        return NULL;

    Py_INCREF(value);
    return value;
}

static void part1(void)
{
    PyObject *input = read_input();
    PyObject *input_as_list;
    PyObject *tmp;
    PyObject *dict;
    PyObject *zero;
    PyObject *one;
    PyObject *default_;
    PyObject *new_int;
    PyObject *curr_item;
    size_t nb_lines;

    if (!input) return;
    input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);

    if (!input_as_list) return;
    nb_lines = PyList_Size(input_as_list);

    /* conversion into list of ints */
    for (Py_ssize_t i = 0; i < nb_lines; i++) {
        tmp = PyLong_FromUnicodeObject(PyList_GetItem(input_as_list, i), 10);

        if (!tmp) {
            Py_DECREF(input_as_list);
            return;
        }
        PyList_SetItem(input_as_list, i, tmp);
    }

    dict = PyDict_New();
    one = PyLong_FromLong(1L);
    zero = PyLong_FromLong(0L);
    if (!dict || !one || !zero) {
        Py_XDECREF(input_as_list);
        Py_XDECREF(dict);
        Py_XDECREF(zero);
        Py_XDECREF(one);
        return;
    }

    for (Py_ssize_t i = 0; i < nb_lines; i++) {
        curr_item = PyList_GetItem(input_as_list, i);

        default_ = PyDict_SetDefault(dict, curr_item, zero);
        new_int = PyNumber_Add(default_, one);

        Py_DECREF(default_);
        PyDict_SetItem(dict, curr_item, new_int);
    }
    Py_DECREF(one);
    Py_DECREF(zero);
    Py_DECREF(input_as_list);

    PyObject *list_of_items = PyDict_Items(dict);
    Py_DECREF(dict);
    PyObject *sorted_func = PyObject_GetAttrString(builtins_module, "sorted");
    PyObject *args = PyTuple_Pack(1, list_of_items);
    PyObject *kwargs = PyDict_New();
    if (!list_of_items || !sorted_func || !args || !kwargs
        || PyDict_SetItemString(kwargs, "key", key_func) < 0
        || PyDict_SetItemString(kwargs, "reverse", Py_True) < 0) {
        Py_XDECREF(sorted_func);
        Py_XDECREF(list_of_items);
        Py_XDECREF(args);
        Py_XDECREF(kwargs);
        return;
    }
    PyObject *sorted_items = PyObject_Call(
        sorted_func,
        args,
        kwargs
    );

    Py_DECREF(list_of_items);
    Py_DECREF(sorted_func);
    Py_DECREF(args);
    Py_DECREF(kwargs);

    if (!sorted_items || PyList_Size(sorted_items) < 3) {
        return;
    }

    PyObject *Value1 = PyTuple_GetItem(PyList_GetItem(sorted_items, 0), 0);
    PyObject *Value2 = PyTuple_GetItem(PyList_GetItem(sorted_items, 1), 0);
    PyObject *Value3 = PyTuple_GetItem(PyList_GetItem(sorted_items, 2), 0);

    unsigned long long result = PyLong_AsUnsignedLongLong(Value1) *
    PyLong_AsUnsignedLongLong(Value2) *
    PyLong_AsUnsignedLongLong(Value3);

    Py_DECREF(sorted_items);
    PySys_FormatStdout("Day 1, Part one result: %llu\n", result);
    return;
}

static void part2(void)
{
    PyObject *input = read_input();
    PyObject *input_as_list;
    PyObject *tmp;
    PyObject *dict;
    PyObject *zero;
    PyObject *one;
    PyObject *default_;
    PyObject *new_int;
    PyObject *curr_item;
    size_t nb_lines;

    if (!input) return;
    input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);

    if (!input_as_list) return;
    nb_lines = PyList_Size(input_as_list);

    /* conversion into list of ints */
    for (Py_ssize_t i = 0; i < nb_lines; i++) {
        tmp = PyLong_FromUnicodeObject(PyList_GetItem(input_as_list, i), 10);

        if (!tmp) {
            Py_DECREF(input_as_list);
            return;
        }
        PyList_SetItem(input_as_list, i, tmp);
    }

    dict = PyDict_New();
    one = PyLong_FromLong(1L);
    zero = PyLong_FromLong(0L);
    if (!dict || !one || !zero) {
        Py_XDECREF(input_as_list);
        Py_XDECREF(dict);
        Py_XDECREF(zero);
        Py_XDECREF(one);
        return;
    }

    for (Py_ssize_t i = 0; i < nb_lines; i++) {
        curr_item = PyList_GetItem(input_as_list, i);

        default_ = PyDict_SetDefault(dict, curr_item, zero);
        new_int = PyNumber_Add(default_, one);

        Py_DECREF(default_);
        PyDict_SetItem(dict, curr_item, new_int);
    }
    Py_DECREF(one);
    Py_DECREF(zero);
    Py_DECREF(input_as_list);

    PyObject *list_of_items = PyDict_Items(dict);
    Py_DECREF(dict);
    PyObject *sorted_func = PyObject_GetAttrString(builtins_module, "sorted");
    PyObject *args = PyTuple_Pack(1, list_of_items);
    PyObject *kwargs = PyDict_New();
    if (!list_of_items || !sorted_func || !args || !kwargs
        || PyDict_SetItemString(kwargs, "key", key_func) < 0
        || PyDict_SetItemString(kwargs, "reverse", Py_False) < 0) {
        Py_XDECREF(sorted_func);
        Py_XDECREF(list_of_items);
        Py_XDECREF(args);
        Py_XDECREF(kwargs);
        return;
    }
    PyObject *sorted_items = PyObject_Call(
        sorted_func,
        args,
        kwargs
    );

    Py_DECREF(list_of_items);
    Py_DECREF(sorted_func);
    Py_DECREF(args);
    Py_DECREF(kwargs);

    if (!sorted_items || PyList_Size(sorted_items) < 3) {
        return;
    }

    PyObject *Value1 = PyTuple_GetItem(PyList_GetItem(sorted_items, 0), 0);
    PyObject *Value2 = PyTuple_GetItem(PyList_GetItem(sorted_items, 1), 0);
    PyObject *Value3 = PyTuple_GetItem(PyList_GetItem(sorted_items, 2), 0);

    unsigned long long result = PyLong_AsUnsignedLongLong(Value1) *
    PyLong_AsUnsignedLongLong(Value2) *
    PyLong_AsUnsignedLongLong(Value3);

    Py_DECREF(sorted_items);
    PySys_FormatStdout("Day 1, Part two result: %llu\n", result);
    return;
}

static PyObject *main(PyObject *Py_UNUSED(self), PyObject *Py_UNUSED(args))
{
    PyObject *argv;
    int ac;
    wchar_t **av;
    struct timespec t1;
    struct timespec t2;

    argv = PySys_GetObject("argv");
    av = sys_argv_to_db_pointer(argv, &ac);
    if (!av) {
        return NULL;
    }

    int flags = parse_args(ac, av);
    if (flags & HELP) {
        printf(HELP_MESSAGE, ac > 0 ? av[0] : L"day_01");
        for (int i = 0; i < ac; i++) PyMem_Free(av[i]);
        PyMem_Free(av);
        Py_Exit(0);
    }

    for (int i = 0; i < ac; i++) PyMem_Free(av[i]);
    PyMem_Free(av);

    PyObject *number = PyLong_FromLong(100);

    PySys_FormatStdout("test ? this should be 100: %S\n", number);

    if (PyErr_Occurred()) {
        PyErr_Print();
        Py_RETURN_NONE;
    }
    if (flags & PHASE1) {
        if (flags & FLAG_DEBUG) {
            timespec_get(&t1, TIME_UTC);
        }
        part1();
        if (flags & FLAG_DEBUG) {
            timespec_get(&t2, TIME_UTC);
            printf("Time for phase 1: ");
            print_time(&t1, &t2);
        }
        if (PyErr_Occurred()) {
            PyErr_Print();
            Py_RETURN_NONE;
        }
    }
    if (flags & PHASE2) {
        if (flags & FLAG_DEBUG) {
            timespec_get(&t1, TIME_UTC);
        }
        part2();
        if (flags & FLAG_DEBUG) {
            timespec_get(&t2, TIME_UTC);
            printf("Time for phase 2: ");
            print_time(&t1, &t2);
        }
        if (PyErr_Occurred()) {
            PyErr_Print();
            Py_RETURN_NONE;
        }
    }
    Py_RETURN_NONE;
}

static PyMethodDef day_one_methods[] = {
    {"main", &main, METH_NOARGS, "main entry point of day 1"},
    {NULL, NULL, 0, NULL}
};

static PyMethodDef key_def = {
    "dict value sort",
    &dict_value_sort,
    METH_O,
    "Custom sorting key"
};

static struct PyModuleDef day_one_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_one",
    .m_doc = "Advent of Code day 1 module.",
    .m_size = -1,
    .m_methods = day_one_methods,
};

PyMODINIT_FUNC
PyInit_day_one(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    key_func = PyCFunction_New(&key_def, NULL);
    if (!key_func) return NULL;

    PyObject *module = PyModule_Create(&day_one_module);

    if (!module) return NULL;

    return module;
}
