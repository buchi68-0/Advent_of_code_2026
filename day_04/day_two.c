/*
 * Advent of Code day 2
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 2\n"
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

typedef struct {
    wchar_t dest;
    int position;
} step_t;

static step_t STEPS[] = {
    {L'r', 0},
    {L'o', 1},
    {L'y', 2},
    {L'g', 3},
    {L'b', 4},
    {L'v', 5},
    {L'\0', 0},
};

static Py_ssize_t *compute_empty_of_wchar_t(wchar_t *string, Py_ssize_t size, Py_ssize_t *store_size)
{
    Py_ssize_t nb = 0;
    Py_ssize_t *index;

    for (Py_ssize_t i = 0; i < size; i++) {
        if (string[i] == L'\n' || string[i] == L'\r') {
            break;
        }
        if (string[i] == L'?') nb++;
    }
    index = PyMem_Calloc(nb + 1, sizeof(Py_ssize_t));
    Py_ssize_t j = 0;
    if (!index) return NULL;

    for (Py_ssize_t i = 0; i < size; i++) {
        if (string[i] == L'\n' || string[i] == L'\r') {
            break;
        }
        if (string[i] == L'?') index[j++] = i;
    }
    (*store_size) = j;
    index[j] = (size_t)-1;

    return index;
}

static int only_one_char_type(wchar_t *string, Py_ssize_t size) {
    wchar_t current_char = L'\0';

    for (Py_ssize_t i = 0; i < size; i++) {
        if (string[i] == L'\n' || string[i] == L'\r') {
            break;
        }
        if (string[i] == L'?') continue;
        if (current_char == L'\0') {
            current_char = string[i];
            continue;
        } else if (string[i] != current_char) return 0;
    }
    return 1;
}

static int only_marks(wchar_t *string, Py_ssize_t size) {
    for (Py_ssize_t i = 0; i < size; i++) {
        if (string[i] == L'\n' || string[i] == L'\r') {
            break;
        }
        if (string[i] != L'?') return 0;
    }
    return 1;
}

static unsigned long long compute_min_for_string(wchar_t *string, Py_ssize_t size)
{
    int doesntwork = 0;

    for (size_t j = 1; j < size; j++) {
        size_t nb_checks = (size + (j - 1)) / j;
        doesntwork = 0;
        for (size_t k = 1; k < nb_checks; k++) {
            if (wcsncmp(&string[k * j], string, Py_MIN(j, size - k * j))) {
                doesntwork = 1;
                break;
            }
        }
        if (doesntwork) continue;
        return j;
    }
    return size; // no pattern
}

static int everything_red(wchar_t *string, size_t *indexes, size_t indexes_size)
{
    for (size_t i = 0; i < indexes_size; i++) {
        if (string[indexes[i]] != L'r') return 0;
    }
    return 1;
}

static void add_one(wchar_t *string, size_t *indexes, size_t index_size)
{
    int val;

    for (size_t i = 0; i < index_size; i++) {
        for (val = 0; STEPS[val].dest != string[indexes[i]]; val++);
        if (STEPS[val].dest != L'v') {
            val++;
            string[indexes[i]] = STEPS[val].dest;
            return;
        }
        string[indexes[i]] = L'r';
        // goes on for next digit
    }
}

static void part1(void)
{
    PyObject *input = read_input("inputs/day_04.txt");

    if (!input) {
        return;
    }
    PyObject *input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);
    if (!input_as_list) return;
    int size;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, &size);
    if (!input_as_wstring || !input_as_wstring[0]) {
        return;
    }
    Py_DECREF(input_as_list);

    unsigned long long nb_count = 0;

    for (size_t i = 0; i < size; i++) {
        // step 1: take one list, then checks it's empty spots
        Py_ssize_t indexes_size;
        size_t string_len = wcslen(input_as_wstring[i]);
        Py_ssize_t *indexes = compute_empty_of_wchar_t(input_as_wstring[i], (size_t)string_len, &indexes_size);

        if (!indexes) {
            goto error;
        }
        if (indexes_size == 0) {
            nb_count += compute_min_for_string(input_as_wstring[i], string_len);
        } else if (only_marks(input_as_wstring[i], string_len)) {
            nb_count++; // wild card pattern
        } else if (only_one_char_type(input_as_wstring[i], string_len)) {
            nb_count++; // just copy that only character everywhere, and you get one thing to repeat 
        } else {
            unsigned long long current_min = string_len;
            unsigned long long tested_min;
    
            for (size_t k = 0; k < indexes_size; k++) {
                input_as_wstring[i][indexes[k]] = L'r';
            }
            do {
                tested_min = compute_min_for_string(input_as_wstring[i], string_len);
                if (tested_min < current_min) current_min = tested_min;
                add_one(input_as_wstring[i], indexes, indexes_size);
            } while (!everything_red(input_as_wstring[i], indexes, indexes_size));
            nb_count += current_min;
            PyMem_Free(indexes);
        }

    }

    printf("Day 2, part one answer: %llu\n", nb_count);
error:
    for (size_t i = 0; i < size; i++) PyMem_Free(input_as_wstring[i]);
    PyMem_Free(input_as_wstring);
}

static wchar_t *merge_strings(wchar_t **input, Py_ssize_t size, Py_ssize_t *new_size)
{
    Py_ssize_t len = 0;
    Py_ssize_t offset = 0;
    Py_ssize_t tempo_len;
    wchar_t *ret;

    for (size_t i = 0; i < size; i++) {
        len += wcslen(input[i]);
    }
    ret = PyMem_Calloc(len + 1, sizeof(wchar_t));
    if (!ret) return NULL;
    for (size_t i = 0; i < size; i++) {
        tempo_len = wcslen(input[i]);
        memcpy(ret + offset, input[i], tempo_len * sizeof(wchar_t));
        offset += tempo_len;
    }
    ret[len] = L'\0';
    (*new_size) = len;
    return ret;
}

/*
 * sees if string fits into pattern.
 *
 * if the pattern has a wild card character, while string has a real one, pattern is changed to be more restrictive
 */
static int fits_into_pattern(wchar_t *string, Py_ssize_t string_len, wchar_t *pattern, Py_ssize_t pattern_len)
{
    for (size_t i = 0; i < pattern_len && i < string_len; i++) {
        if (string[i] == L'\0') return 1;
        if (string[i] == pattern[i]) continue;
        if (string[i] == L'?') continue;
        if (pattern[i] == L'?') {
            pattern[i] = string[i];
            continue;
        }
        return 0;
    }
    return 1;
}

static wchar_t *find_pattern(wchar_t *input, Py_ssize_t input_size, Py_ssize_t *out_len)
{
    wchar_t *new_str = PyMem_Calloc(input_size + 1, sizeof(wchar_t));
    Py_ssize_t curr_len = 1;
    Py_ssize_t nb_checks = 0;
    int fail = 0;

    if (!new_str) return NULL;
    while (curr_len < input_size) {
        memcpy(new_str, input, curr_len * sizeof(wchar_t));
        new_str[curr_len] = L'\0';
        nb_checks = (input_size + curr_len - 1) / curr_len;
        fail = 0;
        for (size_t j = 0; j < nb_checks; j++) {
            if (!fits_into_pattern(input + j * curr_len, input_size - j * curr_len, new_str, curr_len)) {
                fail = 1;
                fprintf(stdout, "fails for size %zu at '%.*ls' with pattern '%ls'\n", curr_len, curr_len, input + j * curr_len, new_str);
                break;
            }
        }
        if (fail == 1) {
            curr_len++;
            continue;
        }
        (*out_len) = curr_len;
        return new_str;
    }
    wcscpy(new_str, input);
    (*out_len) = input_size;
    return new_str;
}

static void part2(void)
{
    PyObject *input = read_input("inputs/day_04.txt");

    if (!input) {
        return;
    }
    PyObject *input_as_list = PyUnicode_Splitlines(input, 0);
    Py_DECREF(input);
    if (!input_as_list) return;
    int size;
    wchar_t **input_as_wstring = sys_argv_to_db_pointer(input_as_list, &size);
    if (!input_as_wstring || !input_as_wstring[0]) {
        return;
    }
    Py_DECREF(input_as_list);

    Py_ssize_t flat_size;
    wchar_t *flat_input = merge_strings(input_as_wstring, size, &flat_size);

    for (size_t i = 0; i < size; i++) PyMem_Free(input_as_wstring[i]);
    PyMem_Free(input_as_wstring);

    if (!flat_input) {
        return;
    }
    printf("flat string: %ls | size: %zu\n\n\n", flat_input, flat_size);
    Py_ssize_t pattern_len;
    wchar_t *pattern_found = find_pattern(flat_input, flat_size, &pattern_len);
    if (!pattern_found) {
        PyMem_Free(flat_input);
        return;
    }
    printf("Pattern found: %ls | its size: %zu\n", pattern_found, pattern_len);

    PyMem_Free(pattern_found);

    printf("Day 2, part two answer: %zu\n", pattern_len);
}

#include "../day_00/main.c"

static PyMethodDef day_one_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 2"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_one_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_two",
    .m_doc = "Advent of Code day 2 module.",
    .m_size = -1,
    .m_methods = day_one_methods,
};

PyMODINIT_FUNC
PyInit_day_two(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_one_module);

    if (!module) return NULL;

    return module;
}
