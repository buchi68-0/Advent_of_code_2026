/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"
#include <numpy/arrayobject.h>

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

static PyObject *gcd_func;
static PyObject *svd;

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

static int add_key_into_dict_and_list(PyObject *list, PyObject *dict, PyObject *str)
{
    int contains = PyDict_Contains(dict, str);
    PyObject *new_index;

    if (contains == -1) return -1;
    if (contains == 0) {
        if (PyList_Append(list, str) < 0) return -1;
        new_index = PyLong_FromSsize_t(PyList_Size(list) - 1);
        if (!new_index || PyDict_SetItem(dict, str, new_index) < 0) return -1;
    }
    return 0;
}

/* gets through all items of dict, and collects EVERY references of any variables
 * in hold_list, puts a list of all keys, in order.
 * In the final matrix, the position of the variables will be in order of this list
 * in hold_dict, there will be a dict which links a key to their index in the list
 */
static int get_all_keys(PyObject *dict, PyObject **hold_list, PyObject **hold_dict, unsigned long long *equation_nb)
{
    PyObject *new_list = PyList_New(0);
    PyObject *new_dict = PyDict_New();
    PyObject *dict_items = PyDict_Items(dict);
    PyObject *curr_item;
    PyObject *curr_value;
    PyObject *curr_tuple;
    PyObject *curr_str;
    Py_ssize_t max_i;
    Py_ssize_t max_j;

    if (!new_list || !new_dict || !dict_items) goto error;
    max_i = PyList_Size(dict_items);
    (*equation_nb) = 0;
    for (Py_ssize_t i = 0; i < max_i; i++) {
        curr_item = PyList_GetItem(dict_items, i);
        curr_str = PyTuple_GetItem(curr_item, 0);
        if (add_key_into_dict_and_list(new_list, new_dict, curr_str) < 0) goto error;
        curr_value = PyTuple_GetItem(curr_item, 1);
        max_j = PyList_Size(curr_value);
        for (Py_ssize_t j = 0; j < max_j; j++) {
            curr_tuple = PyList_GetItem(curr_value, j);
            curr_str = PyTuple_GetItem(curr_tuple, 0);
            if (PyUnicode_Check(curr_str)) {
                if (add_key_into_dict_and_list(new_list, new_dict, curr_str) < 0) goto error;
            }
            curr_str = PyTuple_GetItem(curr_tuple, 1);
            if (PyUnicode_Check(curr_str)) {
                if (add_key_into_dict_and_list(new_list, new_dict, curr_str) < 0) goto error;
            }
        }
        (*equation_nb) += (unsigned long long)max_j;
    }
    Py_DECREF(dict_items);
    (*hold_list) = new_list;
    (*hold_dict) = new_dict;
    return 0;
error:
    Py_XDECREF(new_dict);
    Py_XDECREF(new_list);
    Py_XDECREF(dict_items);
    return -1;
}

typedef struct {
    int numerator;
    int denominator;
} fraction;

static void A_at(
    double *matrix, // already offsetted by <nb_variables> * <equation_nb>
    double *result_x, // already offsetted by <equation_nb>
    double *result_y, // already offsetted by <equation_nb>
    PyObject *A,
    PyObject *tuple,
    PyObject *index_dict
)
{
    int x = PyLong_AsInt(PyTuple_GetItem(tuple, 0));
    int y = PyLong_AsInt(PyTuple_GetItem(tuple, 1));
    PyObject *index = PyDict_GetItem(index_dict, A);
    int index_as_int = PyLong_AsInt(index);

    matrix[index_as_int] = 1.0;
    (*result_x) = (double)x;
    (*result_y) = (double)y;
}

static void A_off_B(
    double *matrix, // already offsetted by <nb_variables> * <equation_nb>
    double *result_x, // already offsetted by <equation_nb>
    double *result_y, // already offsetted by <equation_nb>
    PyObject *A,
    PyObject *B,
    PyObject *tuple,
    PyObject *index_dict
)
{
    int x = PyLong_AsInt(PyTuple_GetItem(tuple, 0));
    int y = PyLong_AsInt(PyTuple_GetItem(tuple, 1));
    PyObject *index_A = PyDict_GetItem(index_dict, A);
    PyObject *index_B = PyDict_GetItem(index_dict, B);
    int index_A_int = PyLong_AsInt(index_A);
    int index_B_int = PyLong_AsInt(index_B);

    matrix[index_A_int] = 1.0;
    matrix[index_B_int] = -1.0;
    (*result_x) = (double)x;
    (*result_y) = (double)y;
}

static void A_in_B_C(
    double *matrix, // already offsetted by <nb_variables> * <equation_nb>
    double *result_x, // already offsetted by <equation_nb>
    double *result_y, // already offsetted by <equation_nb>
    PyObject *A,
    PyObject *B,
    PyObject *C,
    PyObject *index_dict
)
{
    PyObject *index_A = PyDict_GetItem(index_dict, A);
    PyObject *index_B = PyDict_GetItem(index_dict, B);
    PyObject *index_C = PyDict_GetItem(index_dict, C);
    int index_A_int = PyLong_AsInt(index_A);
    int index_B_int = PyLong_AsInt(index_B);
    int index_C_int = PyLong_AsInt(index_C);

    matrix[index_A_int] = 2.0;
    matrix[index_B_int] = -1.0;
    matrix[index_C_int] = -1.0;
    (*result_x) = 0.0;
    (*result_y) = 0.0;
}

static int put_all_equations(
    double *matrix,
    double *result_x,
    double *result_y,
    Py_ssize_t nb_variables,
    PyObject *dict,
    PyObject *index_dict
)
{
    /*
     * puts all equations in each matrix.
     *
     * formula conversion to matrix:
     * A is at (x, y):
     * index = index_dict["A"]
     * matrix[<equation_nb> * nb_variables + index] = 1
     * result_x[<equation_nb>] = x
     * result_y[<equation_nb>] = y
     *
     * A in between (B, C)
     * (is equivalent to: 2A = B + C or 2A - B - C = 0)
     * index_A = index_dict["A"]
     * index_B = index_dict["B"]
     * index_C = index_dict["C"]
     * matrix[<equation_nb> * nb_variables + index_A] = 2
     * matrix[<equation_nb> * nb_variables + index_B] = -1
     * matrix[<equation_nb> * nb_variables + index_C] = -1
     * result_x[<equation_nb>] = 0
     * result_y[<equation_nb>] = 0
     *
     * A is x,y from B
     * (equivalent to A = B + (x, y) or A - B = (x, y))
     * index_A = index_dict["A"]
     * index_B = index_dict["B"]
     * matrix[<equation_nb> * nb_variables + index_A] = 1
     * matrix[<equation_nb> * nb_variables + index_B] = -1
     * result_x[<equation_nb>] = x
     * result_y[<equation_nb>] = y
     */
    PyObject *dict_items = PyDict_Items(dict);
    if (!dict_items) return -1;
    Py_ssize_t max_i = PyList_Size(dict_items);
    PyObject *A;
    PyObject *B;
    PyObject *C;
    PyObject *curr_item;
    PyObject *curr_value;
    PyObject *curr_tuple;
    Py_ssize_t equation_index = 0;
    for (Py_ssize_t i = 0; i < max_i; i++) {
        curr_item = PyList_GetItem(dict_items, i);
        A = PyTuple_GetItem(curr_item, 0);
        curr_value = PyTuple_GetItem(curr_item, 1);
        Py_ssize_t max_j = PyList_Size(curr_value);
        for (Py_ssize_t j = 0; j < max_j; j++) {
            curr_tuple = PyList_GetItem(curr_value, j);
            if (PyLong_Check(PyTuple_GetItem(curr_tuple, 0))) {
                // case A is at (x, y)
                A_at(matrix, &result_x[equation_index], &result_y[equation_index], A, curr_tuple, index_dict);
            } else {
                B = PyTuple_GetItem(curr_tuple, 0);
                if (PyUnicode_Check(PyTuple_GetItem(curr_tuple, 1))) {
                    C = PyTuple_GetItem(curr_tuple, 1);
                    // case A in between B and C
                    A_in_B_C(matrix, &result_x[equation_index], &result_y[equation_index], A, B, C, index_dict);
                } else {
                    A_off_B(matrix, &result_x[equation_index], &result_y[equation_index], A, B, PyTuple_GetItem(curr_tuple, 1), index_dict);
                }
            }
            matrix += nb_variables;
            equation_index++;
        }
    }
    Py_DECREF(dict_items);
    return 0;
}

/* removes the column with key in it, and transpose the matrix. The returned matrix is of size (equation_nb, variable_nb - 1)
 (variable_nb - 1 is the number of lines, equation nb is the size of each line)*/
static double **remove_line_and_transpose(double *matrix, unsigned long long equation_nb, unsigned long long variable_nb, PyObject *index_dict, PyObject *key)
{
    PyObject *key_index = PyDict_GetItem(index_dict, key);

    if (!key_index) return NULL; // asked key is not in system
    unsigned long long key_int_index = PyLong_AsUnsignedLongLong(key_index);
    double **returned = PyMem_Calloc(variable_nb, sizeof(double *));
    if (!returned) {PyErr_SetString(PyErr_NoMemory(), "not enough memory"); return NULL;}
    for (unsigned long long i = 0; i < variable_nb - 1; i++) {
        returned[i] = PyMem_Calloc(equation_nb, sizeof(double));
        if (!returned[i]) {
            for (unsigned long long j = 0; j < i; j++) {
                PyMem_Free(returned[i]);
            }
            PyMem_Free(returned);
            PyErr_SetString(PyErr_NoMemory(), "not enough memory");
            return NULL;
        }
    }
    for (unsigned long long i = 0; i < equation_nb; i++) {
        unsigned long long r_i = 0; // index of the line, doesn't increment when j gets to "key_int_index"
        for (unsigned long long j = 0; j < variable_nb; j++, r_i++) {
            if (j == key_int_index) j++;
            if (j == variable_nb) break;
            returned[r_i][i] = matrix[i * variable_nb + j];
        }
    }
    return returned;
}




/*
 * --------------------------------------------
 * --- Here is a prototype to solve by hand ---
 * --- I got lazy, so I used numpy instead  ---
 * --------------------------------------------
 */

/* adds two fractions in place */
static void fraction_add(fraction *a, fraction *b)
{
    if (a->denominator == b->denominator) {
        a->numerator += b->numerator;
    }
    long new_num = (long)a->numerator * (long)b->denominator + (long)b->numerator * (long)a->denominator;
    long new_den = (long)a->denominator * (long)b->denominator;
    PyObject *tmp_int1 = PyLong_FromLong(new_num);
    PyObject *tmp_int2 = PyLong_FromLong(new_den);
    PyObject *tuple = PyTuple_Pack(2, tmp_int1, tmp_int2);
    PyObject *tmp_int3 = PyObject_Call(gcd_func, tuple, NULL);
    Py_DECREF(tuple);
    Py_DECREF(tmp_int1);
    Py_DECREF(tmp_int2);
    long division = PyLong_AsLong(tmp_int3);
    Py_DECREF(tmp_int3);
    new_num /= division;
    new_den /= division;
    a->numerator = (int)new_num;
    a->denominator = (int)new_den;
}

/* adds two fractions in place */
static void fraction_sub(fraction *a, fraction *b)
{
    if (a->denominator == b->denominator) {
        a->numerator -= b->numerator;
    }
    long new_num = (long)a->numerator * (long)b->denominator - (long)b->numerator * (long)a->denominator;
    long new_den = (long)a->denominator * (long)b->denominator;
    PyObject *tmp_int1 = PyLong_FromLong(new_num);
    PyObject *tmp_int2 = PyLong_FromLong(new_den);
    PyObject *tuple = PyTuple_Pack(2, tmp_int1, tmp_int2);
    PyObject *tmp_int3 = PyObject_Call(gcd_func, tuple, NULL);
    Py_DECREF(tuple);
    Py_DECREF(tmp_int1);
    Py_DECREF(tmp_int2);
    long division = PyLong_AsLong(tmp_int3);
    Py_DECREF(tmp_int3);
    new_num /= division;
    new_den /= division;
    a->numerator = (int)new_num;
    a->denominator = (int)new_den;
}

/* adds two fractions in place */
static void fraction_mul(fraction *a, fraction *b)
{
    a->numerator *= b->numerator;
    a->denominator *= b->denominator;
}

/* subtract one fraction to another in place */
static void fraction_div(fraction *a, fraction *b)
{
    a->numerator *= b->denominator;
    a->denominator *= b->numerator;
}

static void fraction_mul_int(fraction *a, int num)
{
    if (a->denominator % num == 0)
        a->denominator /= num;
    else
        a->numerator *= num;
}

static void fraction_div_int(fraction *a, int num)
{
    if (a->numerator % num == 0)
        a->numerator /= num;
    else
        a->denominator *= num;
}

static long long search_pivot(fraction **M, unsigned long long col, unsigned long long line)
{
    long long best_line = -1LL;
    fraction *value_of_best_line = NULL;
    int sum1;
    int sum2;

    while (M[line]) {
        if (M[line][col].numerator != 0) {
            if (!value_of_best_line) {
                value_of_best_line = &M[line][col];
                best_line = line;
            } else {
                sum1 = abs(M[line][col].denominator) + abs(M[line][col].numerator);
                sum2 = abs(value_of_best_line->denominator) + abs(value_of_best_line->numerator);
                if (sum1 < sum2 || (sum1 == sum2 && M[line][col].denominator < value_of_best_line->denominator)) {
                    // this will privilege the fractions closest to 1, and ones that are full
                    best_line = line;
                    value_of_best_line = &M[line][col];
                }
            }
        }
        line++;
    }
    return best_line;
}

/* decrese all lines under (line + 1) by a coefficient of line, so that M[<_>][col] = 0 */
static void decrement_under_lines(fraction **M, unsigned long long line, unsigned long long col, unsigned long long max_col)
{
    fraction value_of_line = M[line][col];
    fraction decr;
    fraction tmp;

    for (unsigned long long c_line = line + 1; M[c_line]; c_line++) {

        decr = M[c_line][col];
        fraction_div(&decr, &value_of_line);
        for (unsigned long long curr = col; curr < max_col; curr++) {
            tmp = M[line][curr];
            fraction_mul(&tmp, &decr);
            fraction_sub(&M[c_line][curr], &tmp);
        }
    }
}

static unsigned long long gaussian_elimination(fraction **M, unsigned long long equation_nb)
{
    /*
     * Performs gaussian elimination on the matrix
     * if everything is successfull, an index to the last line is gotten.
     * (the last line is a line with only 2 squares activated, so you can then climb back up)
     */
    unsigned long long col = 0;
    unsigned long long line = 0;
    long long best_line = -1LL;
    fraction *tmp;

    while (col < equation_nb - 1 && M[line]) {
        best_line = search_pivot(M, col, line);
        if (best_line < 0) {
            col++;
            continue;
        }
        if (best_line != line) {
            tmp = M[best_line];
            M[best_line] = M[line];
            M[line] = tmp;
        }
        decrement_under_lines(M, line, col, equation_nb);
        line++;
    }
    return line;
}

static fraction *compute_C_vector(fraction **M, unsigned long long equation_nb)
{
    /*
     * Uses gaussian elimination to solve MC = 0
     * then computes the C vector.
     */
    fraction *vector = PyMem_Calloc(equation_nb, sizeof(fraction));
    if (!vector) return NULL;
    unsigned long long last_line = gaussian_elimination(M, equation_nb);

}

static int compute_coordinates(
    fraction *matrix,
    fraction *result_x,
    fraction *result_y,
    fraction *C,
    unsigned long long equation_nb,
    unsigned long long var_nb,
    PyObject *index_dict,
    PyObject *key,
    int *hold_x,
    int *hold_y
)
{
    /* computes the coordinates based on the matrix, results and the C variable
     * to avoid computing for the whole matrix, we only use the column where our key is at
     */

    PyObject *key_index = PyDict_GetItem(index_dict, key);

    if (!key_index) return -1; // asked key is not in system
    unsigned long long key_int_index = PyLong_AsUnsignedLongLong(key_index);
    fraction aplha = {.denominator = 1, .numerator = 0}; // sum of the variable ``key``
    fraction sum_x = {.denominator = 1, .numerator = 0}; // sum of result_x's
    fraction sum_y = {.denominator = 1, .numerator = 0}; // sum of result_y's
    // iterator from 0 to equation_nb => i
    // add matrix[i * var_nb + key_int_index] * C[i] to alpha
    // add result_x[i] * C[i] to sum_x
    // add result_y[i] * C[i] to sum_y
    // compute the reverse of alpha
    // multiple it to sum_x and sum_y
    // return
}


/*
 * ------------------------
 * --- End of prototype ---
 * ------------------------
 */



static int try_solve_with_vector(
    double *matrix,
    double *result_x,
    double *result_y,
    double *vector,
    npy_intp stride,
    unsigned long long equation_nb,
    unsigned long long var_nb,
    PyObject *index_dict,
    PyObject *key,
    int *hold_x,
    int *hold_y
)
{
    /* computes the coordinates based on the matrix, results and the C variable
     * to avoid computing for the whole matrix, we only use the column where our key is at
     */

    PyObject *key_index = PyDict_GetItem(index_dict, key);

    if (!key_index) return -1; // asked key is not in system
    unsigned long long key_int_index = PyLong_AsUnsignedLongLong(key_index);
    double alpha = 0.0; // sum of ``key`` variable
    double x = 0.0; // x position
    double y = 0.0; // y position
    double tmp = 0.0;

    for (size_t i = 0; i < equation_nb; i++) {
        tmp = matrix[i * var_nb + key_int_index];
        tmp *= *(double *)(vector + i * stride);
        alpha += tmp;
        tmp = result_x[i];
        tmp *= *(double *)(vector + i * stride);
        x += tmp;
        tmp = result_y[i];
        tmp *= *(double *)(vector + i * stride);
        y += tmp;
        double coefficient =
            (matrix)[i * (var_nb) + key_int_index];

        double v = *(double*)(vector + i * (stride));

        printf("Equation %zu: coefficient=%f, vector=%f\n",
           i, coefficient, v);

    }
    fprintf(stderr, "alpha: %f, x: %f, y: %f\n", alpha, x, y);
    if (fabs(alpha) <= 1e-9) return -1; // invalid vector
    // so now we have ``alpha`` * ``key`` = (``x``, ``y``)
    // so we divide x and y by alpha
    x /= alpha;
    y /= alpha;
    (*hold_x) = (int)round(x);
    (*hold_y) = (int)round(y);
    return 0;
}


static int finish_solve_with_numpy(
    double *matrix, // all equations
    double *result_x, // all results in x
    double *result_y, // all results in y
    unsigned long long equation_nb, // number of equations (lines) of matrix
    unsigned long long var_nb, // number of variables (columns) of matrix
    PyObject *index_dict, // dict, to be able to find the column of the ``key`` variable
    PyObject *key, // variable to solve
    int *x, // hold of the x coordinate (solved)
    int *y // hold of the y coordinate (solved)
)
{
    /* being lazy and solving with numpy. */
    npy_intp dims[] = {var_nb - 1, equation_nb};

    PyObject *array = PyArray_SimpleNew(
        2,              // Nombre de dimensions
        dims,           // Dimensions
        NPY_DOUBLE      // Type des éléments
    );
    if (!array) return -1;
    double **transposed_matrix = remove_line_and_transpose(matrix, equation_nb, var_nb, index_dict, key);
    if (!transposed_matrix) {
        Py_DECREF(array);
        return -1;
    }
    double *data = (double *)PyArray_DATA((PyArrayObject *)array);
    for (size_t i = 0; transposed_matrix[i]; i++) {
        for (size_t j = 0; j < equation_nb; j++) {
            data[i * equation_nb + j] = transposed_matrix[i][j];
        }
        PyMem_Free(transposed_matrix[i]);
    }
    PyMem_Free(transposed_matrix);

    PySys_FormatStdout("numpy array: %S\n", array);
    for (unsigned long i = 0; i < equation_nb; i++) {
        for (unsigned long long j = 0; j < var_nb; j++) {
            printf("%.f ", matrix[i * var_nb + j]);
        }
        printf("\n");
    }

    PyObject *args = PyTuple_Pack(1, array);
    PyObject *result = PyObject_CallObject(svd, args);
    Py_DECREF(args);
    Py_DECREF(array);
    PyObject *U  = PyTuple_GetItem(result, 0); // Useless
    PyObject *S  = PyTuple_GetItem(result, 1); // allows to compute the "rank" of the matrix
    PyObject *Vh = PyTuple_GetItem(result, 2); // list of vectors
    size_t rank = 0;
    data = PyArray_DATA((PyArrayObject *)S);
    npy_intp singular_values_nb = PyArray_SIZE((PyArrayObject*)S);

    for (npy_intp i = 0; i < singular_values_nb; i++) {
        if (fabs(data[i]) > 1e-9)
            rank++;
    }
    npy_intp rows = PyArray_DIM((PyArrayObject *)Vh, 0);
    npy_intp stride = PyArray_STRIDE((PyArrayObject *)Vh, 0);
    npy_intp stride_col = PyArray_STRIDE((PyArrayObject *)Vh, 1);
    char* char_data = (char*)PyArray_DATA((PyArrayObject *)Vh);
    printf("rank = %zu\n", rank);
    printf("equation_nb = %llu\n", equation_nb);
    printf("Vh dimensions = %ld x %ld\n",
        PyArray_DIM((PyArrayObject*)Vh, 0),
        PyArray_DIM((PyArrayObject*)Vh, 1));
    PySys_FormatStdout("Vh: %S\n", Vh);

    for (size_t i = rank; i < rows; i++) {
        char *vector = char_data + (rank * stride);
        if (try_solve_with_vector(matrix, result_x, result_y, (void *)vector, stride_col, equation_nb, var_nb, index_dict, key, x, y) == 0) {
            Py_DECREF(result);
            return 0;
        }
    }
    fprintf(stderr, "solution not found!\n");
    Py_DECREF(result);
    return -1;
}

static PyObject *solve_with_equation(PyObject *dict, PyObject *key)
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
     * we make the matrix + results
     * /| A | B | C | || Result
     * 1| 2 |-1 |-1 | || 0  | 0
     * 2| 1 |-1 | 0 | || 14 | 0
     * 3| 0 | 0 | 1 | || 20 | 0
     * we remove the column where our variable is (here, say B)
     * =>
     * 2 -1
     * 1 0
     * 0 1
     * we transpose it, so we get:
     * 2 1 0
     * -1 0 1
     * that is the matrix M
     * we need to find a vector C, so that MC = 0
     * (of course, C is non-0)
     * we set M
     * | a | b | c
     * | 2 | 1 | 0 || 0
     * | -1| 0 | 1 || 0
     * we use gaussian elimination to solve M
     * we exchange line 1 and line 2, to get -1 on top
     * we add/subtract line 1 from any other lines under it so they get a = 0
     * here, that means adding line 1 twice to line 2.
     * so we have:
     * | -1| 0 | 1 || 0
     * | 0 | 1 | 2 || 0
     * once we get one line with 2 variables, we can solve the thing.
     * we have 0a + 1b + 2c = 0, or b = -2c
     * we set -a + c = 0, or a = c
     * every variable depend on c. (if there was a coefficient of b on top, we would replace b by -2c)
     * we can freely set c, except for 0 (here, we'll set c=1)
     * so we have:
     * a = 1
     * b = -2
     * c = 1
     * C (vector, not node) = [1, -2, 1]
     * take back the first matrix
     * /| A | B | C | || Result
     * 1| 2 |-1 |-1 | || 0  | 0
     * 2| 1 |-1 | 0 | || 14 | 0
     * 3| 0 | 0 | 1 | || 20 | 0
     * we multiply C by this matrix, and add everything.
     * so  we have  1 times line 1, so [2 , -1,-1 || 0, 0]
     *     we have -2 times line 2, so [-2, 2 , 0 || -28, 0]
     * and we have  1 times line 3, so [0 , 0 , 1 || 20, 0]
     * sum everything
     * [0, 1, 0 || -8, 0]
     * 1B = (-8, 0)
     * so B is at (-8, 0)
     */
    PyObject *index_dict;
    PyObject *listOfVariables;
    unsigned long long equation_nb;
    if (get_all_keys(dict, &listOfVariables, &index_dict, &equation_nb) < 0) return NULL;
    Py_ssize_t nb_variables = PyList_Size(listOfVariables);
    double *matrix = PyMem_Calloc(equation_nb * nb_variables, sizeof(double));
    double *result_x = PyMem_Calloc(equation_nb, sizeof(double));
    double *result_y = PyMem_Calloc(equation_nb, sizeof(double));
    if (!matrix || !result_x || !result_y) {
        Py_DECREF(listOfVariables);
        Py_DECREF(index_dict);
        if (matrix) PyMem_Free(matrix);
        if (result_x) PyMem_Free(result_x);
        if (result_y) PyMem_Free(result_y);
        return NULL;
    }
    // matrix to store all equations.
    // both results store the result of the equation
    if (put_all_equations(matrix, result_x, result_y, nb_variables, dict, index_dict) < 0) {
        Py_DECREF(listOfVariables);
        Py_DECREF(index_dict);
        if (matrix) PyMem_Free(matrix);
        if (result_x) PyMem_Free(result_x);
        if (result_y) PyMem_Free(result_y);
        return NULL;
    }
    int x;
    int y;
    if (finish_solve_with_numpy(matrix, result_x, result_y, equation_nb,  nb_variables, index_dict, key, &x, &y) < 0) {
        Py_DECREF(listOfVariables);
        Py_DECREF(index_dict);
        PyMem_Free(matrix);
        PyMem_Free(result_x);
        PyMem_Free(result_y);
        return NULL;
    };
    PyMem_Free(matrix);
    PyMem_Free(result_x);
    PyMem_Free(result_y);
    Py_DECREF(index_dict);
    Py_DECREF(listOfVariables);
    return Py_BuildValue("(ii)", x, y);
}

static void part2__old(void)
{
    PyObject *dict = PyDict_New();
    int size;
    wchar_t **input = get_input(&size);

    for (int i = 0; input[i]; i++) {
        handle_line(dict, input[i]);
    }
    PySys_FormatStdout("dict: %S\n", dict);
    PyObject *X_key = PyUnicode_FromString("C");
    if (!X_key) goto error;
    PyObject *X_coords = solve_with_equation(dict, X_key);
    Py_DECREF(X_key);
    PySys_FormatStdout("Day 7, part two answer: %S\n", X_coords);
    Py_XDECREF(X_coords);
    // The problem is: in the way to solve X, there is a variable that doesn't exist in the graph. We need to make something more complete.
    // PySys_FormatStdout("dict: %S\n", dict);
error:
    Py_DECREF(dict);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

static void part2(void)
{
    PyObject *pure_python_module = PyImport_ImportModule("day_07.day_seven_part_2");

    if (!pure_python_module) return;
    PyObject *part2_main = PyObject_GetAttrString(pure_python_module, "main");
    Py_DECREF(pure_python_module);
    if (!part2_main) return;
    PyObject *tuple = PyTuple_New(0);
    if (!tuple) {Py_DECREF(part2_main); return;}
    PyObject_Call(part2_main, tuple, NULL);
    Py_DECREF(tuple);
    Py_DECREF(part2_main);
    printf("note: this part has been made in full python in the file day_07/day_seven_part_2.py.\n"
        "CPython gets fucked for this one.\n"
        "You can see multiple prototypes, but since it wasn't working, I switched to easy mode\n");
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
    PyObject *math_module = builtins_module ? PyImport_ImportModule("math") : NULL;
    if (!math_module) return NULL;

    gcd_func = PyObject_GetAttrString(math_module, "gcd");
    Py_DECREF(math_module);
    if (!gcd_func) return NULL;

    if (_import_array() < 0) {
        // collecting numpy thing
        return NULL;
    }
    PyObject *numpy = PyImport_ImportModule("numpy");
    PyObject *linalg = numpy ? PyObject_GetAttrString(numpy, "linalg") : NULL;
    svd = linalg ? PyObject_GetAttrString(linalg, "svd") : NULL;
    if (!svd) return NULL;
    Py_DECREF(numpy);
    Py_DECREF(linalg);

    PyObject *module = PyModule_Create(&day_seven_module);

    if (!module) return NULL;

    return module;
}
