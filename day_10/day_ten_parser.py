from typing import Optional
import sys

def parse_region_into_slots(region: list[str]) -> list[list[str]]:
    i: int = 0
    cols: list[int] = []
    max_i: int = len(region[i])

    for line in region:
        assert len(line) == max_i, "each region don't have the same size"
        for char in line:
            assert char in "#.@S", "each lines must be composed of ., #, S or @"

    while i < max_i:
        if all([line[i] == "#" for line in region]):
            cols.append(i)
        i += 1

    assert len(cols) >= 2 and cols[0] == 0 and cols[-1] == (max_i - 1), "invalid input"

    zones: list[list[str]] = []
    for i in range(0, len(cols) - 1):
        first_a: int = cols[i]
        last_a: int = cols[i + 1] + 1
        zone = [line[first_a:last_a] for line in region]
        assert any(["S" in _line for _line in zone]) and any(["@" in _line for _line in zone]), "no S or no @ in labirinth"
        zones.append(zone)
    return zones

def parse() -> Optional[list[list[list[str]]]]:
    """
    parses input in input/day_10.txt into a list of regions, which themselves are a grid of characters
    """
    f = open("inputs/day_10.txt", "r")
    data = f.read().splitlines()
    f.close()

    regions: list[list[str]] = []

    i = 0
    while i < len(data):
        while i < len(data) and data[i] == "":
            i += 1
        if i >= len(data):
            break
        j = i + 1
        while j < len(data) and data[j] != "":
            j += 1
        region: list[str] = []
        while i < j:
            region.append(data[i])
            i += 1
        i += 1
        regions.append(region)
    if len(regions) == 0:
        print("error: no regions", file=sys.stderr)
        return None
    fulls : list[list[list[str]]] = []
    for region in regions:
        try:
            fulls.append(parse_region_into_slots(region))
        except AssertionError as e:
            print(f"Error: {e}")
            return None
    return fulls

if __name__ == "__main__":
    parse()
