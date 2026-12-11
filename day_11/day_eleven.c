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

typedef struct {
    long long type; // 1 -> X < value; 0 -> X > value; -1 -> no condition
    long long value;
} condition; // and equation only happens when a condition is true (no condition defaults to true)

typedef struct {
    long long alpha;
    long long value;
} equation; // X = alpha * X + value

typedef struct {
    equation eq;
    condition cond;
} line;

static line *get_input(int *size)
{
    PyObject *module = PyImport_ImportModule("day_11.day_eleven_parser");
    if (!module) return NULL;
    PyObject *parser = PyObject_GetAttrString(module, "parse");
    Py_DECREF(module);
    if (!parser) return NULL;
    PyObject *new_tuple = PyTuple_New(0);
    if (!new_tuple) {
        Py_DECREF(parser);
        return NULL;
    }
    PyObject *returned = PyObject_Call(parser, new_tuple, NULL);
    Py_DECREF(new_tuple);
    Py_DECREF(parser);
    if (!returned) return NULL;
    int Lsize = (int)PyList_Size(returned);
    line *parsed = PyMem_Calloc(Lsize, sizeof(line));
    if (!parsed) {
        Py_DECREF(returned);
        return NULL;
    }
    (*size) = Lsize;
    for (int i = 0; i < Lsize; i++) {
        PyObject *item = PyList_GetItem(returned, i);

        PyObject *eq = PyTuple_GetItem(item, 0);
        PyObject *cond = PyTuple_GetItem(item, 1);
        parsed[i].eq.alpha = PyLong_AsLongLong(PyTuple_GetItem(eq, 0));
        parsed[i].eq.value = PyLong_AsLongLong(PyTuple_GetItem(eq, 1));
        if (Py_IsNone(cond)) {
            parsed[i].cond.type = -1;
        } else {
            parsed[i].cond.type = Py_IsTrue(PyTuple_GetItem(cond, 0)) ? 1 : 0;
            parsed[i].cond.value = PyLong_AsLongLong(PyTuple_GetItem(cond, 1));
        }
        if (PyErr_Occurred()) {
            PyMem_Free(parsed);
            Py_DECREF(returned);
            return NULL;
        }
    }
    Py_DECREF(returned);
    return parsed;
}

typedef struct {
    size_t curr_len;
    size_t max;
    long long values[];
} mini_arr;

// Mini arr has to be dynamically allocated
static int add_value(mini_arr **array, long long value)
{
    mini_arr *arr = (*array);
    if (arr->curr_len >= arr->max) {
        size_t new_size = arr->max ? arr->max * 2 : 1024;
        void *tmp = PyMem_Realloc(arr, new_size * sizeof(long long) + sizeof(mini_arr));
        if (!tmp) return -1;
        arr = tmp;
        arr->max = new_size;
        (*array) = arr;
    }
    arr->values[arr->curr_len] = value;
    arr->curr_len++;
    return 0;
}

static int ensures(mini_arr **array, size_t size)
{
    if ((*array)->max < size) {
        void *tmp = PyMem_Realloc((*array), size * sizeof(long long) + sizeof(mini_arr));
        if (!tmp) return -1;
        (*array) = tmp;
        (*array)->max = size;
    }
    return 0;
}

static int respects_condition(long long value, condition *cond)
{
    if (cond->type == -1) return 1;
    if (cond->type == 1) return (value < cond->value);
    return (value > cond->value);
}

/* return -1 on error, 0 normally, 1 if the change has been made in place (no conditions) */
static int reverse_equation(line *lines, mini_arr *curr_possible_values, mini_arr **out_arr)
{
    long long val;
    long long reverse_val;
    int to_rev = (lines->eq.alpha == -1); // alpha is always 1 or -1

    if (lines->cond.type == -1) {
        for (size_t i = 0; i < curr_possible_values->curr_len; i++) {
            curr_possible_values->values[i] = (to_rev) ? (lines->eq.value - curr_possible_values->values[i]) : (curr_possible_values->values[i] - lines->eq.value);
        }
        return 1;
    }
    if (ensures(out_arr, curr_possible_values->curr_len * 2) < 0) return -1;
    size_t j = 0;
    mini_arr *out_arr_single = (*out_arr);
    for (size_t i = 0; i < curr_possible_values->curr_len; i++) {
        val = curr_possible_values->values[i];
        if (!respects_condition(val, &lines->cond)) {
            out_arr_single->values[j++] = val;
        }
        reverse_val = (to_rev) ? (lines->eq.value - val) : (val - lines->eq.value);
        if (respects_condition(reverse_val, &lines->cond)) {
            out_arr_single->values[j++] = reverse_val;
        }
    }
    out_arr_single->curr_len = j;
    return 0;
}

static void print_lines(line *lines, int nb_lines)
{
    for (int i = 0; i < nb_lines; i++) {
        printf("acc = ");
        if (lines[i].eq.alpha < 0) {
            printf("%lld - %lld*acc", lines[i].eq.value, -lines[i].eq.alpha);
        } else {
            printf("acc*%lld + %lld", lines[i].eq.alpha, lines[i].eq.value);
        }
        if (lines[i].cond.type == 1) {
            printf(" if acc < %lld", lines[i].cond.value);
        } else if (lines[i].cond.type == 0) {
            printf(" if acc > %lld", lines[i].cond.value);
        }
        printf("\n");
    }
}

/* merges multiple lines with no condition */
static line *merge_lines(line *lines, int nb_lines, int *new_nb_lines)
{
    line *returned = PyMem_Calloc(nb_lines, sizeof(line));
    int current_made_is = 0;
    equation current_made;
    int r_i = 0;

    if (!returned) return NULL;
    for (int i = 0; i < nb_lines; i++) {
        if (lines[i].cond.type == -1) {
            if (current_made_is == 0) {
                current_made_is = 1;
                current_made = lines[i].eq;
            } else {
                long long a = current_made.alpha;
                long long b = current_made.value;
                long long c = lines[i].eq.alpha;
                long long d = lines[i].eq.value;
                current_made.alpha = a * c;
                current_made.value = c * b + d;
            }
        } else {
            if (current_made_is) {
                returned[r_i].eq = current_made;
                returned[r_i].cond.type = -1;
                r_i++;
                current_made_is = 0;
            }
            returned[r_i] = lines[i];
            r_i++;
        }
    }
    if (current_made_is) {
        returned[r_i].eq = current_made;
        returned[r_i].cond.type = -1;
        r_i++;
    }
    (*new_nb_lines) = r_i;
    return returned;
}

static long long reverse_equation_no_memory(line *lines, int i, long long value)
{
    long long sum = 0;
    long long nval;

    if (i < 0) return 1LL;
    if (!respects_condition(value, &lines[i].cond)) {
        sum += reverse_equation_no_memory(lines, i - 1, value);
    }
    nval = (lines[i].eq.alpha < 0) ? (lines[i].eq.value - value) : (value - lines[i].eq.value);
    if (respects_condition(nval, &lines[i].cond)) {
        sum += reverse_equation_no_memory(lines, i - 1, nval);
    }
    return sum;
}

static void check_duplicates(mini_arr *arr)
{
    PyObject *set = PySet_New(NULL);

    if (!set) return;
    for (size_t i = 0; i < arr->curr_len; i++) {
        PyObject *key = PyLong_FromLongLong(arr->values[i]);
        if (!key || PySet_Add(set, key) < 0) {
            Py_DECREF(set);
            Py_XDECREF(key);
            return;
        }
        Py_DECREF(key);
    }
    if (PySet_Size(set) != arr->curr_len) {
        printf("duplicates found ! (diff: %zu | %zu)\n", arr->curr_len, PySet_Size(set));
    } else {
        printf("no duplicates.\n");
    }
}

/* does some iterations of reverse_equation, until the main array has size 10M
 * then, take each values of first_arr, and do that again
 * mainly keeps speeds of doing everything at once, but make steps to avoid the use of too much memory
 * returns the ammount of possibilities from i to 0
 * first_arr is freed.
 */
static long long do_until_10M(line *lines, mini_arr *first_arr, int i)
{
    mini_arr *tmp;

    if (i == 0) {
        long long ret = (long long)first_arr->curr_len;
        PyMem_Free(first_arr);
        return ret;
    }
    mini_arr *out_arr = PyMem_Calloc(1, sizeof(mini_arr));
    if (!out_arr) {
        PyMem_Free(first_arr);
        return -1;
    }
    int init_i = i;
    while (i >= 0 && first_arr->curr_len < (size_t)(1024*1024)) {
        // printf("i: %d | nb variables: %zu\n", i, first_arr->curr_len);
        int status = reverse_equation(&lines[i], first_arr, &out_arr);
        if (status < 0 || PyErr_CheckSignals() < 0) goto error;
        if (status == 1) {i--; continue;}
        // not in place, exchange the arrays
        tmp = out_arr;
        out_arr = first_arr;
        first_arr = tmp;
        out_arr->curr_len = 0; // resets the array
        i--;
    }
    // printf("went from %d to %d | nb values: %zu\n", init_i, i, first_arr->curr_len);
    if (i < 0) {
        long long ret = (long long)first_arr->curr_len;
        PyMem_Free(out_arr);
        PyMem_Free(first_arr);
        return ret;
    }
    mini_arr *new_arr;
    long long sum = 0;
    for (size_t j = 0; j < first_arr->curr_len; j++) {
        new_arr = PyMem_Calloc(1, sizeof(mini_arr));
        if (!new_arr || add_value(&new_arr, first_arr->values[j]) < 0) {
            PyMem_Free(new_arr);
            goto error;
        }
        long long ret = do_until_10M(lines, new_arr, i);
        if (ret < 0) goto error;
        // long long ret = reverse_equation_no_memory(lines, i, first_arr->values[j]);
        sum += ret;
    }
    PyMem_Free(first_arr);
    PyMem_Free(out_arr);
    return sum;
error:
    PyMem_Free(out_arr);
    PyMem_Free(first_arr);
    return -1;
}

static long long do_until_10M_print(line *lines, mini_arr *first_arr, int i)
{
    mini_arr *tmp;

    if (i == 0) {
        long long ret = (long long)first_arr->curr_len;
        PyMem_Free(first_arr);
        return ret;
    }
    mini_arr *out_arr = PyMem_Calloc(1, sizeof(mini_arr));
    if (!out_arr) {
        PyMem_Free(first_arr);
        return -1;
    }
    int init_i = i;
    while (i >= 0 && first_arr->curr_len < (size_t)(1024*1024*128)) {
        // printf("i: %d | nb variables: %zu\n", i, first_arr->curr_len);
        int status = reverse_equation(&lines[i], first_arr, &out_arr);
        if (status < 0 || PyErr_CheckSignals() < 0) goto error;
        if (status == 1) {i--; continue;}
        // not in place, exchange the arrays
        tmp = out_arr;
        out_arr = first_arr;
        first_arr = tmp;
        out_arr->curr_len = 0; // resets the array
        i--;
    }
    // printf("went from %d to %d | nb values: %zu\n", init_i, i, first_arr->curr_len);
    if (i < 0) {
        long long ret = (long long)first_arr->curr_len;
        PyMem_Free(out_arr);
        PyMem_Free(first_arr);
        return ret;
    }
    mini_arr *new_arr;
    long long sum = 0;
    printf("(init_i %d -> i %d) making a sum of %zu elements\n", init_i, i, first_arr->curr_len);
    for (size_t j = 0; j < first_arr->curr_len; j++) {
        printf("\033[1K\033[0Giter %zu", j);
        fflush(stdout);
        new_arr = PyMem_Calloc(1, sizeof(mini_arr));
        if (!new_arr || add_value(&new_arr, first_arr->values[j]) < 0) {
            PyMem_Free(new_arr);
            goto error;
        }
        long long ret = do_until_10M(lines, new_arr, i);
        if (ret < 0 || PyErr_CheckSignals() < 0) goto error;
        sum += ret;
    }
    printf("\n");
    PyMem_Free(first_arr);
    PyMem_Free(out_arr);
    return sum;
error:
    printf("\n");
    PyMem_Free(out_arr);
    PyMem_Free(first_arr);
    return -1;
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
    int nb_lines;
    line *lines = get_input(&nb_lines);
    mini_arr *first_arr = PyMem_Calloc(1, sizeof(mini_arr));
    mini_arr *out_arr = PyMem_Calloc(1, sizeof(mini_arr));
    // mini_arr *tmp;

    if (!lines || !first_arr || !out_arr) goto error;
    line *merged = merge_lines(lines, nb_lines, &nb_lines);
    if (!merged) goto error;
    PyMem_Free(lines);
    lines = merged;

    printf("day 11, part two, merged input number of lines: %d\n", nb_lines);
    printf("(please hold)\n");
    /* printf("test? Day 11, part two answer: %lld\n", reverse_equation_no_memory(lines, nb_lines - 1, 2026LL)); */
    if (add_value(&first_arr, 2026LL) < 0) goto error;
    long long ret = do_until_10M_print(lines, first_arr, nb_lines - 1);
    /* for (int i = nb_lines - 1; i >= 0; i--) {
        printf("i: %d | nb variables: %zu\n", i, first_arr->curr_len);
        int status = reverse_equation(&lines[i], first_arr, &out_arr);
        if (status < 0 || PyErr_CheckSignals() < 0) goto error;
        if (status == 1) continue;
        // not in place, exchange the arrays
        tmp = out_arr;
        out_arr = first_arr;
        first_arr = tmp;
        out_arr->curr_len = 0; // resets the array
    } */
    printf("Day 11, part two answer: %lld\n", ret);

error:
    PyMem_Free(lines);
    // PyMem_Free(first_arr);
    PyMem_Free(out_arr);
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
