/*
 * Advent of Code day 5
 */

#define PY_SSIZE_T_CLEAN
#include "../day_00/day_00.h"

static const char *const HELP_MESSAGE = ""
"Advent of Code 2026 day 9\n"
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
    PyObject *input = read_input("inputs/real_day_09.twt");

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

/* Checks one tile, and tells if it's blocking or opened, by increasing the counters
 * tiles outside of the input counts as blocked, and dots count as nothing
 * checks if the result is within allowed
 * (allowed, for up tiles, will be "7", "F" and "|" for example)
 */
static void check_tile(wchar_t **input, int x, int y, int max_x, int max_y, int *blocked_count, int *opened_count, const wchar_t allowed[3])
{
    if (x < 0 || y < 0 || x >= max_x || y >= max_y || input[y][x] == L'#') {
        (*blocked_count)++;
        return;
    }
    if (input[y][x] == L'.') return;
    for (int i = 0; i < 3; i++) {
        if (input[y][x] == allowed[i]) {
            (*opened_count)++;
            return;
        }
    }
    (*blocked_count)++;
}

/*
 * returns 1 if the position is strictly opened, 0 if the position is strictly blocked, and 2 if the position is neither
 * in case where the number of blocked tiles are 2, then any positions (even twos) should be accepted.
 * dots count as 2
 * letters that would block return -1
 *
 * If you have 2 blocked, you should take only values 1 and 2 (opened, and dots)
 * if you have 2 opened, you should take only values 1 (strictly opened)
 */
static int fill_tile_to_put(wchar_t **input, int x, int y, int max_x, int max_y, const wchar_t allowed[3])
{
    if (x < 0 || y < 0 || x >= max_x || y >= max_y || input[y][x] == L'#') {
        return 0;
    }
    if (input[y][x] == L'.') return 2;
    for (int i = 0; i < 3; i++) {
        if (input[y][x] == allowed[i]) {
            return 1;
        }
    }
    return -1;
}

static const wchar_t *tile_up = L"7F|"; // tile counted as opened when checking up one tile
static const wchar_t *tile_down = L"JL|"; // tiles counted as opened when down one tile
static const wchar_t *tile_left = L"LF-"; // tiles counted as opened when left
static const wchar_t *tile_right = L"J7-"; // tiles when right

#define CONNECTS_LEFT 1
#define CONNECTS_UP 2
#define CONNECTS_RIGHT 4
#define CONNECTS_DOWN 8

typedef struct {
    int value;
    wchar_t to_put;
} value_conv;

static value_conv LETTERS[] = {
    {CONNECTS_LEFT | CONNECTS_UP, L'J'},
    {CONNECTS_LEFT | CONNECTS_RIGHT, L'-'},
    {CONNECTS_LEFT | CONNECTS_DOWN, L'7'},
    {CONNECTS_UP | CONNECTS_RIGHT, L'L'},
    {CONNECTS_UP | CONNECTS_DOWN, L'|'},
    {CONNECTS_RIGHT | CONNECTS_DOWN, L'F'},
    {0, L'.'},
};

/*
 * Tries to fill tile (x, y) with anything.
 * gets skipped if input[y][x] is not L'.'
 *
 * Method:
 * - if the tile is blocked exactly twice, you can put a piece that connects the two unblocked pieces
 * - if the tile is opened exactly twice, you can put a piece tht connect the two opened pieces
 * Example:
 * .|.
 * #.-
 * .#.
 * here, the middle dot is blocked twice, by 2 # (end of input also counts as blocked)
 * thus, you can always put a piece there (that connects the two other pieces than this one)
 * It's also surrounded by two opened pieces (one |, and one -),
 * thus you can also say that you'll put a piece that connect these two pieces.
 * a dot is nor opened nor blocked.
 * first, the goal is to count the number of opened/closed. if the count matches a spot to fill
 * we'll then consider dots as opened, then use bits to find the piece
 * (bit 1 is "connects left")
 * (bit 2 is "connects up")
 * (bit 3 is "connects right")
 * (bit 4 is "connects down")
 * 0b1001 thus means it connects left and down -> 7
 * 0b0110 means it connects up and right -> L
 * ...
 *
 * the func returns 0 on nothing changed, and 1 on something changed
 */
static int try_on_tile(wchar_t **input, int x, int y, int max_x, int max_y)
{
    if (input[y][x] != L'.') return 0;

    int opened = 0;
    int blocked = 0;

    check_tile(input, x - 1, y, max_x, max_y, &blocked, &opened, tile_left);
    check_tile(input, x + 1, y, max_x, max_y, &blocked, &opened, tile_right);
    check_tile(input, x, y - 1, max_x, max_y, &blocked, &opened, tile_up);
    check_tile(input, x, y + 1, max_x, max_y, &blocked, &opened, tile_down);
    if (blocked == 2) {
        int tile_to_put = 0;
        if (fill_tile_to_put(input, x - 1, y, max_x, max_y, tile_left) > 0) {
            // tile should be connected left
            tile_to_put |= CONNECTS_LEFT;
        }
        if (fill_tile_to_put(input, x, y - 1, max_x, max_y, tile_up) > 0) {
            // tile should be connected up
            tile_to_put |= CONNECTS_UP;
        }
        if (fill_tile_to_put(input, x + 1, y, max_x, max_y, tile_right) > 0) {
            // tile should be connected right
            tile_to_put |= CONNECTS_RIGHT;
        }
        if (fill_tile_to_put(input, x, y + 1, max_x, max_y, tile_down) > 0) {
            // tile should be connected down
            tile_to_put |= CONNECTS_DOWN;
        }
        int j = 0;
        while (LETTERS[j].value != 0 && LETTERS[j].value != tile_to_put) j++;
        if (LETTERS[j].value == 0) return 0;
        input[y][x] = LETTERS[j].to_put;
        return 1;
    }
    if (opened == 2) {
        int tile_to_put = 0;
        if (fill_tile_to_put(input, x - 1, y, max_x, max_y, tile_left) == 1) {
            // tile should be connected left
            tile_to_put |= CONNECTS_LEFT;
        }
        if (fill_tile_to_put(input, x, y - 1, max_x, max_y, tile_up) == 1) {
            // tile should be connected up
            tile_to_put |= CONNECTS_UP;
        }
        if (fill_tile_to_put(input, x + 1, y, max_x, max_y, tile_right) == 1) {
            // tile should be connected right
            tile_to_put |= CONNECTS_RIGHT;
        }
        if (fill_tile_to_put(input, x, y + 1, max_x, max_y, tile_down) == 1) {
            // tile should be connected down
            tile_to_put |= CONNECTS_DOWN;
        }
        int j = 0;
        while (LETTERS[j].value != 0 && LETTERS[j].value != tile_to_put) j++;
        if (LETTERS[j].value == 0) return 0;
        input[y][x] = LETTERS[j].to_put;
        return 1;
    }
    return 0;
}

static value_conv LETTER_VALUE[] = {
    {2, L'|'},
    {3, L'-'},
    {5, L'F'},
    {7, L'7'},
    {11, L'L'},
    {13, L'J'},
    {0, 0},
};

static void contiue_until_cant(wchar_t **input, int max_y, int max_x)
{
    int something_changed = 1;
    while (something_changed) {
        something_changed = 0;
        for (int i = 0; i < max_y; i++) {
            for (int j = 0; j < max_x; j++) {
                something_changed |= try_on_tile(input, j, i, max_x, max_y);
            }
        }
    }
}

static unsigned long long grid_score(wchar_t **input, int max_y, int max_x)
{
    int k = 0;
    unsigned long long score = 0;
    unsigned long long tile_score = 0;
    unsigned long long tile_coeff = 0;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            k = 0;
            while (LETTER_VALUE[k].to_put != 0 && LETTER_VALUE[k].to_put != input[i][j]) k++;
            if (LETTER_VALUE[k].to_put == 0) continue; // dot or #
            tile_coeff = 1 + (unsigned long long)i + (1000ULL * j);
            tile_score = (unsigned long long)LETTER_VALUE[k].value;
            score += tile_score * tile_coeff;
        }
    }
    return score;
}

static void part1(void)
{
    int size;
    wchar_t **input = get_input(&size);

    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    int max_x = (int)wcslen(input[0]);
    contiue_until_cant(input, size, max_x);
    fprintf(stderr, "grid:\n");
    for (int i = 0; i < size; i++) {
        fprintf(stderr, "%ls\n", input[i]);
    }
    printf("grid score (Day 9, part one answer:) %llu\n", grid_score(input, size, max_x));
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

#include "day_nine_part_2.c"

#include "../day_00/main.c"

static PyMethodDef day_nine_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 9"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_nine_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_nine",
    .m_doc = "Advent of Code day 9 module.",
    .m_size = -1,
    .m_methods = day_nine_methods,
};

PyMODINIT_FUNC
PyInit_day_nine(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_nine_module);

    if (!module) return NULL;

    return module;
}
