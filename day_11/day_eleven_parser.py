import sys
from typing import Optional

Equation = tuple[int, int] # acc coefficient, offset
# acc = acc + -4 => [1, -4]
# acc = 1024 - acc => [-1, 1024]
# acc = acc + acc => [2, 0]

Condition = tuple[bool, int] # True => <, false => > | int being the trheashold


def parse():
    lines: list[tuple[Equation, Optional[Condition]]] = []

    f = open("inputs/day_11.txt", "r")
    data = f.read().splitlines()
    f.close()

    for i in data:
        i_split = i.split()
        assert len(i_split) == 5 or len(i_split) == 9, "invalid input"
        assert i_split[0] == "acc", "invalid input: doesn't start with acc ="
        assert i_split[1] == "=", "invalid input: doesn't start with acc ="

        new_eq: Equation
        new_cond: Optional[Condition] = None

        if (i_split[2] == "acc"):
            flag = 1 if i_split[3] == '+' else -1 if i_split[3] == '-' else 0
            if flag == 0:
                raise ValueError(f"invalid expression separator '{i_split[3]}'")
            new_eq = (1, flag * int(i_split[4]))
        else:
            flag = 1 if i_split[3] == '+' else -1 if i_split[3] == '-' else 0
            if flag == 0:
                raise ValueError(f"invalid expression separator '{i_split[3]}'")
            new_eq = (flag, int(i_split[2]))
        if (len(i_split) == 9):
            assert i_split[5] == 'if', "invalid condition"
            assert i_split[6] == 'acc', "condition doesn't include acc as its first element"
            assert i_split[7] == '<' or i_split[7] == '>'
            new_cond = (True if i_split[7] == '<' else False, int(i_split[8]))

        lines.append((new_eq, new_cond))
    return lines

def respect_cond(value: int, cond: Optional[Condition]) -> bool:
    if cond is None:
        return True
    if (cond[0]):
        return value < cond[1]
    return value > cond[1]

def evaluate(value: int, eq: Equation):
    return eq[0] * value + eq[1]

def solve(value: int) -> None:
    cval = value
    lines: list[tuple[Equation, Optional[Condition]]] = parse()

    for equation, condition in lines:
        if not respect_cond(value, condition):
            continue
        value = evaluate(value, equation)
    print(f"final value for {cval}: {value}")

def reverse_equation(lines: list[tuple[Equation, Optional[Condition]]], i: int, value: int) -> int:
    sum_ = 0

    if i < 0:
        return 1
    if not respect_cond(value, lines[i][1]):
        sum_ += reverse_equation(lines, i - 1, value)
    rev_val = (value - lines[i][0][1]) // lines[i][0][0]
    if respect_cond(rev_val, lines[i][1]):
        sum_ += reverse_equation(lines, i - 1, rev_val)
    return sum_

def solve_reverse(value: int) -> None:
    lines: list[tuple[Equation, Optional[Condition]]] = parse()
    nb_possible = reverse_equation(lines, len(lines) - 1, value)

    print(f"answer for {value}: {nb_possible}")


if __name__ == "__main__":
    solve(2026)
    solve_reverse(2026)


