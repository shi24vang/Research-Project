#include <iostream>
#include <vector>
#include <algorithm>
#include <cstdint>

using namespace std;
using ll = long long;

struct Triplet { int s, d, h; };

static inline void normalize_path(vector<int>& path) {
    // remove consecutive duplicates
    vector<int> tmp;
    tmp.reserve(path.size());
    for (int v : path) {
        if (tmp.empty() || tmp.back() != v) tmp.push_back(v);
    }
    path.swap(tmp);

    // ensure strictly increasing (defensive)
    tmp.clear();
    for (int v : path) {
        if (tmp.empty() || v > tmp.back()) tmp.push_back(v);
    }
    path.swap(tmp);
}

static bool hop_feasible(const vector<vector<int>>& paths, const vector<Triplet>& trips) {
    for (int i = 0; i < (int)trips.size(); i++) {
        const auto& path = paths[i];
        if (path.empty()) return false;
        if (path.front() != trips[i].s) return false;
        if (path.back()  != trips[i].d) return false;
        int hops = (int)path.size() - 1;
        if (hops > trips[i].h) return false;
    }
    return true;
}

static ll compute_cost_and_radii(int n,
                                const vector<Triplet>& trips,
                                const vector<vector<int>>& paths,
                                vector<ll>& r_out) {
    vector<ll> r(n + 1, 0); // 1..n

    for (int i = 0; i < (int)trips.size(); i++) {
        const auto& path = paths[i];
        for (int k = 0; k + 1 < (int)path.size(); k++) {
            int u = path[k], v = path[k + 1];
            ll dist = (ll)(v - u); // coords are 1..n
            if (dist > r[u]) r[u] = dist;
        }
    }

    ll cost = 0;
    for (int u = 1; u <= n; u++) cost += r[u] * r[u];
    r_out.swap(r);
    return cost;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    vector<Triplet> trips(m);
    vector<char> isSource(n + 1, 0), isDest(n + 1, 0);

    for (int i = 0; i < m; i++) {
        int s, d, h;
        cin >> s >> d >> h;
        if (!(1 <= s && s < d && d <= n)) {
            cerr << "Error: need 1 <= s < d <= n.\n";
            return 1;
        }
        if (!(h == 1 || h == 2)) {
            cerr << "Error: this greedy implements only h in {1,2}.\n";
            return 1;
        }
        trips[i] = {s, d, h};
        isSource[s] = 1;
        isDest[d] = 1;
    }

    // ---- Step 1: init paths (your rule) ----
    vector<vector<int>> paths(m);
    for (int i = 0; i < m; i++) {
        int s = trips[i].s, d = trips[i].d, h = trips[i].h;

        if (h == 1 || d == s + 1) {
            paths[i] = {s, d};
        } else {
            int mid = (s + d) / 2; // floor
            if (mid <= s) mid = s + 1;
            if (mid >= d) mid = d - 1;
            paths[i] = {s, mid, d};
        }
        normalize_path(paths[i]);
    }

    if (!hop_feasible(paths, trips)) {
        cerr << "Error: initialization infeasible.\n";
        return 1;
    }

    vector<ll> r;
    ll curCost = compute_cost_and_radii(n, trips, paths, r);

    // ---- Step 2: SHIFT moves ----
    const int MAX_ITERS = 20000;

    for (int iter = 0; iter < MAX_ITERS; iter++) {
        ll bestCost = curCost;
        int bestV = -1, bestY = -1;
        vector<vector<int>> bestPaths;

        for (int v = 1; v <= n; v++) {
            if (isSource[v]) continue; // only non-sources can be moved

            bool appears_interior_somewhere = false;

            // Compute allowed y interval as intersection of [pred, succ] for ALL interior occurrences of v.
            int L = 1, R = n;

            for (int i = 0; i < m; i++) {
                const auto& path = paths[i];
                for (int k = 0; k < (int)path.size(); k++) {
                    if (path[k] != v) continue;

                    // Only interior occurrences constrain (endpoints are fixed, cannot be changed)
                    if (k == 0 || k == (int)path.size() - 1) continue;

                    appears_interior_somewhere = true;
                    int pred = path[k - 1];
                    int succ = path[k + 1];
                    L = max(L, pred);
                    R = min(R, succ);
                }
            }

            if (!appears_interior_somewhere) continue;
            if (L > R) continue;

            // Destination-node rule: if v is a destination for any triplet, only allow y >= v
            int yStart = L;
            if (isDest[v]) yStart = max(yStart, v);

            for (int y = yStart; y <= R; y++) {
                if (y == v) continue;

                vector<vector<int>> cand = paths;
                int touched = 0;
                bool bad = false;

                // Apply v -> y for interior occurrences only (endpoints remain fixed)
                for (int i = 0; i < m; i++) {
                    auto& path = cand[i];
                    bool changed_this_path = false;

                    for (int k = 1; k + 1 < (int)path.size(); k++) {
                        if (path[k] == v) {
                            // pred<=y<=succ constraint was enforced via intersection [L,R]
                            path[k] = y;
                            changed_this_path = true;
                        }
                    }

                    if (changed_this_path) {
                        normalize_path(path);
                        if (path.empty() || path.front() != trips[i].s || path.back() != trips[i].d) {
                            bad = true; break;
                        }
                        if ((int)path.size() - 1 > trips[i].h) {
                            bad = true; break;
                        }
                        touched++;
                    }
                }

                if (bad || touched == 0) continue;
                if (!hop_feasible(cand, trips)) continue;

                vector<ll> rCand;
                ll candCost = compute_cost_and_radii(n, trips, cand, rCand);

                if (candCost < bestCost) {
                    bestCost = candCost;
                    bestV = v;
                    bestY = y;
                    bestPaths.swap(cand);
                }
            }
        }

        if (bestV == -1) break; // no strict improvement
        paths.swap(bestPaths);
        curCost = bestCost;
    }

    // Final output: cost + nonzero powers
    vector<ll> rFinal;
    ll finalCost = compute_cost_and_radii(n, trips, paths, rFinal);

    cout << finalCost << "\n";
    for (int u = 1; u <= n; u++) {
        if (rFinal[u] == 0) continue;
        cout << u << " " << rFinal[u] << " " << (rFinal[u] * rFinal[u]) << "\n";
    }

    return 0;
}
