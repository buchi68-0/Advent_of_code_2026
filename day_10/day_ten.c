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

static void free_input(char ****input)
{
    if (!input) return;
    for (size_t i = 0; input[i]; i++) {
        // input[i] is a region, or char***
        for (size_t j = 0; input[i][j]; j++) {
            // input[i][j] is a grid, or char**
            for (size_t k = 0; input[i][j][k]; k++) {
                PyMem_Free(input[i][j][k]);
            }
        }
    }
    PyMem_Free(input);
}

static char ****get_input(void)
{
    // imports the day_ten_parsing module, gets a list of regions, which is itself a list of slots, which is itself a small grid.
    PyObject *parsing_module = PyImport_ImportModule("day_10.day_ten_parser");

    if (!parsing_module) return NULL;
    PyObject *parser = PyObject_GetAttrString(parsing_module, "parse");
    Py_DECREF(parsing_module);
    if (!parser) return NULL;

    PyObject *new_tuple = PyTuple_New(0);
    if (!new_tuple) {
        Py_DECREF(parser);
        return NULL;
    }
    PyObject *parsed = PyObject_Call(parser, new_tuple, NULL); // list[list[list[str]]]
    Py_DECREF(new_tuple);
    Py_DECREF(parser);
    if (!parsed || Py_IsNone(parsed) || !PyList_Check(parsed)) return NULL;

    Py_ssize_t max_i = PyList_Size(parsed);
    char ****returned = PyMem_Calloc(max_i + 1, sizeof(char ***));
    if (!returned) goto error;

    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *region = PyList_GetItem(parsed, i);
        Py_ssize_t max_j = 0;

        if (!PyList_Check(region)) {fprintf(stderr, "region is not a list\n"); goto error;}
        max_j = PyList_Size(region);
        returned[i] = PyMem_Calloc(max_j + 1, sizeof(char **));
        if (!returned[i]) goto error;
        for (Py_ssize_t j = 0; j < max_j; j++) {
            PyObject *slot = PyList_GetItem(region, j);
            Py_ssize_t max_k = 0;

            if (!PyList_Check(slot)) { fprintf(stderr, "slot is not a list\n"); goto error; }
            max_k = PyList_Size(slot);
            returned[i][j] = PyMem_Calloc(max_k + 1, sizeof(char *));
            if (!returned[i][j]) goto error;
            for (Py_ssize_t k = 0; k < max_k; k++) {
                PyObject *line = PyList_GetItem(slot, k);
                const char *line_as_str;

                if (!PyUnicode_Check(line)) { fprintf(stderr, "slot's content is not a str\n"); goto error; }
                line_as_str = PyUnicode_AsUTF8(line);
                if (!line_as_str) goto error;
                returned[i][j][k] = PyMem_Calloc(strlen(line_as_str) + 1, sizeof(char));
                if (!returned[i][j][k]) goto error;
                strcpy(returned[i][j][k], line_as_str);
            }
        }
    }
    Py_DECREF(parsed);
    return returned;
error:
    free_input(returned);
    Py_DECREF(parsed);
    fprintf(stderr, "error with input.\n");
    return NULL;
}

typedef struct node_s {
    int score; // Manhattan distance from S (goal)
    int steps; // number of steps made from beggining
    int x; // x coordinate of the robot on the track
    int y; // y coordinate of the robot on the track
} node_t; // A* node: first computed nodes are the ones where (score + steps) are the least

typedef struct link_list_s {
    node_t node;
    struct link_list_s *next;
} link_list_t;

/* used to get goal (S) or robot (@) */
static int get_char(char **slot, char c, int *gx, int *gy)
{
    for (int i = 0; slot[i]; i++) {
        for (int j = 0; slot[i][j]; j++) {
            if (slot[i][j] == c) {
                (*gy) = i;
                (*gx) = j;
                return 0;
            }
        }
    }
    return -1;
}

static node_t pop_list(link_list_t **list)
{
    link_list_t *node = (*list);
    link_list_t *next = node->next;
    node_t returned = node->node;
    PyMem_Free(node);
    (*list) = next;
    return returned;
}

static int add_to_list(link_list_t **list, node_t node)
{
    link_list_t *new_node;
    int total_score = node.score + node.steps;
    link_list_t *next;
    link_list_t **clist = list; // is a pointer to start of list, or of a list->next

    while (*clist) {
        if ((*clist)->node.x == node.x && (*clist)->node.y == node.y) {
            if ((*clist)->node.steps <= node.steps) return 0; // node already present with same or better score
            next = (*clist)->next;
            PyMem_Free(*clist);
            (*clist) = next;
            continue;
        }
        clist = &((*clist)->next);
    }
    new_node = PyMem_Calloc(1, sizeof(link_list_t));
    if (!new_node) return -1;
    new_node->node = node;
    clist = list;
    while (*clist && (*clist)->node.score + (*clist)->node.steps <= total_score)
        clist = &((*clist)->next);
    new_node->next = (*clist);
    (*clist) = new_node;
    return 0;
}

static int try_one_pos(link_list_t **list, char **slot, int x, int y, int steps, int gx, int gy)
{
    if (x <= 0 || y <= 0 || !slot[y] || slot[y][x] == '#' || slot[y][x] == '\0') return 0;

    node_t new_node = {.x = x, .y = y, .steps = steps + 1, .score = ((abs(gx - x) + abs(gy - y)))};
    if (add_to_list(list, new_node) < 0) return -1;
    return 0;
}

static int add_4_orth_pos(link_list_t **list, char **slot, node_t node, int gx, int gy)
{
    if (try_one_pos(list, slot, node.x - 1, node.y, node.steps, gx, gy) < 0) return -1;
    if (try_one_pos(list, slot, node.x + 1, node.y, node.steps, gx, gy) < 0) return -1;
    if (try_one_pos(list, slot, node.x, node.y - 1, node.steps, gx, gy) < 0) return -1;
    return try_one_pos(list, slot, node.x, node.y + 1, node.steps, gx, gy);
}

static void free_list(link_list_t *list)
{
    link_list_t *next;

    while (list) {
        next = list->next;
        PyMem_Free(list);
        list = next;
    }
}

static int min_for_slot(char **slot)
{
    int goal_x, goal_y, robot_x, robot_y;

    if (get_char(slot, 'S', &goal_x, &goal_y) < 0) return -1;
    if (get_char(slot, '@', &robot_x, &robot_y) < 0) return -1;

    link_list_t *list = NULL;
    node_t node = {.x = robot_x, .y = robot_y, .score = (abs(robot_x - goal_x) + abs(robot_y - goal_y)), .steps = 0};

    if (add_to_list(&list, node) < 0) {
        fprintf(stderr, "allocation error.\n");
        return -1;
    }
    while (list) {
        node_t node = pop_list(&list);

        if (node.x == goal_x && node.y == goal_y) {
            free_list(list);
            return node.steps;
        }

        if (add_4_orth_pos(&list, slot, node, goal_x, goal_y) < 0) {
            free_list(list);
            fprintf(stderr, "allocation error.\n");
            return -1;
        }
    }
    fprintf(stderr, "no solution for slot.\n");
    return -1;
}

static long long score_of_region(char ***region)
{
    long long ret = 0;
    int tmp = 0;

    for (int i = 0; region[i]; i++) {
        tmp = min_for_slot(region[i]);
        if (tmp < 0) return -1LL;
        ret += (long long)tmp;
    }
    return ret;
}

static void part1(void)
{
    /* goal: count the fewest ammount of steps
     * for each robots (steps S) to go to shelters (setps @)
     * method: use A* on each region
     */
    char ****input = get_input();

    if (!input) return;
    printf("made input.\n");
    unsigned long long score = 1;
    long long tmp_val;
    for (int i = 0; input[i]; i++) {
        tmp_val = score_of_region(input[i]);
        if (tmp_val < 0) {
            free_input(input);
            return;
        }
        score *= (unsigned long long)tmp_val;
        printf("made one region\n");
    }
    printf("Day 10, part one answer: %llu\n", score);
    free_input(input);
}

typedef struct {
    int x;
    int y;
} coords;


static int try_one_pos_no_score(link_list_t **list, char **slot, int x, int y, int steps)
{
    if (x <= 0 || y <= 0 || !slot[y] || slot[y][x] == '#' || slot[y][x] == '\0') return 0;

    node_t new_node = {.x = x, .y = y, .steps = steps + 1, .score = 0};
    if (add_to_list(list, new_node) < 0) return -1;
    return 0;
}

static int add_4_orth_pos_no_score(link_list_t **list, char **slot, node_t node)
{
    if (try_one_pos_no_score(list, slot, node.x - 1, node.y, node.steps) < 0) return -1;
    if (try_one_pos_no_score(list, slot, node.x + 1, node.y, node.steps) < 0) return -1;
    if (try_one_pos_no_score(list, slot, node.x, node.y - 1, node.steps) < 0) return -1;
    return try_one_pos_no_score(list, slot, node.x, node.y + 1, node.steps);
}

static short **make_score_array_slot(char **slot)
{
    int size_y = 0;
    int size_x = strlen(slot[0]);

    while (slot[size_y]) size_y++;
    int goal_x, goal_y;
    if (get_char(slot, '@', &goal_x, &goal_y) < 0) {
        return NULL;
    }

    short **returned = PyMem_Calloc(size_y + 1, sizeof(short *));
    if (!returned) {printf("memory error");return NULL;}
    for (int i = 0; i < size_y; i++) {
        returned[i] = PyMem_Calloc(size_x, sizeof(short));
        if (!returned[i]) {
            for (int j = 0; j < i; j++) PyMem_Free(returned[j]);
            PyMem_Free(returned);
            printf("memory error");
            return NULL;
        }
    }
    link_list_t *list = NULL; // nodes will only store x, y and steps. score is unused
    node_t node = {.x = goal_x, .y = goal_y, .steps = 0, .score = 0};

    if (add_to_list(&list, node) < 0) {
        for (int i = 0; returned[i]; i++) PyMem_Free(returned[i]);
        PyMem_Free(returned);
        return NULL;
    }
    while (list) {
        node_t node = pop_list(&list);

        if (returned[node.y][node.x] <= node.steps) continue;
        returned[node.y][node.x] = node.steps;

        if (add_4_orth_pos_no_score(&list, slot, node) < 0) {
            for (int i = 0; returned[i]; i++) PyMem_Free(returned[i]);
            PyMem_Free(returned);
            return NULL;
        }
    }
    return returned;
}

static short ***make_score_array_region(char ***region)
{
    int nb_slots = 0;
    short ***returned;

    while (region[nb_slots]) nb_slots++;

    returned = PyMem_Calloc(nb_slots + 1, sizeof(short **));
    if (!returned) return NULL;
    for (int i = 0; region[i]; i++) {
        returned[i] = make_score_array_slot(region[i]);
        if (!returned[i]) {
            free_input((char ***[2]){(char ***)returned, NULL});
            return NULL;
        }
    }
    return returned;
}

/*
 * score map: a short****, 1 short*** for each region, 1 short ** for each slot, that tells for each tile
 * the minimum ammount of steps towards the goal (locally)
 * the grid:
 * #####
 * #S#.#
 * #...#
 * #.###
 * #..@#
 * #####
 * would become:
 * 00000
 * 05070
 * 04560
 * 03000
 * 02100
 * 00000
 * if, for each nodes, after moving, the score is diminishing FOR ALL OF THEM
 * the move is not counted.
 * more specifically, is only kept all movement where any nodes are going towards the goal
 */
static short ****make_score_array(char ****input)
{
    int nb_regions = 0;
    short ****returned;

    while (input[nb_regions]) nb_regions++;
    returned = PyMem_Calloc(nb_regions, sizeof(short **));
    if (!returned) return NULL;
    for (int i = 0; input[i]; i++) {
        returned[i] = make_score_array_region(input[i]);
        if (!returned[i]) {
            free_input((char ****)returned);
            return NULL;
        }
    }
    return returned;
}

typedef struct {
    int steps;
    int score;
    coords *coords;
} broad_node_t;


typedef struct broad_link_list_s {
    broad_node_t node;
    struct broad_link_list_s *next;
} broad_link_list_t;

static broad_node_t pop_blist(broad_link_list_t **list)
{
    broad_link_list_t *node = (*list);
    broad_link_list_t *next = node->next;
    broad_node_t returned = node->node;
    PyMem_Free(node);
    (*list) = next;
    return returned;
}

static int worth_visiting(PyObject *visited, const coords *c, int nb_coords, int nb_steps, int push)
{
    PyObject *key = PyBytes_FromStringAndSize((const char *)c, nb_coords * sizeof(coords));

    if (!key) return -1;

    PyObject *val = PyDict_GetItem(visited, key);
    if (!val) {
        PyObject *new_val = PyLong_FromLong(nb_steps);
        if (!new_val || PyDict_SetItem(visited, key, new_val) < 0) {
            Py_XDECREF(new_val);
            Py_DECREF(key);
            return -1;
        }
        Py_DECREF(new_val);
        Py_DECREF(key);
        return 1;
    }
    int score = PyLong_AsLong(val);
    if (score < nb_steps) {Py_DECREF(key);return 0;}
    if (score == nb_steps) {
        Py_DECREF(key);
        return (push == 1) ? 0 : 1;
    }
    PyObject *new_val = PyLong_FromLong(nb_steps);
    if (!new_val || PyDict_SetItem(visited, key, new_val) < 0) {
        Py_XDECREF(new_val);
        Py_DECREF(key);
        return -1;
    }
    Py_DECREF(new_val);
    Py_DECREF(key);
    return 1;
}

static int is_coord_equal(coords *c1, coords *c2, int nb_coords)
{
    for (int i = 0; i < nb_coords; i++) {
        if (c1[i].x != c2[i].x || c1[i].y != c2[i].y) return 0;
    }
    return 1;
}

static int add_to_blist(broad_link_list_t **list, broad_node_t node, int nb_coords, PyObject *visited)
{
    broad_link_list_t *new_node;
    int total_score = node.score + node.steps;
    broad_link_list_t *next;
    broad_link_list_t **clist = list; // is a pointer to start of list, or of a list->next
    int visit_ = worth_visiting(visited, node.coords, nb_coords, node.steps, 1);

    if (visit_ < 0) {
        return -1;
    }
    if (visit_ == 0) {
        PyMem_Free(node.coords);
        return 0;
    }
    new_node = PyMem_Calloc(1, sizeof(broad_link_list_t));
    if (!new_node) return -1;
    new_node->node = node;
    clist = list;
    while (*clist && (*clist)->node.score + (*clist)->node.steps < total_score)
        clist = &((*clist)->next);
    while (*clist && (*clist)->node.score + (*clist)->node.steps == total_score && (*clist)->node.steps > node.steps)
        clist = &((*clist)->next);
    new_node->next = (*clist);
    (*clist) = new_node;
    return 0;
}

static int node_score(coords *node_coords, short ***region_score, int nb_coords)
{
    int score = 0;
    for (int i = 0; i < nb_coords; i++) {
        score += region_score[i][node_coords[i].y][node_coords[i].x];
    }
    return score;
}

static int test_one_b(broad_link_list_t **list, char ***region, int dx, int dy, broad_node_t from, int nb_coords, PyObject *visited, short ***region_score)
{
    coords *new_coords = PyMem_Calloc(nb_coords, sizeof(coords));
    int went_forward = 0;

    for (int i = 0; i < nb_coords; i++) {
        int sx = from.coords[i].x + dx;
        int sy = from.coords[i].y + dy;
        if (sx < 0 || sy < 0 || !region[i][sy] || region[i][sy][sx] == '#' || region[i][sy][sx] == '\0') {
            new_coords[i] = from.coords[i]; // automatically did not advance
        } else {
            new_coords[i].x = sx;
            new_coords[i].y = sy;
            if (region_score[i][sy][sx] <= region_score[i][from.coords[i].y][from.coords[i].y]) went_forward = 1;
        }
    }
    if (!went_forward) {
        // or not stayed in place
        PyMem_Free(new_coords);
        return 0;
    }
    broad_node_t new_node = {.coords = new_coords, .steps = from.steps + 1, .score = node_score(new_coords, region_score, nb_coords)};
    // check if visited (which is now a dict), has already the same coordinates with less steps
    if (add_to_blist(list, new_node, nb_coords, visited) < 0) {
        PyMem_Free(new_coords);
        return -1;
    }
    return 0;
}

static int add_4_pos_b(broad_link_list_t **list, char ***region, broad_node_t node, int nb_coords, PyObject *visited, short ***region_score)
{

    if (test_one_b(list, region, -1, 0, node, nb_coords, visited, region_score) < 0) return -1;
    if (test_one_b(list, region, 1, 0, node, nb_coords, visited, region_score) < 0) return -1;
    if (test_one_b(list, region, 0, -1, node, nb_coords, visited, region_score) < 0) return -1;
    return test_one_b(list, region, 0, 1, node, nb_coords, visited, region_score);
}

static int nb_slots(char ***region)
{
    int i = 0;
    while (region[i]) i++;
    return i;
}

static void free_blist(broad_link_list_t *list)
{
    broad_link_list_t *next;

    while (list) {
        next = list->next;
        PyMem_Free(list);
        PyMem_Free(list->node.coords);
        list = next;
    }
}

static int broadcast_min_region(char ***region, short ***region_score)
{
    int nb_coords = nb_slots(region);
    coords *goals = PyMem_Calloc(nb_coords, sizeof(coords));
    coords *robots = PyMem_Calloc(nb_coords, sizeof(coords));
    PyObject *best_steps = PyDict_New();
    int iter = 0;

    if (!goals || !robots || !best_steps) {
        PyMem_Free(robots);
        PyMem_Free(goals);
        Py_XDECREF(best_steps);
        return -1;
    }
    for (int i = 0; i < nb_coords; i++) {
        if (get_char(region[i], 'S', &goals[i].x, &goals[i].y) < 0) return -1;
        if (get_char(region[i], '@', &robots[i].x, &robots[i].y) < 0) return -1;
    }

    broad_link_list_t *list = NULL;
    broad_node_t node = {.coords = robots, .score = node_score(robots, region_score, nb_coords), .steps = 0};

    if (add_to_blist(&list, node, nb_coords, best_steps) < 0) {
        PyMem_Free(robots);
        fprintf(stderr, "allocation error.\n");
        goto error;
    }
    while (list) {
        broad_node_t node = pop_blist(&list);
        if (iter % 5000 == 0) {
            printf("iter: %d\n", iter);
            printf("dict size: %zu\n", PyDict_Size(best_steps));
        }
        iter++;

        int _vi = worth_visiting(best_steps, node.coords, nb_coords, node.steps, 0);
        if (_vi < 0) {
            free_blist(list);
            PyMem_Free(node.coords);
            fprintf(stderr, "allocation error.\n");
            goto error;
        } else if (_vi == 0) {
            PyMem_Free(node.coords);
            continue; // not worth
        }

        if (is_coord_equal(node.coords, goals, nb_coords)) {
            free_blist(list);
            PyMem_Free(node.coords);
            PyMem_Free(goals);
            Py_DECREF(best_steps);
            return node.steps;
        }

        if (add_4_pos_b(&list, region, node, nb_coords, best_steps, region_score) < 0) {
            free_blist(list);
            PyMem_Free(node.coords);
            fprintf(stderr, "allocation error.\n");
            goto error;
        }
        PyMem_Free(node.coords);
    }
    fprintf(stderr, "no solution for slot.\n");
error:
    PyMem_Free(goals);
    Py_DECREF(best_steps);
    return -1;
}

static void part2(void)
{
    /* preshot: part2 is part1, but for each region, all robots follow the same moves
     * (so you have to block the movement of rboots that would go into walls (#))
     * (and use a better A*)
     */
    /* oh my gosh no way it was that */
    char ****input = get_input();

    if (!input) return;
    printf("made input.\n");
    short ****score_table = make_score_array(input);
    if (!score_table) {
        printf("failed to make score of table.\n");
        free_input(input);
        return;
    }
    printf("please hold, this one's long but does ultimately works.\n");
    unsigned long long score = 1;
    long long tmp_val;
    for (int i = 0; input[i]; i++) {
        tmp_val = (long long)broadcast_min_region(input[i], score_table[i]);
        if (tmp_val < 0) {
            free_input(input);
            free_input((char ****)score_table);
            return;
        }
        score *= (unsigned long long)tmp_val;
        printf("made region %d\n", i);
    }
    printf("Day 10, part two answer: %llu\n", score);
    free_input(input);
    free_input((char ****)score_table);
}

#include "../day_00/main.c"

static PyMethodDef day_ten_methods[] = {
    {"main", &py_main, METH_NOARGS, "main entry point of day 10"},
    {NULL, NULL, 0, NULL}
};

static struct PyModuleDef day_ten_module = {
    PyModuleDef_HEAD_INIT,
    .m_name = "day_ten",
    .m_doc = "Advent of Code day 10 module.",
    .m_size = -1,
    .m_methods = day_ten_methods,
};

PyMODINIT_FUNC
PyInit_day_ten(void)
{
    builtins_module = PyImport_ImportModule("builtins");
    if (!builtins_module) return NULL;

    PyObject *module = PyModule_Create(&day_ten_module);

    if (!module) return NULL;

    return module;
}
