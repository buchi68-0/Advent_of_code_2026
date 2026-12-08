/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 6\n"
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
    PyObject *input = read_input("inputs/day_07.txt");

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

static PyObject *dict_set_default(PyObject *dict, PyObject *key)
{
    if (PyDict_GetItem(dict, key)) return PyDict_GetItem(dict, key);
    PyObject *new_list = PyList_New(0);

    if (!new_list) return NULL;
    if (PyDict_SetItem(dict, key, new_list) < 0) {
        Py_DECREF(new_list);
        return NULL;
    }
    Py_DECREF(new_list);
    return new_list;
}

static int handle_line(
    PyObject *coordinates, // dict[str, list[tuple[int, int] | tuple[str, str] | tuple[str, tuple[int, int]]]]
    wchar_t *line
)
{
    PyObject *line_to_str = PyUnicode_FromWideChar(line, wcslen(line));
    PyObject *lines_separated = PyUnicode_Split(line_to_str, PyUnicode_FromString(" "), (Py_ssize_t)-1);
    int size;
    wchar_t **final = sys_argv_to_db_pointer(lines_separated, &size);

    Py_DECREF(line_to_str);
    if (!wcscmp(final[2], L"at")) {
        int x = 0;
        int x_flag = 1;
        int y = 0;
        int y_flag = 1;
        size_t j = 0;
        while (final[3][j] != L'\0' && final[3][j] != L',') {
            if (final[3][j] == L'+') {j++; continue;}
            if (final[3][j] == L'-') {x_flag = -1; j++; continue;}
            x *= 10;
            x += final[3][j] - L'0';
            j++;
        }
        j++;
        while (final[3][j] != L'\0' && final[3][j] != L',') {
            if (final[3][j] == L'+') {j++; continue;}
            if (final[3][j] == L'-') {y_flag = -1; j++; continue;}
            y *= 10;
            y += final[3][j] - L'0';
            j++;
        }
        j++;

        PyObject *new_tuple = Py_BuildValue("(ii)", x * x_flag, y * y_flag);
        PyObject *dict_list = dict_set_default(coordinates, PyList_GetItem(lines_separated, 0));
        PyList_Append(dict_list, new_tuple);
        Py_DECREF(new_tuple);
    } else if (!wcscmp(final[2], L"between")) {
        PyObject *new_tuple = Py_BuildValue("(OO)", PyList_GetItem(lines_separated, 3), PyList_GetItem(lines_separated, 5));
        PyObject *dict_list = dict_set_default(coordinates, PyList_GetItem(lines_separated, 0));
        PyList_Append(dict_list, new_tuple);
        Py_DECREF(new_tuple);
    } else {
        int x = 0;
        int x_flag = 1;
        int y = 0;
        int y_flag = 1;
        size_t j = 0;
        while (final[2][j] != L'\0' && final[2][j] != L',') {
            if (final[2][j] == L'+') {j++; continue;}
            if (final[2][j] == L'-') {x_flag = -1; j++; continue;}
            x *= 10;
            x += final[2][j] - L'0';
            j++;
        }
        j++;
        while (final[2][j] != L'\0' && final[2][j] != L',') {
            if (final[2][j] == L'+') {j++; continue;}
            if (final[2][j] == L'-') {y_flag = -1; j++; continue;}
            y *= 10;
            y += final[2][j] - L'0';
            j++;
        }
        j++;

        PyObject *new_tuple = Py_BuildValue("(O(ii))", PyList_GetItem(lines_separated, 4), x_flag * x, y_flag * y);
        PyObject *dict_list = dict_set_default(coordinates, PyList_GetItem(lines_separated, 0));
        PyList_Append(dict_list, new_tuple);
        Py_DECREF(new_tuple);
    }
    for (int i = 0; final[i]; i++) PyMem_Free(final[i]);
    PyMem_Free(final);
    Py_DECREF(lines_separated);
    return 0;
}

// Returns the tuple of coordinates of dict[key]
// returns NULL if the coordinates are not known
static PyObject *get_key_coordinates(PyObject *dict, PyObject *key)
{
    PyObject *value = PyDict_GetItem(dict, key);
    PyObject *curr;

    if (!value) return NULL;
    Py_ssize_t max_i = PyList_Size(value);
    for (Py_ssize_t i = 0; i < max_i; i++) {
        curr = PyList_GetItem(value, i);
        if (!curr) return NULL;
        if (PyLong_Check(PyTuple_GetItem(curr, 0))) {
            Py_INCREF(curr);
            return curr;
        }
    }
    return NULL;
}

PyObject *solve_for_point(PyObject *dict, PyObject *key);

static PyObject *solve_for_tuple(PyObject *dict, PyObject *value)
{
    PyObject *value_of_left = solve_for_point(dict, PyTuple_GetItem(value, 0));
    if (!value_of_left) return NULL;
    if (PyTuple_Check(PyTuple_GetItem(value, 1))) {
        PyObject *offset = PyTuple_GetItem(value, 1);
        // point offsetted case
        int x = PyLong_AsInt(PyTuple_GetItem(value_of_left, 0));
        int dx = PyLong_AsInt(PyTuple_GetItem(offset, 0));
        int y = PyLong_AsInt(PyTuple_GetItem(value_of_left, 1));
        int dy = PyLong_AsInt(PyTuple_GetItem(offset, 1));

        Py_DECREF(value_of_left);
        PyObject *new_tuple = Py_BuildValue("(ii)", x + dx, y + dy);
        return new_tuple; // has to be decrefed
    } else {
        PyObject *value_of_right = solve_for_point(dict, PyTuple_GetItem(value, 1));
        if (!value_of_right) {
            Py_DECREF(value_of_left);
            return NULL;
        }
        int x1 = PyLong_AsInt(PyTuple_GetItem(value_of_left, 0));
        int x2 = PyLong_AsInt(PyTuple_GetItem(value_of_right, 0));
        int y1 = PyLong_AsInt(PyTuple_GetItem(value_of_left, 1));
        int y2 = PyLong_AsInt(PyTuple_GetItem(value_of_right, 1));

        Py_DECREF(value_of_left);
        Py_DECREF(value_of_right);
        PyObject *new_tuple = Py_BuildValue("(ii)", (x1 + x2) / 2, (y1 + y2) / 2);
        return new_tuple; // has to be decrefed
    }
}

/*
 * tries recusrively to find the position of the point with id "key"
 * replacces the value inside dict when achived
 */
PyObject *solve_for_point(PyObject *dict, PyObject *key)
{
    PyObject *value = PyDict_GetItem(dict, key);
    PyObject *new_tuple;

    if (!value) {
        return NULL;
    }

    new_tuple = get_key_coordinates(dict, key);
    if (new_tuple) {
        return new_tuple;
    }
    Py_ssize_t max_i = PyList_Size(value);
    for (Py_ssize_t i = 0; i < max_i; i++) {
        new_tuple = solve_for_tuple(dict, PyList_GetItem(value, i));
        if (new_tuple) {
            if (PyList_Append(value, new_tuple) < 0) {
                return NULL;
            }
            return new_tuple;
        }
    }
    return NULL;
}

static void part1(void)
{
    PyObject *dict = PyDict_New();
    int size;
    wchar_t **input = get_input(&size);

    for (int i = 0; input[i]; i++) {
        handle_line(dict, input[i]);
    }
    // PySys_FormatStdout("dict: %S\n", dict);
    PyObject *shovel_key = PyUnicode_FromString("SHOVEL");
    if (!shovel_key) goto error;
    PyObject *shovel_coords = solve_for_point(dict, shovel_key);
    Py_DECREF(shovel_key);
    if (!shovel_coords) goto error;
    PySys_FormatStdout("Day 7, part one answer: %S\n", shovel_coords);
error:
    Py_DECREF(dict);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

static int solve_with_equation(PyObject *dict, PyObject *key)
{
    /*
     * here's the goal:
     * instead of taking the graph, we use equation.
     * we take all variables used from key in the dict, until we cannot find any more references
     * we place all equations in a matrix, were each number i,j is the coefficient from the variable i, at equation j
     * Concrete example:
     * A in middle of B and C => 2A - B - C = 0
     * A is +14,+0 of B => A - B = (14, 0)
     * C is at (20, 0)
     * we solve x first:
     * /| A | B | C | || Result
     * 1| 2 |-1 |-1 | || 0
     * 2| 1 |-1 | 0 | || 14
     * 3| 0 | 0 | 1 | || 20
     * we then use gaussian elimination to find the solution
     * add row 3 into row 1, so row 1 becomes [2, -1, 0] [20]
     * multiply row 2 by 2, so row 2 becomes [2, -2, 0] [28]
     * subtract row 1 from row 2, so row 2 bomes [0, -1, 0] [8]
     * multiple row 2 by -1, so row 2 becomes [0, 1, 0] [-8]
     * now we known, that Ax is 20, and Bx is -8
     * In reality, we only need to find the correct chain of everts to find A's result (B doesn't matter)
     * the solving should be the exact same for y, so we can re-use it
     */
}

static void part2(void)
{
    PyObject *dict = PyDict_New();
    int size;
    wchar_t **input = get_input(&size);

    for (int i = 0; input[i]; i++) {
        handle_line(dict, input[i]);
    }
    // PySys_FormatStdout("dict: %S\n", dict);
    PyObject *X_key = PyUnicode_FromString("X");
    if (!X_key) goto error;
    PyObject *X_coords = solve_for_point(dict, X_key);
    Py_DECREF(X_key);
    if (!X_coords) goto error;
    PySys_FormatStdout("Day 7, part one answer: %S\n", X_coords);
    // The problem is: in the way to solve X, there is a variable that doesn't exist in the graph. We need to make something more complete.
    // PySys_FormatStdout("dict: %S\n", dict);
error:
    Py_DECREF(dict);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

#include "../day_00/main.c"

static PyMethodDef day_seven_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 6"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_seven_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_seven",
    .m_doc = "Advent of Code day 6 module.",
    .m_size = -1,
    .m_methods = day_seven_methods,
};

PyMODINIT_FUNC
PyInit_day_seven(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_seven_module);

    if (!module) return NULL;

    return module;
}
