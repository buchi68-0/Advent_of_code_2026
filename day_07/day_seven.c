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
            return curr;
        }
    }
    return NULL;
}

PyObject *solve_for_point(PyObject *dict, PyObject *key, PyObject *visited);

static PyObject *solve_for_tuple(PyObject *dict, PyObject *value, PyObject *visited)
{
    PyObject *value_of_left = solve_for_point(dict, PyTuple_GetItem(value, 0), visited);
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
        PyObject *value_of_right = solve_for_point(dict, PyTuple_GetItem(value, 1), visited);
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

int solve_unknown(PyObject *dict, PyObject *key, PyObject *visited);

/*
 * tries recusrively to find the position of the point with id "key"
 * replacces the value inside dict when achived
 */
PyObject *solve_for_point(PyObject *dict, PyObject *key, PyObject *visited)
{
    PyObject *value = PyDict_GetItem(dict, key);
    PyObject *new_tuple;

    if (!value) {
        if (solve_unknown(dict, key, visited) < 0) return NULL;
        return get_key_coordinates(dict, key);
    }

    if (get_key_coordinates(dict, key)) {
        return get_key_coordinates(dict, key);
    }
    Py_ssize_t max_i = PyList_Size(value);
    for (Py_ssize_t i = 0; i < max_i; i++) {
        new_tuple = solve_for_tuple(dict, PyList_GetItem(value, i), visited);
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
    PySys_FormatStdout("dict: %S\n", dict);
    PyObject *shovel_key = PyUnicode_FromString("SHOVEL");
    if (!shovel_key) goto error;
    PyObject *shovel_coords = solve_for_point(dict, shovel_key, NULL);
    Py_DECREF(shovel_key);
    if (!shovel_coords) goto error;
    PySys_FormatStdout("Day 7, part one answer: %S\n", shovel_coords);
error:
    Py_DECREF(dict);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

/*
 * Tries to solve the unknown of the dict
 * Method:
 * you create a set of visited nodes
 * you find all references of this node.
 * final case:
 * - you find a reference like "A is at (x, y) and A is B + offset"
 * - if you do, you can say that B is A + offset.
 * - or, you have "A is at (x1, y1)", "C is at (x2, y2)" and "A is between B and C"
 * - if you do, you know that B is at (2x1 - x2, 2y1 - y2) (C + 2(A-C))
 * if a point is already in the visited state, it is not checked.
 * the dict is filled with the unknown references.
 */
int solve_unknown(PyObject *dict, PyObject *key, PyObject *visited)
{
    if (PySet_Contains(visited, key) == 1) {PySys_FormatStderr("Solve of key %S is cancelled because it is in visited (%S)\n", key, visited); return -1;}
    PySet_Add(visited, key);
    PyObject *listOfReferences = PyList_New(0); // list[tuple[str, tuple[int, int] | tuple[str, str]]]
    PyObject *items = PyDict_Items(dict);
    PyObject *curr_item;
    PyObject *curr_list;
    PyObject *curr_tuple;
    Py_ssize_t max_i = PyList_Size(items);

    for (Py_ssize_t i = 0; i < max_i; i++) {
        curr_item = PyList_GetItem(items, i);
        curr_list = PyTuple_GetItem(curr_item, 1);

        Py_ssize_t max_j = PyList_Size(curr_list);
        for (Py_ssize_t j = 0; j < max_j; j++) {
            curr_tuple = PyList_GetItem(curr_list, j);
            if (PyUnicode_Check(PyTuple_GetItem(curr_tuple, 0)) &&
                PyUnicode_EqualToUTF8(PyTuple_GetItem(curr_tuple, 0), PyUnicode_AsUTF8(key))
            ) {
                PyObject *new_tuple = Py_BuildValue("(OO)", PyTuple_GetItem(curr_item, 0), PyTuple_GetItem(curr_tuple, 1));
                PyList_Append(listOfReferences, new_tuple);
                Py_DECREF(new_tuple);
                // no matter what the second value is
            } else if (PyUnicode_Check(PyTuple_GetItem(curr_tuple, 1)) &&
                PyUnicode_EqualToUTF8(PyTuple_GetItem(curr_tuple, 1), PyUnicode_AsUTF8(key))
            ) {
                PyObject *new_tuple = Py_BuildValue("(OO)", PyTuple_GetItem(curr_item, 0), PyTuple_GetItem(curr_tuple, 0));
                PyList_Append(listOfReferences, new_tuple);
                Py_DECREF(new_tuple);
            }
        }
    }
    max_i = PyList_Size(listOfReferences);
    PySys_FormatStderr("key: %S ; references: %S\n", key, listOfReferences);
    PyObject *coords = NULL;
    for (Py_ssize_t i = 0; i < max_i; i++) {
        curr_tuple = PyList_GetItem(listOfReferences, i);
        PySys_FormatStdout("Initiating solve for key %S\n",  PyTuple_GetItem(curr_tuple, 0));
        coords = solve_for_point(dict, PyTuple_GetItem(curr_tuple, 0), visited);
        if (!coords) {
            PySys_FormatStderr("Failed to solve key %S\n", PyTuple_GetItem(curr_tuple, 0));
            continue; // not solved
        } else {
            PySys_FormatStderr("Solved key %S: %S\n", PyTuple_GetItem(curr_tuple, 0), get_key_coordinates(dict, PyTuple_GetItem(curr_tuple, 0)));
            PySet_Clear(visited);
            PySet_Add(visited, key);
        }
        if (PyTuple_Check(PyTuple_GetItem(curr_tuple, 1))) {
            // offset case.
            // note: point at curr_tuple[0] is point key offseted by curr_tuple[1]
            // so point at key is offseted by -curr_tuple[1]
            int x = PyLong_AsInt(PyTuple_GetItem(coords, 0));
            int y = PyLong_AsInt(PyTuple_GetItem(coords, 1));
            int dx = PyLong_AsInt(PyTuple_GetItem(PyTuple_GetItem(curr_tuple, 0), 0));
            int dy = PyLong_AsInt(PyTuple_GetItem(PyTuple_GetItem(curr_tuple, 0), 1));
            PyObject *new_tuple = Py_BuildValue("(ii)",
                x - dx,
                y - dy
            );
            if (!new_tuple) {
                Py_DECREF(listOfReferences);
                return -1;
            }
            PyObject *list = dict_set_default(dict, key);
            if (!list) {
                Py_DECREF(listOfReferences);
                Py_DECREF(new_tuple);
                return -1;
            }
            if (PyList_Append(list, new_tuple) < 0) {
                Py_DECREF(listOfReferences);
                Py_DECREF(new_tuple);
                return -1;
            }
            Py_DECREF(listOfReferences);
            Py_DECREF(new_tuple);
            PySys_FormatStdout("Found solution for point: %S\n", list);
            return 0;
        } else {
            // between case
            // note, point at curr_tuple[0] is between point key and point curr_tuple[1]
            // thus point key is at point_key is at (C + 2(A-C)), with A curr_tuple[0] and C curr_tuple[1]
            PySys_FormatStdout("Initiating solve for key %S\n",  PyTuple_GetItem(curr_tuple, 1));
            PyObject *coords1 = solve_for_point(dict, PyTuple_GetItem(curr_tuple, 1), visited);
            if (!coords1) {
                PySys_FormatStderr("Failed to solve key %S\n", PyTuple_GetItem(curr_tuple, 1));
                continue; // not solved
            } else {
                PySet_Clear(visited);
                PySet_Add(visited, key);
                PySys_FormatStderr("Solved key %S: %S\n", PyTuple_GetItem(curr_tuple, 1), get_key_coordinates(dict, PyTuple_GetItem(curr_tuple, 1)));
            }
            int x1 = PyLong_AsInt(PyTuple_GetItem(coords, 0));
            int y1 = PyLong_AsInt(PyTuple_GetItem(coords, 1));
            int x2 = PyLong_AsInt(PyTuple_GetItem(coords1, 0));
            int y2 = PyLong_AsInt(PyTuple_GetItem(coords1, 1));

            PyObject *new_tuple = Py_BuildValue("(ii)", 2 * x1 - x2, 2 * y1 - y2);
            if (!new_tuple) {
                Py_DECREF(listOfReferences);
                return -1;
            }
            PyObject *list = dict_set_default(dict, key);
            if (!list) {
                Py_DECREF(listOfReferences);
                Py_DECREF(new_tuple);
                return -1;
            }
            if (PyList_Append(list, new_tuple) < 0) {
                Py_DECREF(listOfReferences);
                Py_DECREF(new_tuple);
                return -1;
            }
            Py_DECREF(listOfReferences);
            Py_DECREF(new_tuple);
            PySys_FormatStdout("Found solution for point: %S\n", list);
            return 0;
        }
    }
    Py_DECREF(listOfReferences);
    return -1;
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
    if (!X_key) {
        goto error;
    }
    PyObject *set_ = PySet_New(NULL);
    PyObject *X_coords = solve_for_point(dict, X_key, set_);
    Py_DECREF(set_);
    Py_DECREF(X_key);
    if (!X_coords) {
        fprintf(stderr, "Data cannot solve unknown variables.\n");
        goto error;
    }
    PySys_FormatStdout("Day 7, part two answer: %S\n", X_coords);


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
