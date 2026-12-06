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
"First part: find the middle of an orthographic graph\n"
"Second part: using 3 coordinates, find the coordinate of another point in the graph\n"
"";

static wchar_t **get_input(int *out_len)
{
    PyObject *input = read_input("inputs/day_06.txt");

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

static PyObject *set_default_dict(PyObject *result, PyObject *key)
{
    if (PyDict_Contains(result, key) == 1) return PyDict_GetItem(result, key);
    PyObject *new_set = PySet_New(NULL);

    if (!new_set) return NULL;
    if (PyDict_SetItem(result, key, new_set) < 0) {
        Py_DECREF(new_set);
        return NULL;
    }
    return new_set;
}

static int check_winner(PyObject *results, int *id_of_winner)
{
    int max = 0;
    int id_of_max = -1;
    int set_size = 0;

    PyObject *items = PyDict_Items(results);
    if (!items) {
        return -1;
    }
    Py_ssize_t max_i = PyList_Size(items);
    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *tuple = PyList_GetItem(items, i);
        if (!tuple) {
            break;
        }
        set_size = (int)PySet_GET_SIZE(PyTuple_GetItem(tuple, 1));
        if (set_size < max) {
            continue;
        } else if (set_size == max) {
            id_of_max = -1;
        } else {
            max = set_size;
            id_of_max = PyLong_AsInt(PyTuple_GetItem(tuple, 0));
        }
    }
    Py_DECREF(items);
    (*id_of_winner) = id_of_max;
    return max;
}

/* returns -1 on errors, 1 on "nothing was removed" */
static int remove_occurence_less_than(PyObject *results, int max)
{
    PyObject *listOfRemoval = PyList_New(0);
    int set_size;

    if (!listOfRemoval) return -1;
    PyObject *items = PyDict_Items(results);
    if (!items) {
        Py_DECREF(listOfRemoval);
        return -1;
    }
    Py_ssize_t max_i = PyList_Size(items);
    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *tuple = PyList_GetItem(items, i);
        if (!tuple) {
            break;
        }
        set_size = (int)PySet_GET_SIZE(PyTuple_GetItem(tuple, 1));
        if (set_size < max) {
            if (PyList_Append(listOfRemoval, PyTuple_GetItem(tuple, 0)) < 0) {
                Py_DECREF(listOfRemoval);
                Py_DECREF(items);
                return -1;
            }
        }
    }
    Py_DECREF(items);
    max_i = PyList_Size(listOfRemoval);
    if (max_i == 0) {
        Py_DECREF(listOfRemoval);
        return 1;
    }
    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *key = PyList_GetItem(listOfRemoval, i);
        if (!key) break;
        PyObject *iter = PyObject_GetIter(PyDict_GetItem(results, key));
        PyObject *value;
        if (!iter) {
            Py_DECREF(listOfRemoval);
            return -1;
        }
        while ((value = PyIter_Next(iter))) {
            PySet_Discard(PyDict_GetItem(results, value), key);
            Py_DECREF(value);
        }
        Py_DECREF(iter);
    }
    Py_DECREF(listOfRemoval);
    return 0;
}

static PyObject *make_graph(void)
{
    int size;
    wchar_t **input = get_input(&size);
    int j = 0;
    int id = 0;
    int link;
    PyObject *new_key;
    PyObject *new_value;
    PyObject *set_to_incr;
    PyObject *also_set_to_incr;

    if (!input) return NULL;
    PyObject *results = PyDict_New(); // dict[int, set[int]]. tells which node is connected to who
    if (!results) goto error;

    /* Fills the results dict */
    for (int i = 0; i < size; i++) {
        j = 0;
        id = 0;
        while (input[i][j] != L'-' && input[i][j] != L'\0') {
            id *= 10;
            id += input[i][j] - '0';
            j++;
        }
        if (input[i][j] == '\0') continue;
        j++;
        new_key = PyLong_FromLong((long)id);
        if (!new_key) {
            Py_DECREF(results);
            goto error;
        }
        set_to_incr = set_default_dict(results, new_key);
        if (!set_to_incr) {
            Py_DECREF(results);
            Py_DECREF(new_key);
            goto error;
        }
        while (input[i][j] != L'\0') {
            link = 0;
            while (input[i][j] != L',' && input[i][j] != L'\0') {
                link *= 10;
                link += input[i][j] - '0';
                j++;
            }
            if (input[i][j] != L'\0') j++; // skips comma character
            new_value = PyLong_FromLong(link);
            if (!new_value) {
                Py_DECREF(results);
                Py_DECREF(new_key);
                goto error;
            }
            also_set_to_incr = set_default_dict(results, new_value);
            if (!also_set_to_incr) {
                Py_DECREF(results);
                Py_DECREF(new_key);
                Py_DECREF(new_value);
                goto error;
            }
            if (PySet_Add(set_to_incr, new_value) < 0 ||
                PySet_Add(also_set_to_incr, new_key) < 0
            ) {
                Py_DECREF(results);
                Py_DECREF(new_key);
                Py_DECREF(new_value);
                goto error;
            }
        }
    }
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return results;
error:
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return NULL;
}

static void part1(void)
{
    int j = 0;
    int id = 0;
    int link;

    PyObject *results = make_graph();
    if (!results) return;

    /*
     * Since the graph is orthogonal,
     * there is only 4 links per node
     * to find the middle:
     *  we need to find the one with most connections ?
     * if multiple are conneced the max times,
     * remove each nodes that are not connected the max they can
     * do that until the debate is solved,
     * if 2/4 share the middle (rare, but possible) an error will be raised
     */
    int res = 0;
    int max;
    int id_found;
    while (1) {
        max = check_winner(results, &id_found);
        if (max < 0) {
            Py_DECREF(results);
            goto error;
        }
        if (id_found != -1) {
            res = id_found;
            break;
        }
        res = remove_occurence_less_than(results, max);
        if (res < 0) {
            Py_DECREF(results);
            goto error;
        }
        if (res > 0) {
            PyErr_SetString(PyExc_ValueError, "Ortogonal graph has multiple centers");
            Py_DECREF(results);
            goto error;
        }
   }
    // PySys_FormatStdout("dict: %S\n", results);
    printf("Day 6, part one answer: %d\n", res);
    Py_DECREF(results);
error:
   return;
}

/* Calculates the smallest number of nodes from ``from`` to ``to`` using a BFS */
static int distance_to_node(
    PyObject *graph, // dict[int, set[int]]
    int from,
    int to
)
{
    PyObject *queue = PyList_New(0); // list[tuple[int, int]]
    PyObject *visited = PySet_New(NULL); // set[int]
    PyObject *curr_node; // tuple[int, int]
    PyObject *new_node; // tuple[int, int]
    PyObject *iter; // Iterator[int]
    PyObject *graph_connection; // int
    int min_dist = -1;
    int curr_dist;

    if (!queue || !visited) goto end;

    new_node = PyLong_FromLong(from);
    if (!new_node || PySet_Add(visited, new_node) < 0) {
        Py_XDECREF(new_node);
        goto end;
    }
    Py_DECREF(new_node);

    new_node = Py_BuildValue("(ii)", from, 0);
    if (!new_node || PyList_Append(queue, new_node) < 0) {
        Py_XDECREF(new_node);
        goto end;
    }
    Py_DECREF(new_node);

    while (PyList_Size(queue) != 0) {
        curr_node = PyList_GetItem(queue, 0);
        if (!curr_node) {
            goto end;
        }

        Py_INCREF(curr_node);
        PySequence_DelItem(queue, 0);

        curr_dist = PyLong_AsInt(PyTuple_GetItem(curr_node, 1));

        if (PyLong_AsInt(PyTuple_GetItem(curr_node, 0)) == to) {
            min_dist = curr_dist;
            Py_DECREF(curr_node);
            break;
        }

        iter = PyObject_GetIter(
            PyDict_GetItem(graph, PyTuple_GetItem(curr_node, 0))
        );
        Py_DECREF(curr_node);

        if (!iter) {
            goto end;
        }

        while ((graph_connection = PyIter_Next(iter))) {
            // Skip already visited nodes.
            int contains = PySet_Contains(visited, graph_connection);

            if (contains < 0) {
                Py_DECREF(graph_connection);
                Py_DECREF(iter);
                goto end;
            }

            if (contains) {
                Py_DECREF(graph_connection);
                continue;
            }

            // Mark visited before enqueueing.
            if (PySet_Add(visited, graph_connection) < 0) {
                Py_DECREF(graph_connection);
                Py_DECREF(iter);
                goto end;
            }

            new_node = Py_BuildValue("(Oi)", graph_connection, curr_dist + 1);

            if (!new_node || PyList_Append(queue, new_node) < 0) {
                Py_DECREF(graph_connection);
                Py_XDECREF(new_node);
                Py_DECREF(iter);
                goto end;
            }

            Py_DECREF(new_node);
            Py_DECREF(graph_connection);
        }

        Py_DECREF(iter);

        if (PyErr_Occurred()) goto end;
    }

end:
    Py_XDECREF(queue);
    Py_XDECREF(visited);

    return PyErr_Occurred() ? -1 : min_dist;
}

static const int ax = 47, ay = 30; // position of known point with id 1
static const int bx = 29, by = 59; // position of known point with id 2
static const int cx = 56, cy = 35; // position of known point with id 3

/* uses triangulation to find a list of potential positions for point ``points``
 * Method: calculate the distance between point ``point`` and points 1, 2 and 3
 * with these distances, make 3 diamond shapes, and intersect all these
 * there you go: you have a list of candidates coordinates for your ``point``
 */
static PyObject *triangulate(PyObject *graph, int point)
{
    int d1 = distance_to_node(graph, 1, point);
    int d2 = distance_to_node(graph, 2, point);
    int d3 = distance_to_node(graph, 3, point);

    if (d1 < 0 || d2 < 0 || d3 < 0) {
        return NULL;
    }
    PyObject *diamond1 = PySet_New(NULL); // set[tuple[int, int]]
    PyObject *diamond2 = PySet_New(NULL); // set[tuple[int, int]]
    PyObject *diamond3 = PySet_New(NULL); // set[tuple[int, int]]
    PyObject *result = PySet_New(NULL); // set[tuple[int, int]]
    PyObject *new_tuple; // tuple[int, int]

    if (!diamond1 || !diamond2 || !diamond3 || !result) {
        goto error;
    }
    for (int dx = -d1; dx <= d1; dx++) {
        int dy = d1 - abs(dx);
        new_tuple = Py_BuildValue("(ii)", ax + dx, ay + dy);
        if (!new_tuple ||
            PySet_Add(diamond1, new_tuple) < 0
        ) {
                Py_DECREF(new_tuple);
                goto error;
        }
        Py_DECREF(new_tuple);
        new_tuple = Py_BuildValue("(ii)", ax + dx, ay - dy);
        if (!new_tuple ||
            PySet_Add(diamond1, new_tuple) < 0
        ) {
                Py_XDECREF(new_tuple);
                goto error;
        }
    }

    for (int dx = -d2; dx <= d2; dx++) {
        int dy = d2 - abs(dx);
        new_tuple = Py_BuildValue("(ii)", bx + dx, by + dy);
        if (!new_tuple ||
            PySet_Add(diamond2, new_tuple) < 0
        ) {
                Py_DECREF(new_tuple);
                goto error;
        }
        Py_DECREF(new_tuple);
        new_tuple = Py_BuildValue("(ii)", bx + dx, by - dy);
        if (!new_tuple ||
            PySet_Add(diamond2, new_tuple) < 0
        ) {
                Py_XDECREF(new_tuple);
                goto error;
        }
    }

    for (int dx = -d3; dx <= d3; dx++) {
        int dy = d3 - abs(dx);
        new_tuple = Py_BuildValue("(ii)", cx + dx, cy + dy);
        if (!new_tuple ||
            PySet_Add(diamond3, new_tuple) < 0
        ) {
                Py_DECREF(new_tuple);
                goto error;
        }
        Py_DECREF(new_tuple);
        new_tuple = Py_BuildValue("(ii)", cx + dx, cy - dy);
        if (!new_tuple ||
            PySet_Add(diamond3, new_tuple) < 0
        ) {
                Py_XDECREF(new_tuple);
                goto error;
        }
    }

    /* Fuse sets */
    PyObject *iter = PyObject_GetIter(diamond1);
    if (!iter) goto error;
    while ((new_tuple = PyIter_Next(iter))) {
        if (PySet_Contains(diamond2, new_tuple) == 1 && PySet_Contains(diamond3, new_tuple) == 1) {
            if (PySet_Add(result, new_tuple) < 0) {
                Py_DECREF(new_tuple);
                Py_DECREF(iter);
                goto error;
            }
        }
        Py_DECREF(new_tuple);
    }
    if (PyErr_Occurred()) {
        goto error;
    }

    Py_DECREF(diamond1);
    Py_DECREF(diamond2);
    Py_DECREF(diamond3);
    return result;
error:
    Py_DECREF(graph);
    Py_XDECREF(diamond1);
    Py_XDECREF(diamond2);
    Py_XDECREF(diamond3);
    Py_XDECREF(result);
    return NULL;
}

/* Returns a dict[int, tuple[int, int]], for each points of which the triangulation found a perfect match */
static PyObject *find_all_points_one_possibility(PyObject *graph)
{
    PyObject *ret = PyDict_New(); // dict[int, tuple[int, int]]
    PyObject *items = PyDict_Items(graph); // list[tuple[int, tuple[int, int]]]
    PyObject *temp; // set[tuple[int, int]]
    Py_ssize_t max_i = PyList_Size(items);

    if (!ret || !items) {
        Py_XDECREF(ret);
        Py_XDECREF(items);
        return NULL;
    }
    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *key = PyTuple_GetItem(PyList_GetItem(items, i), 0);
        temp = triangulate(graph, PyLong_AsInt(key));
        if (!temp) continue; // point will not help us
        if (PySet_Size(temp) == 1) {
            PyObject *iter = PyObject_GetIter(temp);
            if (iter) {
                PyObject *dest = PyIter_Next(iter);
                if (dest) {
                    PyDict_SetItem(ret, key, dest); // if this fails, it's just one less data.
                    Py_DECREF(dest);
                }
                Py_DECREF(iter);
            }
        }
        Py_DECREF(temp);
    }
    Py_DECREF(items);
    return ret;
}

/* uses all known point with their position to find the real position of point with id 2026 */
static PyObject *n_angulate(PyObject *graph, PyObject *known_positions, int point)
{
    int d;

    PyObject *result = PySet_New(NULL);
    PyObject *items = PyDict_Items(known_positions);

    PyObject *diamond = NULL;
    PyObject *iter = NULL;
    PyObject *new_tuple = NULL;

    int first_diamond = 1;

    if (!result || !items) {
        goto error;
    }

    Py_ssize_t n = PyList_Size(items);

    for (Py_ssize_t i = 0; i < n; i++) {
        PyObject *item = PyList_GET_ITEM(items, i);

        PyObject *id_obj = PyTuple_GET_ITEM(item, 0);
        PyObject *position = PyTuple_GET_ITEM(item, 1);

        int known_point = PyLong_AsInt(id_obj);

        int x = PyLong_AsInt(PyTuple_GET_ITEM(position, 0));
        int y = PyLong_AsInt(PyTuple_GET_ITEM(position, 1));

        d = distance_to_node(graph, known_point, point);

        // the point cannot help us
        if (d < 0) {
            if (PyErr_Occurred()) {
                goto error;
            }
            continue;
        }

        // Create the diamond around the known coordinates.
        diamond = PySet_New(NULL);

        if (!diamond) {
            goto error;
        }

        for (int dx = -d; dx <= d; dx++) {
            int dy = d - abs(dx);

            new_tuple = Py_BuildValue("(ii)", x + dx, y + dy);

            if (!new_tuple || PySet_Add(diamond, new_tuple) < 0) {
                Py_XDECREF(new_tuple);
                goto error;
            }

            Py_DECREF(new_tuple);

            new_tuple = Py_BuildValue("(ii)", x + dx, y - dy);

            if (!new_tuple || PySet_Add(diamond, new_tuple) < 0) {
                Py_XDECREF(new_tuple);
                goto error;
            }

            Py_DECREF(new_tuple);
        }

        // The first valid diamond initializes the candidates.
        if (first_diamond) {
            Py_DECREF(result);
            result = diamond;
            diamond = NULL;

            first_diamond = 0;
            continue;
        }

        // Intersect result with the new diamond.
        iter = PyObject_GetIter(result);

        if (!iter) {
            goto error;
        }

        Py_DECREF(result);
        result = PySet_New(NULL);

        if (!result) {
            goto error;
        }

        while ((new_tuple = PyIter_Next(iter))) {
            int contains = PySet_Contains(diamond, new_tuple);

            if (contains < 0) {
                Py_DECREF(new_tuple);
                Py_DECREF(iter);
                iter = NULL;
                goto error;
            }

            if (contains == 1) {
                if (PySet_Add(result, new_tuple) < 0) {
                    Py_DECREF(new_tuple);
                    Py_DECREF(iter);
                    iter = NULL;
                    goto error;
                }
            }

            Py_DECREF(new_tuple);
        }

        Py_DECREF(iter);
        iter = NULL;

        if (PyErr_Occurred()) {
            goto error;
        }

        Py_DECREF(diamond);
        diamond = NULL;

        // No candidates left: no need to continue.
        if (PySet_Size(result) == 0) {
            break;
        }
    }

    Py_DECREF(items);

    // No reachable known positions.
    if (first_diamond) {
        PyErr_SetString(
            PyExc_RuntimeError,
            "Cannot triangulate point: no reachable known positions."
        );

        Py_DECREF(result);
        return NULL;
    }

    return result;

error:
    Py_XDECREF(iter);
    Py_XDECREF(new_tuple);
    Py_XDECREF(diamond);
    Py_XDECREF(items);
    Py_XDECREF(result);

    return NULL;
}

/*
 * for part 2, we need to find the position of node 2026
 * using the coordinates of points 1, 2 and 3 (given, see above)
 * Method: use triangulation to find all points of which we are certain of the coordinates
 * then use all these points to "n-angulate" the point with id 2026
 */
static void part2(void)
{
    PyObject *graph = make_graph(); // dict[int, set[int]]
    if (!graph) return;

    PyObject *test = find_all_points_one_possibility(graph); // dict[int, tuple[int, int]]
    if (!test) goto error;
    PyObject *affined_set = n_angulate(graph, test, 2026); // set[tuple[int, int]]
    if (!affined_set) {
        Py_DECREF(test);
        goto error;
    }

    if (PySet_GET_SIZE(affined_set) != 1) {
        if (!PyErr_Occurred()) {
            PyErr_SetString(PyExc_RuntimeError, "Graph is not a valid full grid, and thus result is not 100%% certain");
        }
    }

    PySys_FormatStdout("Day 6, part two answer: %S\n", affined_set);
    Py_DECREF(affined_set);
    Py_DECREF(test);
error:
    Py_DECREF(graph);
}

#include "../day_00/main.c"

static PyMethodDef day_six_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 6"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_six_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_six",
    .m_doc = "Advent of Code day 6 module.",
    .m_size = -1,
    .m_methods = day_six_methods,
};

PyMODINIT_FUNC
PyInit_day_six(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_six_module);

    if (!module) return NULL;

    return module;
}
