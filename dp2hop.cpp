#include <iostream>
#include <vector>
#include <algorithm>
#include <limits>

using namespace std;
using ll = long long;
static const ll INF = (1LL << 62);

static inline ll sq(ll x){ return x*x; }

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;

    // src[d] = s if triplet (s,d,2) exists
    vector<int> src(n+1, -1);
    vector<char> usedS(n+1, 0), usedD(n+1, 0);

    for(int t=0;t<m;t++){
        int s,d,h;
        cin >> s >> d >> h;
        if(h!=2){ cerr<<"Only h=2 supported in this DP.\n"; return 1; }
        if(!(1<=s && s<d && d<=n)){ cerr<<"Need 1<=s<d<=n.\n"; return 1; }
        if(usedS[s]){ cerr<<"Sources must be distinct.\n"; return 1; }
        if(usedD[d]){ cerr<<"Destinations must be distinct.\n"; return 1; }
        usedS[s]=1; usedD[d]=1;
        src[d]=s;
    }

    // dp[i][j][k], 1-indexed, sized (n+2)^3
    // Convention: dp[i][k][k] is the diagonal-optimum for interval [i..k].
    vector<vector<vector<ll>>> dp(n+2, vector<vector<ll>>(n+2, vector<ll>(n+2, INF)));

    // Empty-right convention: dp[k+1][k][k] = 0
    for(int k=1;k<=n;k++) dp[k+1][k][k]=0;

    // Base diagonals dp[i][i][i]=0 (no destination == source possible)
    for(int i=1;i<=n;i++) dp[i][i][i]=0;

    // Precompute D[i][j][k] = rightmost x<k with i<=src[x]<=j
    vector<vector<vector<int>>> D(n+2, vector<vector<int>>(n+2, vector<int>(n+2, -1)));
    for(int i=1;i<=n;i++){
        for(int j=i;j<=n;j++){
            int last=-1;
            for(int k=i+1;k<=n;k++){
                int x=k-1;
                if(src[x]!=-1 && i<=src[x] && src[x]<=j) last=x;
                D[i][j][k]=last;
            }
        }
    }

    auto Kterm = [&](int i,int j,int k)->ll{
        if(src[k]==-1) return 0;
        int s = src[k];
        if(!(i<=s && s<=j)) return 0;
        return min(sq((ll)(k-s)), sq((ll)(j-s)));
    };

    // Main DP:
    // outer over k increasing ensures dp[...][...][d] known for d<k
    for(int k=2;k<=n;k++){
        // process i decreasing so dp[j+1][k][k] is already computed when needed
        for(int i=k-1;i>=1;i--){

            // compute all forced states dp[i][j][k] for j in [i..k-1]
            for(int j=i;j<=k-1;j++){
                ll right = dp[j+1][k][k];          // Right(j,k)
                ll base = sq((ll)(k-j)) + right;

                int d = D[i][j][k];               // rightmost x<k with i<=src[x]<=j
                ll kt = Kterm(i,j,k);             // include unless you enforce src[k]>j invariant

                if(d==-1 || d<=j){
                    // independent left part up to j
                    dp[i][j][k] = base + dp[i][j][j] + kt;
                } else {
                    ll bestMid = INF;
                    int lo = max(i, src[d]);
                    int hi = min(j-1, d);
                    for(int l=lo; l<=hi; l++){
                        // dp[l+1][j][d] includes (d-j)^2, subtract it because j already reaches k hence reaches d
                        ll mid = dp[l+1][j][d] - sq((ll)(d-j));
                        ll cand = dp[i][l][d] + mid;
                        bestMid = min(bestMid, cand);
                    }
                    dp[i][j][k] = base + kt + bestMid;
                }
            }

            // diagonal optimum dp[i][k][k] = min_{j in [i..k-1]} dp[i][j][k]
            ll best = INF;
            for(int j=i;j<=k-1;j++){
                best = min(best, dp[i][j][k]);
            }
            // also allow doing nothing if there are no triplets fully inside [i..k]
            if(best==INF) best = 0;
            dp[i][k][k] = best;
        }
    }

    cout << dp[1][n][n] << "\n";
    return 0;
}
