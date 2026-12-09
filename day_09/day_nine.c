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
    PyObject *input = read_input("inputs/real_day_09.txt");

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

static int finish_find_possible_connections(wchar_t **input, int x, int y, int max_x, int max_y, wchar_t collector[7])
{
    int opened = 0;
    int blocked = 0;
    int tmp_opened = 0;
    int tmp_blocked = 0;
    int blocked_pos = 0;
    int opened_pos = 0;
    check_tile(input, x - 1, y, max_x, max_y, &tmp_blocked, &tmp_opened, tile_left);
    if (!opened && tmp_opened) opened_pos = CONNECTS_LEFT;
    if (!blocked && tmp_blocked) blocked_pos = CONNECTS_LEFT;
    blocked = tmp_blocked;
    opened = tmp_opened;
    check_tile(input, x + 1, y, max_x, max_y, &tmp_blocked, &tmp_opened, tile_right);
    if (!opened && tmp_opened) opened_pos = CONNECTS_RIGHT;
    if (!blocked && tmp_blocked) blocked_pos = CONNECTS_RIGHT;
    blocked = tmp_blocked;
    opened = tmp_opened;
    check_tile(input, x, y - 1, max_x, max_y, &tmp_blocked, &tmp_opened, tile_up);
    if (!opened && tmp_opened) opened_pos = CONNECTS_UP;
    if (!blocked && tmp_blocked) blocked_pos = CONNECTS_UP;
    blocked = tmp_blocked;
    opened = tmp_opened;
    check_tile(input, x, y + 1, max_x, max_y, &tmp_blocked, &tmp_opened, tile_down);
    if (!opened && tmp_opened) opened_pos = CONNECTS_DOWN;
    if (!blocked && tmp_blocked) blocked_pos = CONNECTS_DOWN;
    blocked = tmp_blocked;
    opened = tmp_opened;
    if (opened >= 2 || blocked >= 2) return 0;
    int i = 0;
    for (int j = 0; LETTERS[j].value != 0; j++) {
        if ((LETTERS[j].value & opened_pos) && !(LETTERS[j].value & blocked_pos)) {
            collector[i++] = LETTERS[j].to_put;
        }
    }
    collector[i] = '\0';
    return 0;
}

/* finds the first dot character in the board.
 * checks all its surroundings.
 * makes a list (put into ``collector``, which is closed by a L'\0')
 * of all possible characters that *could* get put in there.
 * if the number of closed >= 2 or opened is >= 2, then nothing is returned. the branch is invalid
 * if none are opened, then it just takes into account the closed and gives all possible values that don't go into the closed one
 * if none are closed, then it just takes into account the one opened, and gives all possible values that go into the opened one
 * if there is one opened and one closed, it makes an union of the two
 *
 * the function returns int: 0 if cycle continues, 1 if there are no more dots (=> gets verified for full circuit)
 */
static int find_possible_connections(wchar_t **input, int max_x, int max_y, wchar_t collector[7], int *dot_x, int *dot_y)
{
    collector[0] = L'\0';
    int x = -1;
    int y = -1;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (input[i][j] == L'.') {
                y = i;
                x = j;
                break;
            }
        }
        if (x != -1) break;
    }
    if (x == -1) return 1;
    (*dot_x) = x;
    (*dot_y) = y;
    finish_find_possible_connections(input, x, y, max_x, max_y, collector);
    return 0;
}

static wchar_t **copy_input(wchar_t **input, int max_x, int max_y)
{
    wchar_t **new = PyMem_Calloc(max_y + 1, sizeof(wchar_t *));

    if (!new) return NULL;
    for (int i = 0; i < max_y; i++) {
        new[i] = PyMem_Calloc(max_x + 1, sizeof(wchar_t));
        if (!new[i]) {
            for (int j = 0; j < i; j++) PyMem_Free(new[i]);
            PyMem_Free(new);
            return NULL;
        }
        for (int j = 0; j < max_x; j++) new[i][j] = input[i][j];
    }
    return new;
}

static void free_input(wchar_t **input)
{
    if (!input) return;
    for (int i = 0; input[i]; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
}

typedef struct node_s {
    wchar_t **input;
    size_t score;
} node;

typedef struct linked_list_s {
    node input;
    struct linked_list_s *next;
} link_list;

static wchar_t **pop_link(link_list **list)
{
    if (!list || !(*list)) return NULL;
    link_list *curr = (*list);
    link_list *next = curr->next;
    wchar_t **returned = curr->input.input;
    PyMem_Free(curr);
    (*list) = next;
    return returned;
}

static void free_list(link_list *list)
{
    if (!list) return;
    link_list *curr = list;
    link_list *next;
    while (curr) {
        next = curr->next;
        free_input(curr->input.input);
        curr = next;
    }
    return;
}

/* counts the number of dots in the input */
static size_t node_score(wchar_t **input, int max_x, int max_y)
{
    size_t count = 0;
    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (input[i][j] == L'.') count++;
        }
    }
    return count;
}

/* add a new link_list made from input into the list */
static int add_into_list(link_list **list, wchar_t **input, int max_x, int max_y)
{
    link_list *new_link = PyMem_Calloc(1, sizeof(link_list));

    if (!new_link) return -1;
    new_link->input.input = input;
    new_link->input.score = node_score(input, max_x, max_y);
    new_link->next = NULL;
    if (!(*list)) {
        (*list) = new_link;
        return 0;
    }
    if ((*list)->input.score < new_link->input.score) {
        new_link->next = (*list);
        (*list) = new_link;
        return 0;
    }
    link_list *iter = (*list);
    while (iter->next) {
        if (iter->next->input.score > new_link->input.score) {
            new_link->next = iter->next;
            iter->next = new_link;
            return 0;
        }
        iter = iter->next;
    }
    iter->next = new_link;
    return 0;
}

value_conv TOGO[] = {
    {CONNECTS_LEFT | CONNECTS_DOWN, L'7'},
    {CONNECTS_UP | CONNECTS_DOWN, L'|'},
    {CONNECTS_RIGHT | CONNECTS_DOWN, L'F'},
    {CONNECTS_LEFT | CONNECTS_UP, L'J'},
    {CONNECTS_RIGHT | CONNECTS_UP, L'L'},
    {CONNECTS_LEFT | CONNECTS_RIGHT, L'-'},
    {0, 0},
};

static int change_pos_from_value(value_conv value, int *x, int *y, int max_x, int max_y, int *from)
{
    int from_mask = ~(*from);
    if ((value.value & from_mask) == CONNECTS_LEFT) {
        if (*x <= 0) return -1;
        (*x)--;
        (*from) = CONNECTS_RIGHT; // we came from the right
        return 0;
    }
    if ((value.value & from_mask) == CONNECTS_RIGHT) {
        (*x)++;
        if (*x >= max_x) return -1;
        (*from) = CONNECTS_LEFT; // we came from the left
        return 0;
    }
    if ((value.value & from_mask) == CONNECTS_UP) {
        if (*y <= 0) return -1;
        (*y)--;
        (*from) = CONNECTS_DOWN; // we came from the down
        return 0;
    }
    if ((value.value & from_mask) == CONNECTS_DOWN) {
        (*y)++;
        if (*y >= max_y) return -1;
        (*from) = CONNECTS_UP; // we came from the up
        return 0;
    }
    return -1;
}

static int is_path_valid(wchar_t **input, int max_x, int max_y)
{
    int x = 0, y = 0;
    size_t number_of_nodes = 0;
    size_t exp = (size_t)max_x * (size_t)max_y;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (input[i][j] == L'#') exp--;
        }
    }

    int j;
    int from = CONNECTS_RIGHT; // top-left is guaranteed to be an F. we say we went from the right, so it goes down
    do {
        number_of_nodes++;
        j = 0;
        while (TOGO[j].to_put != input[y][x] && TOGO[j].to_put != 0) j++;
        if (TOGO[j].to_put == 0) {
            return -1; // error: went into a dot
        }
        if (change_pos_from_value(TOGO[j], &x, &y, max_x, max_y, &from) < 0) {
            return -1;
        }
    } while (x != 0 || y != 0);
    return (exp == number_of_nodes);
}

static size_t debug_len_list(link_list *list)
{
    size_t i = 0;

    while (list) {
        i++;
        list = list->next;
    }
    return i;
}

static void print_score_last_node(link_list *list)
{
    if (!list) return;
    while (list->next) {
        list = list->next;
    }
    printf("score of last node: %zu\n", list->input.score);
}

static int is_loop_itself(wchar_t **input, int max_x, int max_y)
{
    int8_t *visited = PyMem_Calloc(max_x * max_y, sizeof(int8_t));
    if (!visited) return -1;
    size_t exp = (size_t)max_x * (size_t)max_y;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (input[i][j] == L'#') exp--;
        }
    }

    for (int y = 0; y < max_y; y++) {
        for (int x = 0; x < max_x; x++) {
            if (visited[y * max_x + x]) continue;
            int c_x = x;
            int c_y = y;
            int j;
            while (TOGO[j].to_put != input[y][x] && TOGO[j].to_put != 0) j++;
            if (TOGO[j].to_put == 0) continue; // dot or #, skip

            int from = (TOGO[j].value & CONNECTS_RIGHT)? TOGO[j].value & ~CONNECTS_RIGHT : (TOGO[j].value & CONNECTS_LEFT) ? TOGO[j].value & ~CONNECTS_LEFT : CONNECTS_DOWN;
            // if tile goes right, then take other direction, else if it goes left, then take the other direction. If none went there, that means its UP to DOWN (|) so we take connects down
            size_t number_of_nodes = 0;
            int err = 0;
            do {
                number_of_nodes++;
                visited[c_y * max_x + c_x] = 1;
                j = 0;
                while (TOGO[j].to_put != input[c_y][c_x] && TOGO[j].to_put != 0) j++;
                if (TOGO[j].to_put == 0) {
                    err = 1;
                    break;
                }
                if (change_pos_from_value(TOGO[j], &c_x, &c_y, max_x, max_y, &from) < 0) {
                    err = 1;
                    break;
                }
            } while (c_x != x || c_y != y);
            if (err) continue; // went into dot, or other error.
            PyMem_Free(visited);
            return (exp != number_of_nodes); // a loop was found. 1 is returned if the loop is not the full map (i.e., error in system)
        }
    }
    PyMem_Free(visited);
    return 0;
}

static wchar_t **solve_path(wchar_t **input, int max_x, int max_y)
{
    /*
     * Method:
     * make copy of input
     * put it into a linked list.
     * solve the path using continue_until_cant
     * gets all possibilities for first point using find_possible_connections
     * make new nodes for each possibilities
     * continue until either there are no more nodes, or one circuit fullfill the conditions
     *
     * input gets freed itself.
     */
    link_list *list = NULL;
    wchar_t nexts[7] = {0};
    int iter = 0;
    contiue_until_cant(input, max_y, max_x);
    if (add_into_list(&list, input, max_x, max_y) < 0) {free_input(input); fprintf(stderr, "allocation error.\n"); return NULL;}
    while (list) {
        if (iter % 1000 == 0) {
            printf("current iteration nb: %d\n", iter);
            printf("score of first node: %zu\n", list->input.score);
            printf("size of list: %zu\n", debug_len_list(list));
            print_score_last_node(list);
        }
        iter++;
        wchar_t **input = pop_link(&list);
        if (!input) {
            free_list(list);
            fprintf(stderr, "allocation error.\n");
            return NULL; // weird error
        }
        int dot_x;
        int dot_y;
        if (find_possible_connections(input, max_x, max_y, nexts, &dot_x, &dot_y) == 1) {
            if (is_path_valid(input, max_x, max_y) == 1) {
                free_list(list);
                return input;
            }
            free_input(input);
            continue;
        }
        for (int i = 0; nexts[i] != L'\0'; i++) {
            wchar_t **new_input = copy_input(input, max_x, max_y);
            if (!new_input) {
                free_list(list);
                fprintf(stderr, "allocation error.\n");
                return NULL;
            }
            new_input[dot_y][dot_x] = nexts[i];
            contiue_until_cant(new_input, max_y, max_x);
            if (is_loop_itself(new_input, max_x, max_y) == 1) {
                free_input(new_input); // error in system (it loops in the middle)
                continue;
            }
            if (add_into_list(&list, new_input, max_x, max_y) < 0) {
                free_input(new_input);
                free_input(input);
                free_list(list);
                fprintf(stderr, "allocation error.\n");
                return NULL;
            }
        }
        free_input(input);
    }
    fprintf(stderr, "No solution.\n");
    return NULL;
}

static void part2(void)
{
    int size;
    wchar_t **input = get_input(&size);
    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    int max_x = (int)wcslen(input[0]);
    input = solve_path(input, max_x, size);
    if (!input) return;
    fprintf(stderr, "grid:\n");
    for (int i = 0; i < size; i++) {
        fprintf(stderr, "%ls\n", input[i]);
    }
    printf("grid score (Day 9, part two answer:) %llu\n", grid_score(input, size, max_x));
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}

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
