/*
 * Advent of Code day 4
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 4\n"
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
"Find patterns in string.\n"
"More specifically, you have strings with wildcard characters, and you have to find the shortest pattern that matches this string.\n"
"(assuming the pattern gets repeated over and over until the string's end)\n"
"For phase 1, there are a lot of strings on multiple lines, so using a base-6 brute forcer is easy\n"
"For phase 2 however, it is required to merge all these lines and make one big pattern.\n"
"Brute-forcing this would take billions of years, this is were my advanced pattern recognition has been develloped\n"
"Here's how the recognition works:\n"
"Using n = 1, until n is the size of the string (since you'll always find a pattern which is the full string)\n"
"- take n chars of the string (I use the first n chars)\n"
"- Check for each part or n characters of the string if the pattern works on this segment\n"
"- if the pattern has wildcard characters where the string segment that got checked has characters, the pattern is changed to match this\n"
"- if any problems occur, change n to n + 1 and re-try.\n"
"Algorithm is approx. O(n^2)\n"
"\n"
"Example:\n"
"string: r?vrbvrgv\n"
"n = 3\n"
"Pattern is r?v\n"
"'rbv' matches r?v, and the 'b' matches a wildcard character, so it is changed\n"
"pattern becomes rbv\n"
"then 'rgv' does not match pattern 'rbv'\n"
"note that if we let r?v as the pattern, it would've worked, even though it should not\n"
"\n"
"After re-formatting, the part 1 has been changed so it also uses the part 2 pattern recognition\n"
"";

/*
 * sees if string fits into pattern.
 *
 * if the pattern has a wild card character, while string has a real one, pattern is changed to be more restrictive
 *
 * e.g.: if the pattern is r?v? and the string's 4 chars are rb??, the pattern will become rbv?
 */
static int fits_into_pattern(wchar_t *string, Py_ssize_t string_len, wchar_t *pattern, Py_ssize_t pattern_len)
{
    for (size_t i = 0; i < pattern_len && i < string_len; i++) {
        if (string[i] == L'\0') return 1; // end of string, before pattern len
        if (string[i] == pattern[i]) continue; // equal, continue
        if (string[i] == L'?') continue; // string is wild-card char, so they automatically work
        if (pattern[i] == L'?') {
            // pattern has wild-card char, so the pattern gets changed to be more restrictive
            pattern[i] = string[i];
            continue;
        }
        // else that means the characters are different, and none are wild-card characters, so its a fail
        return 0;
    }
    return 1;
}

/*
 * finds the smallest pattern that matches input.
 *
 * wild-card characters are '?'
 *
 * works with any characters in the string
 */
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

static wchar_t **get_input(int *out_len)
{
    PyObject *input = read_input("inputs/day_04.txt");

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
    wchar_t **input_as_wstring = get_input(&size);
    unsigned long long nb_count = 0;

    if (!input_as_wstring) return;

    for (int i = 0; i < size; i++) {
        size_t string_len = wcslen(input_as_wstring[i]);
        Py_ssize_t pattern_len;
        wchar_t *pattern = find_pattern(input_as_wstring[i], string_len, &pattern_len);

        if (!pattern) {
            goto error;
        }
        nb_count += (unsigned long long)pattern_len;
        PyMem_Free(pattern);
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

    if (!input) return NULL;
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

static void part2(void)
{
    int size;
    wchar_t **input_as_wstring = get_input(&size);
    Py_ssize_t flat_size;
    wchar_t *flat_input = merge_strings(input_as_wstring, (Py_ssize_t)size, &flat_size);

    if (!input_as_wstring) return;
    for (size_t i = 0; i < size; i++) PyMem_Free(input_as_wstring[i]);
    PyMem_Free(input_as_wstring);
    if (!flat_input) return;

    Py_ssize_t pattern_len;
    wchar_t *pattern_found = find_pattern(flat_input, flat_size, &pattern_len);
    if (!pattern_found) {
        PyMem_Free(flat_input);
        return;
    }
    PyMem_Free(pattern_found);
    printf("Day 2, part two answer: %zu\n", pattern_len);
}

#include "../day_00/main.c"

static PyMethodDef day_four_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 4"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_four_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_four",
    .m_doc = "Advent of Code day 4 module.",
    .m_size = -1,
    .m_methods = day_four_methods,
};

PyMODINIT_FUNC
PyInit_day_four(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_four_module);

    if (!module) return NULL;

    return module;
}
