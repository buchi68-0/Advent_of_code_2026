/* included inside day_nine.c */

#include <Python.h> // for the IDE

#define IS_LEFT_BLOCKING(a, x, y, mx, my) ((((x) - 1) < 0 || !(a[(y) * (mx) + (x) - 1] & CONNECTS_RIGHT)) ? CONNECTS_LEFT : 0)
#define IS_RIGHT_BLOCKING(a, x, y, mx, my) ((((x) + 1) >= mx || !(a[(y) * (mx) + (x) + 1] & CONNECTS_LEFT)) ? CONNECTS_RIGHT : 0)
#define IS_UP_BLOCKING(a, x, y, mx, my) (((y) - 1 < 0 || !(a[((y) - 1) * (mx) + (x)] & CONNECTS_DOWN)) ? CONNECTS_UP: 0)
#define IS_DOWN_BLOCKING(a, x, y, mx, my) ((((y) + 1) >= my || !(a[((y) + 1) * (mx) + (x)] & CONNECTS_UP)) ? CONNECTS_DOWN: 0)

#define IS_DOT(a) ( \
    (a) == (CONNECTS_DOWN | CONNECTS_LEFT | CONNECTS_UP | CONNECTS_RIGHT) ||    \
    (a) == (CONNECTS_DOWN | CONNECTS_LEFT | CONNECTS_UP) || \
    (a) == (CONNECTS_DOWN | CONNECTS_LEFT | CONNECTS_RIGHT) || \
    (a) == (CONNECTS_DOWN | CONNECTS_UP | CONNECTS_RIGHT) ||   \
    (a) == (CONNECTS_LEFT | CONNECTS_UP | CONNECTS_RIGHT)    \
) // is dot is when 3 or 4 possitions are possible

typedef struct {
    u_int8_t val;
    wchar_t cha;
} char_to_int;

char_to_int INPUT_CONV[] = {
    {CONNECTS_LEFT | CONNECTS_UP, L'J'},
    {CONNECTS_LEFT | CONNECTS_RIGHT, L'-'},
    {CONNECTS_UP | CONNECTS_RIGHT, L'L'},
    {CONNECTS_LEFT | CONNECTS_DOWN, L'7'},
    {CONNECTS_UP | CONNECTS_DOWN, L'|'},
    {CONNECTS_RIGHT | CONNECTS_DOWN, L'F'},
    {CONNECTS_DOWN | CONNECTS_RIGHT | CONNECTS_UP | CONNECTS_LEFT, L'.'},
    {0, '#'},
    {0, 0},
};

/* points are set to 0b1111, even if their surroundings are blocking 
 */
static void solve_points(u_int8_t *arr, int max_x, int max_y)
{
    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (arr[i * max_x + j] == 0b1111) {
                arr[i * max_x + j] &= ~(IS_LEFT_BLOCKING(arr, j, i, max_x, max_y));
                arr[i * max_x + j] &= ~(IS_RIGHT_BLOCKING(arr, j, i, max_x, max_y));
                arr[i * max_x + j] &= ~(IS_UP_BLOCKING(arr, j, i, max_x, max_y));
                arr[i * max_x + j] &= ~(IS_DOWN_BLOCKING(arr, j, i, max_x, max_y));
            }
        }
    }
}

/*
 * in uint8_t array: stored the direction the tile goes to
 * "7" goes to left and down, so it gets CONNECTS_LEFT | CONNECTS_DOWN
 */
static u_int8_t *input_to_arr(wchar_t **input, int max_x, int max_y)
{
    int k;
    u_int8_t *new_arr = PyMem_Calloc((size_t)max_x * (size_t)max_y, sizeof(u_int8_t));

    if (!new_arr) return NULL;
    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            k = 0;
            while (INPUT_CONV[k].cha != 0 && INPUT_CONV[k].cha != input[i][j]) k++;
            if (INPUT_CONV[k].cha == 0) {
                PyMem_Free(new_arr);
                return NULL;
            }
            new_arr[i * max_x + j] = INPUT_CONV[k].val;
        }
    }
    solve_points(new_arr, max_x, max_y);
    return new_arr;
}

typedef struct {
    size_t first;
    size_t last;
    size_t cap;
    int *data; // x, then y
} coord_list;

int reallocate_data(coord_list *list)
{
    size_t new_size = list->cap ? list->cap * 2 : 1024;

    if (!list->data) {
        list->data = PyMem_Calloc(new_size * 2, sizeof(int));
        if (!list->data) return -1;
        return 0;
    } else {
        void *tmp = PyMem_Realloc(list->data, new_size);
        if (!tmp) {
            PyMem_Free(list->data);
            return -1;
        }
        list->data = tmp;
        return 0;
    }
}
static int add_value(coord_list *list, int x, int y)
{
    if (list->first > 0) {
        list->first--;
        list->data[list->first * 2] = x;
        list->data[list->first * 2 + 1] = y;
        return 0;
    }
    if (list->last == list->cap) {
        if (reallocate_data(list) < 0) return -1;
    }
    list->data[list->last * 2] = x;
    list->data[list->last * 2 + 1] = y;
    list->last++;
    return 0;
}

static int add_to_coord_list(coord_list *list, int x, int y, int max_x, u_int8_t *visited)
{
    if (visited[y * max_x + x]) return 0;
    visited[y * max_x + x] = 1;
    return add_value(list, x, y);
}

static void pop_coord_list(coord_list *list, int *x, int *y)
{
    (*x) = list->data[list->first * 2];
    (*y) = list->data[list->first * 2 + 1];
    list->first++;
}

static void free_coord_list(coord_list *list)
{
    PyMem_Free(list->data);
}

static int check_integrity(u_int8_t *input, int max_x, int max_y, u_int8_t *visited)
{
    /* checks if any problem happened
     * problems:
     * one node has only one connection
     * one part of the input is not connected
     * one connection goes to a blocking node (e.g. "F-L", the '-' goes into a L, which is blocking)
     */
    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (input[i * max_x + j] == 1 ||
                input[i * max_x + j] == 2 ||
                input[i * max_x + j] == 4 ||
                input[i * max_x + j] == 8) return -1;
            if ((input[i * max_x + j] & CONNECTS_LEFT) && (IS_LEFT_BLOCKING(input, j, i, max_x, max_y))) return -1;
            if ((input[i * max_x + j] & CONNECTS_RIGHT) && (IS_RIGHT_BLOCKING(input, j, i, max_x, max_y))) return -1;
            if ((input[i * max_x + j] & CONNECTS_UP) && (IS_UP_BLOCKING(input, j, i, max_x, max_y))) return -1;
            if ((input[i * max_x + j] & CONNECTS_DOWN) && (IS_DOWN_BLOCKING(input, j, i, max_x, max_y))) return -1;
        }
    }
    memset(visited, 0, sizeof(u_int8_t) * max_x * max_y);
    if (!visited) return -1;
    coord_list list = {.first = 0, .last = 0, .cap = 0, .data = NULL};
    if (add_to_coord_list(&list, 0, 0, max_x, visited) < 0) return -1;
    int x;
    int y;
    while (list.first != list.last) {
        pop_coord_list(&list, &x, &y);
        if (input[y * max_x + x] & CONNECTS_LEFT) {
            if (add_to_coord_list(&list, x - 1, y, max_x, visited) < 0) {
                free_coord_list(&list);
                return -1;
            }
        }
        if (input[y * max_x + x] & CONNECTS_RIGHT) {
            if (add_to_coord_list(&list, x + 1, y, max_x, visited) < 0) {
                free_coord_list(&list);
                return -1;
            }
        }
        if (input[y * max_x + x] & CONNECTS_UP) {
            if (add_to_coord_list(&list, x, y - 1, max_x, visited) < 0) {
                free_coord_list(&list);
                return -1;
            }
        }
        if (input[y * max_x + x] & CONNECTS_DOWN) {
            if (add_to_coord_list(&list, x, y + 1, max_x, visited) < 0) {
                free_coord_list(&list);
                return -1;
            }
        }
    }
    for (int i = 0; i < max_x * max_y; i++) {
        if (visited[i] == 0 && input[i] != 0) {
            return -1;
        }
    }
    return 0;
}

static u_int8_t POSSIBLE_VALUES[] = {
    CONNECTS_LEFT | CONNECTS_UP,
    CONNECTS_LEFT | CONNECTS_RIGHT,
    CONNECTS_UP | CONNECTS_RIGHT,
    CONNECTS_LEFT | CONNECTS_DOWN,
    CONNECTS_UP | CONNECTS_DOWN,
    CONNECTS_RIGHT | CONNECTS_DOWN,
};

static int finish_find_possible_connections(u_int8_t *input, int x, int y, int max_x, int max_y, u_int8_t collector[7])
{
    int opened_pos = 0;
    int k = 0;

    collector[0] = 0;
    if (IS_LEFT_BLOCKING(input, x, y, max_x, max_y) == 0 && !IS_DOT(input[y * max_x + x - 1])) {
        opened_pos |= CONNECTS_LEFT;
    }
    if (IS_RIGHT_BLOCKING(input, x, y, max_x, max_y) == 0 && !IS_DOT(input[y * max_x + x + 1])) {
        opened_pos |= CONNECTS_RIGHT;
    }
    if (IS_UP_BLOCKING(input, x, y, max_x, max_y) == 0 && !IS_DOT(input[(y - 1) * max_x + x])) {
        opened_pos |= CONNECTS_UP;
    }
    if (IS_DOWN_BLOCKING(input, x, y, max_x, max_y) == 0 && !IS_DOT(input[(y + 1) * max_x + x])) {
        opened_pos |= CONNECTS_DOWN;
    }
    int i = 0;
    for (k = 0; k < sizeof(POSSIBLE_VALUES); k++) {
        if ((POSSIBLE_VALUES[k] & opened_pos) == opened_pos && (input[y * max_x + x] & POSSIBLE_VALUES[k]) == POSSIBLE_VALUES[k]) {
            collector[i] = POSSIBLE_VALUES[k];
            i++;
        }
    }
    collector[i] = 0;
    return 0;
}

/* finds the first dot character in the board.
 * checks all its surroundings.
 * makes a list (put into ``collector``, which is closed by a 0)
 * return 1 if no dot, 0 else
 */
static int find_possible_connections(u_int8_t *input, int max_x, int max_y, u_int8_t collector[7], int *dot_x, int *dot_y)
{
    collector[0] = 0;
    int x = -1;
    int y = -1;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (IS_DOT(input[i * max_x + j])) {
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

static u_int8_t *copy_input(u_int8_t *input, int max_x, int max_y)
{
    u_int8_t *new_arr = PyMem_Calloc((size_t)max_x * (size_t)max_y, sizeof(u_int8_t));

    memcpy(new_arr, input, max_x * max_y * sizeof(u_int8_t));
    return new_arr;
}

typedef struct node_s {
    u_int8_t *input;
    size_t score;
} node;

typedef struct linked_list_s {
    node input;
    struct linked_list_s *next;
} link_list;

static u_int8_t *pop_link(link_list **list)
{
    if (!list || !(*list)) return NULL;
    link_list *curr = (*list);
    link_list *next = curr->next;
    u_int8_t *returned = curr->input.input;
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
        PyMem_Free(curr->input.input);
        curr = next;
    }
    return;
}

/* counts the number of dots in the input */
static size_t node_score(u_int8_t *input, int max_x, int max_y)
{
    size_t count = 0;
    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (IS_DOT(input[i * max_x + j])) count++;
        }
    }
    return count;
}

/* add a new link_list made from input into the list */
static int add_into_list(link_list **list, u_int8_t *input, int max_x, int max_y)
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

static void add_until_cant_arr(u_int8_t *array, int max_x, int max_y)
{
    int modified = 1;
    u_int8_t collector[7] = {0};

    while (modified) {
        modified = 0;
        for (int i = 0; i < max_y; i++) {
            for (int j = 0; j < max_x; j++) {
                if (IS_DOT(array[i * max_x + j])) {
                    finish_find_possible_connections(array, j, i, max_x, max_y, collector);
                    if (collector[0] != 0 && collector[1] == 1) {
                        array[i * max_x + j] = collector[0];
                        if (!(collector[0] & CONNECTS_LEFT) && j > 0) array[i * max_x + j - 1] &= ~CONNECTS_RIGHT;
                        if (!(collector[0] & CONNECTS_RIGHT) && j < max_x) array[i * max_x + j + 1] &= ~CONNECTS_LEFT;
                        if (!(collector[0] & CONNECTS_UP) && i > 0) array[(i - 1) * max_x + j] &= ~CONNECTS_DOWN;
                        if (!(collector[0] & CONNECTS_DOWN) && i < max_y) array[(i + 1) * max_x + j] &= ~CONNECTS_UP;
                        modified = 1;
                    }
                }
            }
        }
    }
    return;
}

static wchar_t **input_from_arr(u_int8_t *array, int max_x, int max_y)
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
        for (int j = 0; j < max_x; j++) {
            if (array[i * max_x + j] == 0) {
                new[i][j] = L'#';
            } else if (array[i * max_x + j] == (CONNECTS_LEFT | CONNECTS_UP)) {
                new[i][j] = L'J';
            } else if (array[i * max_x + j] == (CONNECTS_LEFT | CONNECTS_RIGHT)) {
                new[i][j] = L'-';
            } else if (array[i * max_x + j] == (CONNECTS_UP | CONNECTS_RIGHT)) {
                new[i][j] = L'L';
            } else if (array[i * max_x + j] == (CONNECTS_LEFT | CONNECTS_DOWN)) {
                new[i][j] = L'7';
            } else if (array[i * max_x + j] == (CONNECTS_UP | CONNECTS_DOWN)) {
                new[i][j] = L'|';
            } else if (array[i * max_x + j] == (CONNECTS_RIGHT | CONNECTS_DOWN)) {
                new[i][j] = L'F';
            } else {
                new[i][j] = L'.';
            }
        }
    }
    return new;
}

static u_int8_t *solve_path(wchar_t **in, int max_x, int max_y)
{
    /*
     * Method:
     * make copy of input
     * put it into a linked list.
     * solve the path using continue_until_cant
     * gets all possibilities for first point using find_possible_connections
     * make new nodes for each possibilities
     * continue until either there are no more nodes, or one circuit fullfill the conditions
     */
    u_int8_t *new_in = input_to_arr(in, max_x, max_y);
    u_int8_t *visited = PyMem_Calloc(max_x * max_y, sizeof(u_int8_t));
    link_list *list = NULL;
    u_int8_t nexts[7] = {0};
    int iter = 0;
    add_until_cant_arr(new_in, max_y, max_x);
    if (add_into_list(&list, new_in, max_x, max_y) < 0) {PyMem_Free(new_in); fprintf(stderr, "allocation error.\n"); return NULL;}
    while (list) {
        if (iter % 1000 == 0) {
            printf("---------------------\n--- Iteration n°%d ---\n---------------------\n", iter);
            printf("score of first node: %zu\n", list->input.score);
            printf("size of list: %zu\n", debug_len_list(list));
            print_score_last_node(list);
        }
        iter++;
        u_int8_t *input = pop_link(&list);
        if (!input) {
            free_list(list);
            PyMem_Free(visited);
            fprintf(stderr, "allocation error.\n");
            return NULL; // weird error
        }
        int dot_x;
        int dot_y;
        if (find_possible_connections(input, max_x, max_y, nexts, &dot_x, &dot_y) == 1) {
            PyMem_Free(visited);
            free_list(list);
            return input;
        }
        for (int i = 0; nexts[i] != 0; i++) {
            u_int8_t *new_input = copy_input(input, max_x, max_y);
            if (!new_input) {
                free_list(list);
                PyMem_Free(visited);
                fprintf(stderr, "allocation error.\n");
                return NULL;
            }
            new_input[dot_y * max_x + dot_x] = nexts[i];
            if (!(nexts[i] & CONNECTS_LEFT) && dot_x > 0) new_input[dot_y * max_x + dot_x - 1] &= ~CONNECTS_RIGHT;
            if (!(nexts[i] & CONNECTS_RIGHT) && dot_x < max_x) new_input[dot_y * max_x + dot_x + 1] &= ~CONNECTS_LEFT;
            if (!(nexts[i] & CONNECTS_UP) && dot_y > 0) new_input[(dot_y - 1) * max_x + dot_x] &= ~CONNECTS_DOWN;
            if (!(nexts[i] & CONNECTS_DOWN) && dot_y < max_y) new_input[(dot_y + 1) * max_x + dot_x] &= ~CONNECTS_UP;
            /* if (check_integrity(new_input, max_x, max_y)) {
                PyMem_Free(new_input); // error in system (it loops in the middle, or some parts doesn't get explored)
                continue;
            }
            */
            add_until_cant_arr(new_input, max_y, max_x);
            if (check_integrity(input, max_x, max_y, visited)) {
                PyMem_Free(new_input); // error in system (it loops in the middle, or some parts doesn't get explored)
                continue;
            }
            if (add_into_list(&list, new_input, max_x, max_y) < 0) {
                PyMem_Free(new_input);
                PyMem_Free(input);
                free_list(list);
                PyMem_Free(visited);
                fprintf(stderr, "allocation error.\n");
                return NULL;
            }
        }
        PyMem_Free(input);
    }
    PyMem_Free(visited);
    fprintf(stderr, "No solution.\n");
    return NULL;
}

static void part2(void)
{
    int size;
    wchar_t **input = get_input(&size);
    if (!input) {if (!PyErr_Occurred()) PyErr_NoMemory(); return;}
    int max_x = (int)wcslen(input[0]);
    u_int8_t *solve = solve_path(input, max_x, size);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    if (!solve) {
        return;
    }
    input = input_from_arr(solve, max_x, size);
    fprintf(stderr, "grid:\n");
    for (int i = 0; i < size; i++) {
        fprintf(stderr, "%ls\n", input[i]);
    }
    printf("grid score (Day 9, part two answer:) %llu\n", grid_score(input, size, max_x));
    PyMem_Free(solve);
    for (int i = 0; i < size; i++) PyMem_Free(input[i]);
    PyMem_Free(input);
    return;
}
