/* Requires a previous include of Python.h, and requires having already defined part1 and part2 as static void part1(void) */

static PyObject *py_main(PyObject *Py_UNUSED(self), PyObject *Py_UNUSED(args))
{
    PyObject *argv;
    int ac;
    wchar_t **av;
    struct timespec t1;
    struct timespec t2;

    argv = PySys_GetObject("argv");
    av = sys_argv_to_db_pointer(argv, &ac);
    if (!av) {
        return NULL;
    }

    int flags = parse_args(ac, av);
    if (flags & HELP) {
        printf(HELP_MESSAGE, ac > 0 ? av[0] : L"day_01");
        for (int i = 0; i < ac; i++) PyMem_Free(av[i]);
        PyMem_Free(av);
        Py_Exit(0);
    }

    for (int i = 0; i < ac; i++) PyMem_Free(av[i]);
    PyMem_Free(av);

    if (PyErr_Occurred()) {
        PyErr_Print();
        Py_RETURN_NONE;
    }
    if (flags & PHASE1) {
        if (flags & FLAG_DEBUG) {
            timespec_get(&t1, TIME_UTC);
        }
        part1();
        if (flags & FLAG_DEBUG) {
            timespec_get(&t2, TIME_UTC);
            printf("Time for phase 1: ");
            print_time(&t1, &t2);
        }
        if (PyErr_Occurred()) {
            PyErr_Print();
            Py_RETURN_NONE;
        }
    }
    if (flags & PHASE2) {
        if (flags & FLAG_DEBUG) {
            timespec_get(&t1, TIME_UTC);
        }
        part2();
        if (flags & FLAG_DEBUG) {
            timespec_get(&t2, TIME_UTC);
            printf("Time for phase 2: ");
            print_time(&t1, &t2);
        }
        if (PyErr_Occurred()) {
            PyErr_Print();
            Py_RETURN_NONE;
        }
    }
    Py_RETURN_NONE;
}
