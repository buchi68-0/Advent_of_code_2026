import numpy as np

"""
Solves day 7 part 2 using equations.

CPython gets fucked for this one, this works

How it works:
make all "facts" (e.g., A is at x,y) into equations A = (x, y) ; 2A - B - C = 0, ...
use np.linalg.svd to solve for X
this system also works for SHOVEL
I made a bit in day_seven.c.
I made the whole parsing, to get the matrix, but my Vh is not correct. I must have made a mistake somewhere
Fun fact: I tried to do the svd myself, but resigned and used numpy instead
"""

def main() -> None:
    f = open("inputs/day_07.txt", "r")
    input = f.read().splitlines(False)
    f.close()

    facts : dict[str, list[tuple[int, int] | tuple[str, tuple[int, int] | tuple[str, str]]]] = {}
    # a dict that stores, for each key, their infos
    # (tuple[int, int] => A is at x,y ;
    # tuple[str, tuple[int, int] => A is x,y from B] ;
    # tuple[str, str] => A is between B and C

    def solve_coords(a: str) -> tuple[int, int]:
        x = 0
        x_flag = 1
        y = 0
        y_flag = 1
        i = 0

        if (a[i] == '+'):
            i += 1
        if (a[i] == '-'):
            i += 1
            x_flag = -1
        while (a[i] != ','):
            x *= 10; x += int(a[i]); i += 1
        i += 1
        if (a[i] == '+'):
            i += 1
        if (a[i] == '-'):
            i += 1
            y_flag = -1
        while (i < len(a)):
            y *= 10; y += int(a[i]); i += 1
        return (x * x_flag, y * y_flag)


    for i in input:
        i_split = i.split()
        if i_split[2] == "at":
            facts.setdefault(i_split[0], list()).append(solve_coords(i_split[3]))
        elif i_split[2] == "between":
            facts.setdefault(i_split[0], list()).append((i_split[3], i_split[5]))
        else:
            facts.setdefault(i_split[0], list()).append((i_split[4], solve_coords(i_split[2])))

    print("made the facts")

    indexes : dict[str, int] = {}
    variables : list[str] = []

    def add_in(key):
        nonlocal indexes
        nonlocal variables
        if key not in indexes:
            indexes[key] = len(variables)
            variables.append(key)

    for key, value in facts.items():
        add_in(key)
        for fact in value:
            if type(fact[0]) is str:
                add_in(fact[0])
                if type(fact[1]) is str:
                    add_in(fact[1])

    print("made the indexes")

    equations: list[list[float]] = []
    result_x: list[float] = []
    result_y: list[float] = []
    # equations contains one equation
    # an equation is a list of coefficients of each variables, and a result
    # take variables A, B, C, D
    # if you have "A is at 10, 20"
    # you'll get A = (10, 20)
    # so:
    # [1, 0, 0, 0], 10, 20
    # if you have "A is +5,-5 from B"
    # you'll get A = B + (5, -5), or A - B = (5, -5)
    # so:
    # [-1, 1, 0, 0], 5, -5
    # if you have "C is between B and D"
    # you'll get 2C = B + D or 2C - B - D = 0
    # so:
    # [0, -1, -1, 2], 0, 0

    for key, value in facts.items():
        for fact in value:
            variable_count = [0 for _ in range(len(variables))]
            if type(fact[0]) is int:
                variable_count[indexes[key]] = 1.0
                equations.append(variable_count)
                result_x.append(fact[0])
                result_y.append(fact[1])
            else:
                if type(fact[1]) is str:
                    variable_count[indexes[key]] = 2.0
                    variable_count[indexes[fact[0]]] = -1.0
                    variable_count[indexes[fact[1]]] = -1.0
                    equations.append(variable_count)
                    result_x.append(0.0)
                    result_y.append(0.0)
                else:
                    variable_count[indexes[key]] = 1.0
                    variable_count[indexes[fact[0]]] = -1.0
                    equations.append(variable_count)
                    result_x.append(fact[1][0])
                    result_y.append(fact[1][1])

    print("made the equations")
    if (len(equations)) == 0:
        print("error")
        exit(1)

    key = "X"

    to_del = indexes[key]

    print("index of X:", to_del)
    equations_no_search = [
        [line[val] for val in range(len(line)) if val != to_del]
        for line in equations 
    ]
    matrix = np.array(equations_no_search, dtype=np.double).T
    print("made the numpy matrix")

    U, S, Vh = np.linalg.svd(matrix, full_matrices=True)

    mark = np.sum(np.abs(S) > 1e-9)

    assert mark == np.linalg.matrix_rank(matrix)

    N = Vh[mark:]

    rel_x: float | None = None
    rel_y: float | None = None

    #print("N:", N)
    print("Matrix shape:", matrix.shape)
    print("Rank:", mark)
    print("Nullspace shape:", N.shape)

    for vector in N:
        assert len(vector) == len(equations)
        alpha = 0
        x = 0
        y = 0
        for i in range(len(vector)):
            alpha += equations[i][to_del] * vector[i]
            x += result_x[i] * vector[i]
            y += result_y[i] * vector[i]
        if abs(alpha) > 1e-9:
            rel_x = round(x / alpha, 5)
            rel_y = round(y / alpha, 5)
            break
    if rel_x is None:
        print("no solution")
    else:
        print("solution for X:", (float(rel_x), float(rel_y)))

if __name__ == "__main__":
    main()
