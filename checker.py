from ortools.sat.python import cp_model
import argparse
import sys

def parse_stdin():
    first = sys.stdin.readline().strip()
    if not first:
        raise ValueError("Empty input.")
    n, m = map(int, first.split())
    triplets = []
    for _ in range(m):
        line = sys.stdin.readline().strip()
        if not line:
            raise ValueError("Expected more triplet lines.")
        s, d, h = map(int, line.split())
        if not (1 <= s < d <= n):
            raise ValueError(f"Bad triplet (s,d)={s,d} for n={n}. Need 1<=s<d<=n.")
        if h < 1:
            raise ValueError("h must be >= 1.")
        triplets.append((s, d, h))
    return n, triplets

def solve_power_assignment_exact(n, triplets, time_limit_s=60.0, log=False, workers=8):
    model = cp_model.CpModel()
    nodes = list(range(1, n + 1))

    # x[i][r] = 1 iff node i chooses reach r
    x = {}
    for i in nodes:
        max_r = n - i
        x[i] = [model.NewBoolVar(f"x_{i}_{r}") for r in range(max_r + 1)]
        model.AddExactlyOne(x[i])

    # e[(i,j)] = 1 iff reach(i) >= (j-i)
    e = {}
    for i in nodes:
        max_r = n - i
        for j in range(i + 1, n + 1):
            dist = j - i
            e_ij = model.NewBoolVar(f"e_{i}_{j}")
            e[(i, j)] = e_ij
            elig = x[i][dist : max_r + 1]  # r >= dist

            # e_ij => some elig is true
            model.AddBoolOr(elig).OnlyEnforceIf(e_ij)
            # any elig true => e_ij
            for var in elig:
                model.AddImplication(var, e_ij)

    # Reachability per triplet via layers k=0..h
    for p, (s, d, h) in enumerate(triplets):
        reach = [{v: model.NewBoolVar(f"reach_p{p}_k{k}_v{v}") for v in nodes}
                 for k in range(h + 1)]

        # init
        for v in nodes:
            model.Add(reach[0][v] == (1 if v == s else 0))

        # propagate
        for k in range(h):
            for v in nodes:
                model.Add(reach[k + 1][v] >= reach[k][v])  # monotone <=k implies <=k+1

                aux_terms = []
                for u in range(1, v):  # u < v
                    aux = model.NewBoolVar(f"aux_p{p}_k{k}_u{u}_v{v}")
                    # aux = reach[k][u] AND e[u,v]
                    model.Add(aux <= reach[k][u])
                    model.Add(aux <= e[(u, v)])
                    model.Add(aux >= reach[k][u] + e[(u, v)] - 1)
                    aux_terms.append(aux)

                    # helpful redundant lower bound
                    model.Add(reach[k + 1][v] >= reach[k][u] + e[(u, v)] - 1)

                # upper bound
                if aux_terms:
                    model.Add(reach[k + 1][v] <= reach[k][v] + sum(aux_terms))
                else:
                    model.Add(reach[k + 1][v] <= reach[k][v])

        model.Add(reach[h][d] == 1)

    # Objective: sum r^2
    model.Minimize(sum((r * r) * x[i][r] for i in nodes for r in range(len(x[i]))))

    solver = cp_model.CpSolver()
    solver.parameters.max_time_in_seconds = float(time_limit_s)
    solver.parameters.log_search_progress = bool(log)
    solver.parameters.num_search_workers = int(workers)

    status = solver.Solve(model)

    if status not in (cp_model.OPTIMAL, cp_model.FEASIBLE):
        return None, None, None, status

    reach_dict = {}
    power_dict = {}
    for i in nodes:
        chosen_r = 0
        for r, var in enumerate(x[i]):
            if solver.Value(var) == 1:
                chosen_r = r
                break
        reach_dict[i] = chosen_r
        power_dict[i] = chosen_r * chosen_r

    return int(solver.ObjectiveValue()), power_dict, reach_dict, status

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--time_limit", type=float, default=60.0)
    ap.add_argument("--workers", type=int, default=8)
    ap.add_argument("--log", action="store_true")
    args = ap.parse_args()

    n, triplets = parse_stdin()

    obj, power, reach, status = solve_power_assignment_exact(
        n, triplets, time_limit_s=args.time_limit, log=args.log, workers=args.workers
    )

    if obj is None:
        print("No solution found (infeasible or timeout).")
        return

    tag = "OPTIMAL" if status == cp_model.OPTIMAL else "FEASIBLE (not proven optimal)"
    print(f"{obj}  [{tag}]")

    # Print only nonzero powers
    for i in range(1, n + 1):
        if reach[i] != 0:
            print(i, reach[i], power[i])

if __name__ == "__main__":
    main()

