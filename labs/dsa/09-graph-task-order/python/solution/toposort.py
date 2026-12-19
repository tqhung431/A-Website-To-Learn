"""Lab 5.1: Kahn's topological sort and a three-colour DFS. Reference solution."""

WHITE, GRAY, BLACK = 0, 1, 2  # not visited / on the current path / finished


def toposort(g):
    indeg = [0] * len(g)
    for _, b in g.edges:
        indeg[b] += 1
    order = [v for v in range(len(g)) if indeg[v] == 0]  # doubles as the FIFO queue
    head = 0
    while head < len(order):
        v = order[head]
        head += 1
        for w in g.out(v):
            indeg[w] -= 1
            if indeg[w] == 0:
                order.append(w)
    return order


def find_cycle(g):
    color = [WHITE] * len(g)
    parent = [0] * len(g)
    for s in range(len(g)):
        if color[s] != WHITE:
            continue
        color[s] = GRAY
        stack = [(s, 0)]  # (node, index of the next successor to look at)
        while stack:
            v, k = stack[-1]
            succ = g.out(v)
            if k == len(succ):
                color[v] = BLACK  # every path from v explored: no cycle through it
                stack.pop()
                continue
            stack[-1] = (v, k + 1)
            w = succ[k]
            if color[w] == GRAY:  # back edge v -> w: w ... v -> w is a cycle
                cycle = [v]
                while cycle[-1] != w:
                    cycle.append(parent[cycle[-1]])
                cycle.reverse()
                return cycle
            if color[w] == WHITE:
                parent[w] = v
                color[w] = GRAY
                stack.append((w, 0))
    return []
