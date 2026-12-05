/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 5\n"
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
"You have a microwave with buttons and a display\n"
"Operations:\n"
"[A] -> appends A to the display\n"
"[*A] and [/A] -> multiple/divide the display result by A\n"
"[oct] -> changes display to its octal form\n"
"[bksp] -> removes the last character in the display\n"
"[A->B] -> replaces all occurence of A by B\n"
"the different buttons are in the input\n"
"Note: the buttons are hard-capped to one digit each (so every occurence of A and B in the examples are 1 digits)\n"
"also, letters would break\n"
"\n"
"First part:\n"
"Find all possible numbers from using 3 buttons (any, so you can press the same one multiple times)\n"
"\n"
"Second part:\n"
"Find all possible number, from using any buttons\n"
"\n"
"For part 1, you just try all possibilities\n"
"(You could also use part2's structure, with a cap on depth)\n"
"\n"
"For part 2, I personnaly made a 'tree' like structure:\n"
"Store the first displays in a queue, then pop queue, then make all possible results with that display\n"
"I only append in the list the results I haven't gotten yet.\n"
"\n"
"The display is capped to 4 digits, so 0 <= result < 10000\n"
"(else part 2 would be infinite)\n"
"\n"
"Developper note:\n"
"In the code, the Python Set object used to store all different results can be printed by uncommenting 2 lines\n"
"in day_five.c, lines 213 and 349 (lines starting with //)\n"
"";

static PyObject *space_str;
static PyObject *linefeed_str;
static PyObject *cariage_return_str;
static PyObject *empty_str;

static wchar_t **get_input(int *out_len)
{
    PyObject *input = read_input("inputs/day_05.txt");

    if (!input) {
        return NULL;
    }
    PyObject *input_without_linefeed = PyUnicode_Replace(input, linefeed_str, empty_str, (Py_ssize_t)-1);
    Py_DECREF(input);
    if (!input_without_linefeed) return NULL;
    PyObject *input_without_lines = PyUnicode_Replace(input_without_linefeed, cariage_return_str, empty_str, (Py_ssize_t)-1);
    Py_DECREF(input_without_linefeed);
    if (!input_without_lines) return NULL;
    PyObject *input_as_list = PyUnicode_Split(input_without_lines, space_str, (Py_ssize_t)-1);
    Py_DECREF(input_without_lines);
    if (!input_as_list) return NULL;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, out_len);
    if (!input_as_wstring) {
        return NULL;
    }
    Py_DECREF(input_as_list);
    return input_as_wstring;
}

static int handle_operation(char *display, wchar_t *op)
{
    unsigned long long int_conv;
    unsigned long long op_conv;
    char buffer[256] = {0};

    if (op[1] == L'*') {
        op_conv = op[2] - L'0';
        int_conv = atoll(display);
        int_conv *= op_conv;
        snprintf(buffer, 256, "%llu", int_conv);
        if (strlen(buffer) > 4) {
            return 1;
        }
        strcpy(display, buffer);
        return 0;
    } else if (op[1] == L'/') {
        op_conv = op[2] - L'0';
        int_conv = atoll(display);
        int_conv /= op_conv;
        snprintf(buffer, 256, "%llu", int_conv);
        if (strlen(buffer) > 4) {
            return 1;
        }
        strcpy(display, buffer);
        return 0;
    } else if (!wcscmp(op, L"[oct]")) {
        int_conv = atoll(display);
        snprintf(buffer, 256, "%llo", int_conv);
        if (strlen(buffer) > 4) {
            return 1;
        }
        strcpy(display, buffer);
    } else if (!wcscmp(op, L"[bksp]")) {
        int len = strlen(display);
        if (len == 1) {
            display[0] = '0';
            return 0;
        }
        display[len - 1] = '\0';
        return 0;
    } else if (op[2] == L']') {
        int len = strlen(display);
        if (len == 1 && display[0] == '0') {
            display[0] = (char)(op[1] - L'0' + '0');
            return 0;
        }
        if (len == 4) {
            return 1;
        }
        display[len] = (char)(op[1] - L'0' + '0');
    } else {
        int to_change = op[1] - L'0';
        int result = op[4] - L'0';
        char to_change_c = (char)to_change + '0';
        char result_c = (char)result + '0';

        for (int i = 0; display[i]; i++) {
            if (display[i] == to_change_c) {
                display[i] = result_c;
            }
        }
        return 0;
    }
}

static int do_n_digits(int n, wchar_t **input, int size, PyObject *results)
{
    int indexes[n];
    char display[256];
    int to_print = 0;
    int to_change = 0;

    for (int i = 0; i < n; i++) indexes[i] = 0;
    while (indexes[0] < size) {
        memset(display, 0, 256);
        display[0] = '0';
        to_print = 0;
        for (int i = 0; i < n; i++) {
            if (handle_operation(display, input[indexes[i]]) == 1) {
                to_print = 1;
                to_change = i;
                break;
            }
        }
        if (to_print == 0) {
            long long res = atoll(display);
            PyObject *new_int = PyLong_FromLongLong(res);
            if (!new_int) {
                return -1;
            }
            if (PySet_Add(results, new_int) < 0) {
                Py_DECREF(new_int);
                return -1;
            }
            to_change = n - 1;
        } // to_print being one means one got cancelled. if one got cancelled, the sequence has been found with n-1
        // if to_print, one got cancelled. If we only change the last digit, it will also block, because only the first like 4-5 block are cancelled.
        // that where to_change get's into play: it changes another spot
        for (int j = to_change + 1; j < n; j++) {
            indexes[j] = 0;
        }
        for (int j = to_change; j >= 0; j--) {
            indexes[j]++;
            if (indexes[j] < size) break;
            if (j != 0) indexes[j] = 0;
        }
    }
    return 0;
}

static void part1(void)
{
    int size;
    wchar_t **input = get_input(&size);

    if (!input) return;
    PyObject *results = PySet_New(NULL);
    if (!results) goto error;

    do_n_digits(1, input, size, results);
    do_n_digits(2, input, size, results);
    do_n_digits(3, input, size, results);    
    unsigned long long res = 0;
    PyObject *iter = PyObject_GetIter(results);
    PyObject *item;
    if (!iter) {
        Py_DECREF(results);
        goto error;
    }
    while ((item = PyIter_Next(iter))) {
        res += PyLong_AsLongLong(item);
        Py_DECREF(item);
    }
    // PySys_FormatStdout("Set: %S\n", results);
    printf("Day 2, part one answer: %llu\n", res);
    Py_DECREF(results);
error:
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
}

static int solve_everything_with_tree(wchar_t **input, int size, PyObject *results)
{
    PyObject *listOfNodes = PyList_New((Py_ssize_t)0); // list[str], stores the display
    char buffer[256] = {0};
    long long res = 0;
    PyObject *new_int;
    PyObject *tempo_str;
    PyObject *curr_str;
    Py_ssize_t n = 0;
    const char *alloc_buffer;

    if (!listOfNodes) return -1;
    for (int i = 0; i < size; i++) {
        memset(buffer, 0, 256);
        buffer[0] = '0';
        handle_operation(buffer, input[i]);
        res = atoll(buffer);
        new_int = PyLong_FromLongLong(res);
        if (!new_int) {
            Py_DECREF(listOfNodes);
            return -1;
        }
        if (PySet_Contains(results, new_int)) {
            Py_DECREF(new_int);
        } else {
            if (PySet_Add(results, new_int) < 0) {
                Py_DECREF(new_int);
                Py_DECREF(listOfNodes);
                return -1;
            }
            tempo_str = PyUnicode_FromString(buffer);
            if (!tempo_str) {
                Py_DECREF(listOfNodes);
                Py_DECREF(new_int);
                return -1;
            }
            if (PyList_Append(listOfNodes, tempo_str) < 0) {
                Py_DECREF(listOfNodes);
                Py_DECREF(new_int);
                Py_DECREF(tempo_str);
                return -1;
            }
        }
    }

    while (PyList_Size(listOfNodes) != 0) {
        n = PyList_Size(listOfNodes);
        curr_str = PyList_GetItem(listOfNodes, n - 1);

        if (curr_str == NULL) {
            Py_DECREF(listOfNodes);
            fprintf(stderr, "could not get item from list\n");
            fprintf(stderr, "n: %zu\n", n);
            return -1;
        }
        alloc_buffer = PyUnicode_AsUTF8(curr_str);
        Py_INCREF(curr_str);
        if (PySequence_DelItem(listOfNodes, n - 1) < 0) {
            fprintf(stderr, "could not make delete item from sequence\n");
            Py_DECREF(listOfNodes);
            Py_DECREF(curr_str);
            return -1;
        }
        for (int i = 0; i < size; i++) {
            memset(buffer, 0, 256);
            buffer[0] = '0';
            memcpy(buffer, alloc_buffer, strlen(alloc_buffer));
            handle_operation(buffer, input[i]);
            res = atoll(buffer);
            new_int = PyLong_FromLongLong(res);
            if (!new_int) {
                Py_DECREF(listOfNodes);
                fprintf(stderr, "could not make new int\n");
                return -1;
            }
            if (PySet_Contains(results, new_int)) {
                Py_DECREF(new_int);
            } else {
                if (PySet_Add(results, new_int) < 0) {
                    fprintf(stderr, "could not add result\n");
                    Py_DECREF(new_int);
                    Py_DECREF(listOfNodes);
                    return -1;
                }
                tempo_str = PyUnicode_FromString(buffer);
                if (!tempo_str) {
                    fprintf(stderr, "could not make new string\n");
                    Py_DECREF(listOfNodes);
                    Py_DECREF(new_int);
                    return -1;
                }
                if (PyList_Append(listOfNodes, tempo_str) < 0) {
                    fprintf(stderr, "could not append to list\n");
                    Py_DECREF(listOfNodes);
                    Py_DECREF(new_int);
                    Py_DECREF(tempo_str);
                    return -1;
                }
            }
        }
        Py_DECREF(curr_str);
    }
    return 0;
}

static void part2(void)
{
    int size;
    wchar_t **input = get_input(&size);

    if (!input) return;
    PyObject *results = PySet_New(NULL);
    if (!results) goto error;

    if (solve_everything_with_tree(input, size, results) < 0) {
        fprintf(stderr, "solve failed !\n");
    };
    unsigned long long res = 0;
    PyObject *iter = PyObject_GetIter(results);
    PyObject *item;
    if (!iter) {
        Py_DECREF(results);
        goto error;
    }
    while ((item = PyIter_Next(iter))) {
        res += PyLong_AsLongLong(item);
        Py_DECREF(item);
    }
    // PySys_FormatStdout("Set: %S\n", results);
    printf("Day 2, part two answer: %llu\n", res);
    Py_DECREF(results);
error:
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
}

#include "../day_00/main.c"

static PyMethodDef day_five_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 5"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_five_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_five",
    .m_doc = "Advent of Code day 5 module.",
    .m_size = -1,
    .m_methods = day_five_methods,
};

PyMODINIT_FUNC
PyInit_day_five(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    space_str = PyUnicode_FromString(" ");
    linefeed_str = space_str ? PyUnicode_FromString("\n") : NULL;
    cariage_return_str = linefeed_str ? PyUnicode_FromString("\r") : NULL;
    empty_str = cariage_return_str ? PyUnicode_FromString("") : NULL;

    if (!cariage_return_str) {
        return NULL;
    }

    PyObject *module = PyModule_Create(&day_five_module);

    if (!module) return NULL;

    return module;
}
