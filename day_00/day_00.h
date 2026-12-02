#ifndef DAY_00_H
#define DAY_00_H

    #include <Python.h>
    #include <limits.h>
    #define PHASE1 1
    #define PHASE2 2
    #define FLAG_DEBUG 4
    #define HELP 8

typedef struct option_s {
    const wchar_t *long_;
    wchar_t short_;
    int flag;
    int sets_pos;
} option_t;

option_t OPTIONS[] = {
    {L"1", '\0', PHASE1, 1},
    {L"2", '\0', PHASE2, 1},
    {L"--help", 'h', HELP, 0},
    {L"--debug", 'd', FLAG_DEBUG, 0},
    {NULL, 0, 0, 0},
};

/*
 * Builtin module, for the read builtin, and other per-day needed.
 * Must be set in the PyModule_INIT func
 */
static PyObject *builtins_module;

/*
 * converts "argv" (actually, any list[str] into a wchar_t** usable in C)
 * Silently returns NULL on failure.
 */
static wchar_t **sys_argv_to_db_pointer(PyObject *argv, int *ac)
{
    if (!argv || !PyList_Check(argv)) {
        return NULL;
    }

    Py_ssize_t max_i = PyList_Size(argv);
    if (max_i < 0) {
        return NULL;
    }
    if (max_i > INT_MAX) {
        return NULL;
    }

    wchar_t **av = PyMem_Calloc((size_t)max_i + 1, sizeof(*av));

    if (!av) {
        return NULL;
    }

    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyObject *string = PyList_GetItem(argv, i);

        if (!string || !PyUnicode_Check(string)) {
            goto error;
        }

        av[i] = PyUnicode_AsWideCharString(string, NULL);
        if (!av[i]) {
            goto error;
        }
    }

    (*ac) = (int)max_i;
    return av;

error:
    for (Py_ssize_t i = 0; i < max_i; i++) {
        PyMem_Free(av[i]);
    }
    PyMem_Free(av);
    return NULL;
}

static int parse_option(wchar_t *arg)
{
    int flag = 0;
    int i = 1;
    int j;

    while (arg[i]) {
        for (j = 0; (OPTIONS[j].long_ || OPTIONS[j].short_) && arg[i] != OPTIONS[j].short_; j++);
        if (!OPTIONS[j].short_) {
            fprintf(stderr, "Unknown short option '-%lc' (skipped)\n", arg[i]);
        } else {
            flag |= OPTIONS[j].flag;
        }
        i++;
    }
    return flag;
}

static int parse_args(int ac, wchar_t **av)
{
    int seen_positional = 0;
    int flag = 0;
    int j;

    if (!av) return (PHASE1 | PHASE2);
    for (int i = 1; i < ac; i++) {
        for (j = 0; (OPTIONS[j].long_ || OPTIONS[j].short_) && !(OPTIONS[j].long_ && !wcscmp(OPTIONS[j].long_, av[i])); j++);
        if (OPTIONS[j].long_) {
            flag |= OPTIONS[j].flag;
            if (OPTIONS[j].sets_pos) seen_positional = 1;
        } else if (av[i][0] == '-') {
            flag |= parse_option(av[i]);
        } else {
            fprintf(stderr, "Cannot use positional argument '%ls' (expected '1', '2', '-d', '-h', '--debug', '--help') (skipped)\n", av[i]);
        }
    }
    if (!seen_positional) flag |= (PHASE1 | PHASE2);
    return flag;
}

/* Prints the time between t1 and t2. No rounding */
static void print_time(struct timespec *t1, struct timespec *t2)
{
    long diff_sec = (t2->tv_sec - t1->tv_sec);
    long diff_nsec = (t2->tv_nsec - t1->tv_nsec);

    if (diff_nsec < 0) {
        diff_sec -= 1;
        diff_nsec += 1000000000L;
    }
    if (diff_sec <= 0) {
        if (diff_nsec <= 100000L) {
            printf("%ldns\n", diff_nsec);
        } else if (diff_nsec <= 100000000) {
            printf("%ld.%.2ldus\n", diff_nsec / 1000L, (diff_nsec % 1000L) / 10L);
        } else {
            printf("%ld.%.2ldms\n", diff_nsec / 1000000L, (diff_nsec % 1000000L) / 10000L);
        }
    } else if (diff_sec <= 60) {
        printf("%ld.%.2lds\n", diff_sec, diff_nsec / 10000000L);
    } else {
        printf("%ld min, %.2ld.%.2lds\n", diff_sec / 60, diff_sec % 60, diff_nsec / 10000000L);
    }
    return;
}

/* Reads the input */
static PyObject *read_input(const char *filename)
{
    PyObject *f = PyObject_CallFunction(PyObject_GetAttrString(builtins_module, "open"), "s", filename);
    PyObject *r;

    if (!f) {
        return NULL;
    }
    r = PyObject_CallMethod(f, "read", NULL);
    PyObject_CallMethod(f, "close", NULL);
    if (!r) {
        return NULL;
    }
    return r;
}


#endif /* DAY_00_H defined */
