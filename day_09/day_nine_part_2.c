/* included inside day_nine.c 
 * MT did get made by AI
 * my prunning was good, and the size of the list you can see would be the same without MT
 * It helped getting the answer in less than a night, instead of running it for a full day
 */

#include <Python.h> // for the IDE
#include <errno.h>
#include <pthread.h>
#include <time.h>

#define SOLVER_WORKER_COUNT 12

static void *worker_pymem_calloc(size_t count, size_t size)
{
    PyGILState_STATE gil_state = PyGILState_Ensure();
    void *result = PyMem_Calloc(count, size);
    PyGILState_Release(gil_state);
    return result;
}

static void *worker_pymem_realloc(void *ptr, size_t size)
{
    PyGILState_STATE gil_state = PyGILState_Ensure();
    void *result = PyMem_Realloc(ptr, size);
    PyGILState_Release(gil_state);
    return result;
}

static void worker_pymem_free(void *ptr)
{
    PyGILState_STATE gil_state = PyGILState_Ensure();
    PyMem_Free(ptr);
    PyGILState_Release(gil_state);
}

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
        list->data = worker_pymem_calloc(new_size * 2, sizeof(int));
        if (!list->data) return -1;
        list->cap = new_size;
        return 0;
    } else {
        void *tmp = worker_pymem_realloc(list->data, new_size * 2 * sizeof(int));
        if (!tmp) {
            return -1;
        }
        list->data = tmp;
        list->cap = new_size;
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
    worker_pymem_free(list->data);
}

static int check_integrity(u_int8_t *input, int max_x, int max_y)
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
                input[i * max_x + j] == 8) return 1;
            if ((input[i * max_x + j] & CONNECTS_LEFT) && (IS_LEFT_BLOCKING(input, j, i, max_x, max_y))) return 1;
            if ((input[i * max_x + j] & CONNECTS_RIGHT) && (IS_RIGHT_BLOCKING(input, j, i, max_x, max_y))) return 1;
            if ((input[i * max_x + j] & CONNECTS_UP) && (IS_UP_BLOCKING(input, j, i, max_x, max_y))) return 1;
            if ((input[i * max_x + j] & CONNECTS_DOWN) && (IS_DOWN_BLOCKING(input, j, i, max_x, max_y))) return 1;
        }
    }

    u_int8_t *visited = worker_pymem_calloc((size_t)max_x * (size_t)max_y, sizeof(*visited));
    if (!visited) return -1;
    coord_list list = {.first = 0, .last = 0, .cap = 0, .data = NULL};
    int result = 0;

    if (add_to_coord_list(&list, 0, 0, max_x, visited) < 0) {
        result = -1;
        goto cleanup;
    }
    int x;
    int y;
    while (list.first != list.last) {
        pop_coord_list(&list, &x, &y);
        if (input[y * max_x + x] & CONNECTS_LEFT) {
            if (add_to_coord_list(&list, x - 1, y, max_x, visited) < 0) {
                result = -1;
                goto cleanup;
            }
        }
        if (input[y * max_x + x] & CONNECTS_RIGHT) {
            if (add_to_coord_list(&list, x + 1, y, max_x, visited) < 0) {
                result = -1;
                goto cleanup;
            }
        }
        if (input[y * max_x + x] & CONNECTS_UP) {
            if (add_to_coord_list(&list, x, y - 1, max_x, visited) < 0) {
                result = -1;
                goto cleanup;
            }
        }
        if (input[y * max_x + x] & CONNECTS_DOWN) {
            if (add_to_coord_list(&list, x, y + 1, max_x, visited) < 0) {
                result = -1;
                goto cleanup;
            }
        }
    }
    for (int i = 0; i < max_x * max_y; i++) {
        if (visited[i] == 0 && input[i] != 0) {
            result = 1;
            break;
        }
    }

cleanup:
    free_coord_list(&list);
    worker_pymem_free(visited);
    return result;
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
    u_int8_t *new_arr = worker_pymem_calloc((size_t)max_x * (size_t)max_y, sizeof(u_int8_t));

    if (!new_arr) return NULL;
    memcpy(new_arr, input, max_x * max_y * sizeof(u_int8_t));
    return new_arr;
}

typedef struct linked_list_s {
    u_int8_t *input;
    struct linked_list_s *next;
} link_list;

typedef struct {
    pthread_mutex_t mutex;
    pthread_cond_t cond;
    link_list *head;
    link_list *tail;
    size_t queued;
    size_t active;
    size_t processed;
    int stop;
    int error;
    int max_x;
    int max_y;
    u_int8_t *solution;
} search_context;

enum {
    SEARCH_ERROR_NONE,
    SEARCH_ERROR_MEMORY,
    SEARCH_ERROR_THREAD,
};

static link_list *pop_link(link_list **list, link_list **end)
{
    if (!list || !(*list)) return NULL;
    link_list *curr = (*list);
    (*list) = curr->next;
    curr->next = NULL;
    if (!(*list)) (*end) = NULL;
    return curr;
}

static void free_list(link_list *list)
{
    if (!list) return;
    link_list *curr = list;
    link_list *next;
    while (curr) {
        next = curr->next;
        PyMem_Free(curr->input);
        PyMem_Free(curr);
        curr = next;
    }
    return;
}

static link_list *create_link(u_int8_t *input)
{
    link_list *new_link = worker_pymem_calloc(1, sizeof(link_list));

    if (new_link) new_link->input = input;
    return new_link;
}

/* add a new link_list made from input into the list */
static int add_into_list(link_list **list, link_list **end, u_int8_t *input)
{
    link_list *new_link = create_link(input);

    if (!new_link) return -1;
    if (!(*end)) {
        (*list) = new_link;
        (*end) = new_link;
        return 0;
    }
    (*end)->next = new_link;
    (*end) = new_link;
    return 0;
}

static int search_is_stopped(search_context *context)
{
    pthread_mutex_lock(&context->mutex);
    int stopped = context->stop;
    pthread_mutex_unlock(&context->mutex);
    return stopped;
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
                        if (!(collector[0] & CONNECTS_RIGHT) && j < max_x - 1) array[i * max_x + j + 1] &= ~CONNECTS_LEFT;
                        if (!(collector[0] & CONNECTS_UP) && i > 0) array[(i - 1) * max_x + j] &= ~CONNECTS_DOWN;
                        if (!(collector[0] & CONNECTS_DOWN) && i < max_y - 1) array[(i + 1) * max_x + j] &= ~CONNECTS_UP;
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
            for (int j = 0; j < i; j++) PyMem_Free(new[j]);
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

static void append_link_locked(search_context *context, link_list *link)
{
    link->next = context->head;
    if (!context->tail) context->tail = link;
    context->head = link;
    context->queued++;
}

static void stop_search(search_context *context, int error)
{
    pthread_mutex_lock(&context->mutex);
    if (!context->stop) {
        context->stop = 1;
        context->error = error;
    }
    pthread_cond_broadcast(&context->cond);
    pthread_mutex_unlock(&context->mutex);
}

static int debug_score(u_int8_t *input, int max_x, int max_y)
{
    int score = 0;

    for (int i = 0; i < max_y; i++) {
        for (int j = 0; j < max_x; j++) {
            if (IS_DOT(input[i * max_x + j])) score++;
        }
    }
    return score;
}

static void *search_worker(void *arg)
{
    search_context *context = arg;

    for (;;) {
        pthread_mutex_lock(&context->mutex);
        while (!context->stop && !context->head) {
            if (context->active == 0) {
                context->stop = 1;
                pthread_cond_broadcast(&context->cond);
                break;
            }
            pthread_cond_wait(&context->cond, &context->mutex);
        }
        if (context->stop) {
            pthread_mutex_unlock(&context->mutex);
            return NULL;
        }

        link_list *work = pop_link(&context->head, &context->tail);
        context->queued--;
        context->active++;
        size_t iteration = context->processed++;
        size_t queue_size = context->queued;
        int first_score = -1;
        int last_score = -1;
        if (iteration % 25000 == 0) {
            if (context->head) first_score = debug_score(context->head->input, context->max_x, context->max_y);
            if (context->tail) last_score = debug_score(context->tail->input, context->max_x, context->max_y);
        }
        pthread_mutex_unlock(&context->mutex);

        u_int8_t *input = work->input;
        worker_pymem_free(work);
        if (iteration % 25000 == 0) {
            printf("---------------------\n--- Iteration n°%zu ---\n---------------------\n", iteration);
            printf("size of list: %zu\n", queue_size);
            if (first_score >= 0) printf("score of first node: %d\n", first_score);
            if (last_score >= 0) printf("score of last node: %d\n", last_score);
        }
        int dot_x;
        int dot_y;
        u_int8_t nexts[7] = {0};
        if (find_possible_connections(input, context->max_x, context->max_y, nexts, &dot_x, &dot_y) == 1) {
            pthread_mutex_lock(&context->mutex);
            if (!context->stop) {
                context->solution = input;
                input = NULL;
                context->stop = 1;
            }
            context->active--;
            pthread_cond_broadcast(&context->cond);
            pthread_mutex_unlock(&context->mutex);
            worker_pymem_free(input);
            return NULL;
        }

        int error = SEARCH_ERROR_NONE;
        for (int i = 0; nexts[i] != 0; i++) {
            if (search_is_stopped(context)) break;
            u_int8_t *new_input = copy_input(input, context->max_x, context->max_y);
            if (!new_input) {
                error = SEARCH_ERROR_MEMORY;
                break;
            }
            new_input[dot_y * context->max_x + dot_x] = nexts[i];
            if (!(nexts[i] & CONNECTS_LEFT) && dot_x > 0) new_input[dot_y * context->max_x + dot_x - 1] &= ~CONNECTS_RIGHT;
            if (!(nexts[i] & CONNECTS_RIGHT) && dot_x < context->max_x - 1) new_input[dot_y * context->max_x + dot_x + 1] &= ~CONNECTS_LEFT;
            if (!(nexts[i] & CONNECTS_UP) && dot_y > 0) new_input[(dot_y - 1) * context->max_x + dot_x] &= ~CONNECTS_DOWN;
            if (!(nexts[i] & CONNECTS_DOWN) && dot_y < context->max_y - 1) new_input[(dot_y + 1) * context->max_x + dot_x] &= ~CONNECTS_UP;

            int integrity = check_integrity(new_input, context->max_x, context->max_y);
            if (integrity < 0) {
                worker_pymem_free(new_input);
                error = SEARCH_ERROR_MEMORY;
                break;
            }
            if (integrity > 0) {
                worker_pymem_free(new_input);
                continue;
            }

            link_list *link = create_link(new_input);
            if (!link) {
                worker_pymem_free(new_input);
                error = SEARCH_ERROR_MEMORY;
                break;
            }
            pthread_mutex_lock(&context->mutex);
            if (context->stop) {
                pthread_mutex_unlock(&context->mutex);
                worker_pymem_free(link->input);
                worker_pymem_free(link);
                break;
            }
            append_link_locked(context, link);
            pthread_cond_broadcast(&context->cond);
            pthread_mutex_unlock(&context->mutex);
        }

        worker_pymem_free(input);
        pthread_mutex_lock(&context->mutex);
        context->active--;
        if (error != SEARCH_ERROR_NONE && !context->stop) {
            context->stop = 1;
            context->error = error;
        } else if (!context->stop && !context->head && context->active == 0) {
            context->stop = 1;
        }
        pthread_cond_broadcast(&context->cond);
        int stopped = context->stop;
        pthread_mutex_unlock(&context->mutex);
        if (stopped) return NULL;
    }
}

static int wait_for_search(search_context *context)
{
    for (;;) {
        int stopped;
        int wait_error = 0;
        Py_BEGIN_ALLOW_THREADS
        pthread_mutex_lock(&context->mutex);
        if (!context->stop) {
            struct timespec deadline;
            if (clock_gettime(CLOCK_REALTIME, &deadline) != 0) {
                wait_error = errno;
            } else {
                deadline.tv_nsec += 100000000L;
                if (deadline.tv_nsec >= 1000000000L) {
                    deadline.tv_sec++;
                    deadline.tv_nsec -= 1000000000L;
                }
                int rc = pthread_cond_timedwait(&context->cond, &context->mutex, &deadline);
                if (rc != 0 && rc != ETIMEDOUT) wait_error = rc;
            }
        }
        stopped = context->stop;
        pthread_mutex_unlock(&context->mutex);
        Py_END_ALLOW_THREADS

        if (wait_error) {
            stop_search(context, SEARCH_ERROR_THREAD);
            return 0;
        }
        if (PyErr_CheckSignals() < 0) {
            stop_search(context, SEARCH_ERROR_NONE);
            return 1;
        }
        if (stopped) return 0;
    }
}

static u_int8_t *solve_path(wchar_t **in, int max_x, int max_y)
{
    u_int8_t *new_in = input_to_arr(in, max_x, max_y);
    if (!new_in) {
        if (!PyErr_Occurred()) PyErr_NoMemory();
        return NULL;
    }

    search_context context = {
        .max_x = max_x,
        .max_y = max_y,
    };
    int rc = pthread_mutex_init(&context.mutex, NULL);
    if (rc != 0) {
        PyMem_Free(new_in);
        PyErr_SetString(PyExc_RuntimeError, "could not initialize day 9 search mutex");
        return NULL;
    }
    rc = pthread_cond_init(&context.cond, NULL);
    if (rc != 0) {
        pthread_mutex_destroy(&context.mutex);
        PyMem_Free(new_in);
        PyErr_SetString(PyExc_RuntimeError, "could not initialize day 9 search condition");
        return NULL;
    }
    if (add_into_list(&context.head, &context.tail, new_in) < 0) {
        pthread_cond_destroy(&context.cond);
        pthread_mutex_destroy(&context.mutex);
        PyMem_Free(new_in);
        PyErr_NoMemory();
        return NULL;
    }
    context.queued = 1;

    pthread_t workers[SOLVER_WORKER_COUNT];
    int worker_count = 0;
    for (; worker_count < SOLVER_WORKER_COUNT; worker_count++) {
        rc = pthread_create(&workers[worker_count], NULL, search_worker, &context);
        if (rc != 0) {
            stop_search(&context, SEARCH_ERROR_THREAD);
            break;
        }
    }

    int interrupted = 0;
    if (worker_count == SOLVER_WORKER_COUNT) interrupted = wait_for_search(&context);

    int join_error = 0;
    Py_BEGIN_ALLOW_THREADS
    for (int i = 0; i < worker_count; i++) {
        if (pthread_join(workers[i], NULL) != 0) join_error = 1;
    }
    Py_END_ALLOW_THREADS

    if (join_error && context.error == SEARCH_ERROR_NONE) context.error = SEARCH_ERROR_THREAD;
    u_int8_t *solution = context.solution;
    free_list(context.head);
    pthread_cond_destroy(&context.cond);
    pthread_mutex_destroy(&context.mutex);

    if (interrupted) {
        PyMem_Free(solution);
        return NULL;
    }
    if (context.error == SEARCH_ERROR_MEMORY) {
        PyMem_Free(solution);
        PyErr_NoMemory();
        return NULL;
    }
    if (context.error == SEARCH_ERROR_THREAD) {
        PyMem_Free(solution);
        PyErr_SetString(PyExc_RuntimeError, "day 9 search worker failed");
        return NULL;
    }
    if (solution) return solution;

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
    if (!input) {
        PyMem_Free(solve);
        if (!PyErr_Occurred()) PyErr_NoMemory();
        return;
    }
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
