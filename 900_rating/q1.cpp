#include <bits/stdc++.h>
using namespace std;

struct Request {
    int id = -1;
    int src = 1, dst = 1;
    int demand = 0, need = 0;
    int priority = 0;
    int deadline = 0;
    long long creation = 0;
    int state = 0; //0 discarded, 1 waiting, 2 active, 3 completed, 4 failed, 5 cancelled, 6 expired
    vector<int> route;
    int escort = -1;
    int dist = 0;
    int failCnt = 0;
    long long score = 0;
};

struct Event {
    long long time = 0;
    int type = 0; //1 weather,2 completion,3 reopen,4 cooldown,5 expiration
    int key = 0;
    long long seq = 0;
    int zone = 0;
    long long delta = 0;
    int reqId = -1;
    bool cancelled = false;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, Q;
    long long RiskLimit, Cooldown;
    if (!(cin >> N >> Q >> RiskLimit >> Cooldown)) return 0;

    vector<int> parent(N + 1, 0);
    vector<vector<int>> children(N + 1);
    parent[1] = 0;
    for (int i = 2; i <= N; i++) {
        cin >> parent[i];
        children[parent[i]].push_back(i);
    }
    vector<long long> capTot(N + 1), risk(N + 1), unitTot(N + 1);
    for (int i = 1; i <= N; i++) cin >> capTot[i];
    for (int i = 1; i <= N; i++) cin >> risk[i];
    for (int i = 1; i <= N; i++) cin >> unitTot[i];

    vector<int> depth(N + 1, 0);
    vector<vector<int>> subtree(N + 1);
    function<void(int)> dfs = [&](int u) {
        subtree[u].push_back(u);
        for (int v : children[u]) {
            depth[v] = depth[u] + 1;
            dfs(v);
            subtree[u].insert(subtree[u].end(), subtree[v].begin(), subtree[v].end());
        }
    };
    dfs(1);

    vector<long long> reservedCap(N + 1, 0), reservedUnit(N + 1, 0);
    vector<char> directBlocked(N + 1, 0), inCooldown(N + 1, 0);
    vector<long long> reopenSeq(N + 1, -1);

    auto isOpen = [&](int z) {
        int cur = z;
        while (cur != 0) {
            if (directBlocked[cur]) return false;
            cur = parent[cur];
        }
        return true;
    };

    auto getRoute = [&](int src, int dst) {
        vector<int> ancS;
        int cur = src;
        while (cur != 0) { ancS.push_back(cur); cur = parent[cur]; }
        unordered_set<int> setS(ancS.begin(), ancS.end());
        int lca = dst;
        while (setS.find(lca) == setS.end()) lca = parent[lca];
        vector<int> path;
        cur = src;
        while (cur != lca) { path.push_back(cur); cur = parent[cur]; }
        path.push_back(lca);
        vector<int> down;
        cur = dst;
        while (cur != lca) { down.push_back(cur); cur = parent[cur]; }
        reverse(down.begin(), down.end());
        for (int x : down) path.push_back(x);
        return path;
    };

    vector<Request> reqs; // index by id-1
    reqs.reserve(Q + 5);
    vector<Event> pending;
    long long seqCnt = 0;
    long long curTime = 0;
    long long totalScore = 0;
    int nextId = 1;

    auto releaseReq = [&](Request &r) {
        for (int z : r.route) reservedCap[z] -= r.demand;
        if (r.escort != -1) reservedUnit[r.escort] -= r.need;
    };

    for (int qi = 0; qi < Q; qi++) {
        char op;
        cin >> op;
        if (op == 'A') {
            int src, dst, demand, need, prio, deadline;
            cin >> src >> dst >> demand >> need >> prio >> deadline;
            Request r;
            r.id = nextId++;
            r.src = src; r.dst = dst; r.demand = demand; r.need = need;
            r.priority = prio; r.deadline = deadline;
            r.creation = curTime;
            if (deadline < curTime) {
                r.state = 0; // discarded
            } else {
                r.state = 1;
                Event e;
                e.time = (long long)deadline + 1;
                e.type = 5; e.key = r.id; e.seq = seqCnt++;
                e.reqId = r.id;
                pending.push_back(e);
            }
            reqs.push_back(r);
        }
        else if (op == 'D') {
            int bestIdx = -1;
            for (int i = 0; i < (int)reqs.size(); i++) {
                if (reqs[i].state != 1) continue;
                if (bestIdx == -1) { bestIdx = i; continue; }
                Request &a = reqs[i], &b = reqs[bestIdx];
                bool aBetter = false;
                if (a.priority != b.priority) aBetter = a.priority > b.priority;
                else if (a.deadline != b.deadline) aBetter = a.deadline < b.deadline;
                else if (a.creation != b.creation) aBetter = a.creation < b.creation;
                else aBetter = a.id < b.id;
                if (aBetter) bestIdx = i;
            }
            if (bestIdx == -1) continue;
            Request &r = reqs[bestIdx];
            vector<int> route = getRoute(r.src, r.dst);
            int dist = (int)route.size() - 1;
            bool ok = true;
            for (int z : route) if (!isOpen(z)) { ok = false; break; }
            long long sumRisk = 0;
            if (ok) {
                for (int z : route) sumRisk += risk[z];
                if (sumRisk > RiskLimit) ok = false;
            }
            if (ok && r.demand > 0) {
                long long mn = LLONG_MAX;
                for (int z : route) mn = min(mn, capTot[z] - reservedCap[z]);
                if (mn < r.demand) ok = false;
            }
            int escort = -1;
            if (ok) {
                int cur = r.src;
                while (cur != 0) {
                    if (!inCooldown[cur] && isOpen(cur)) {
                        long long avail = unitTot[cur] - reservedUnit[cur];
                        if (avail >= r.need) { escort = cur; break; }
                    }
                    cur = parent[cur];
                }
                if (escort == -1) ok = false;
            }
            if (ok) {
                r.state = 2;
                r.route = route;
                r.escort = escort;
                r.dist = dist;
                for (int z : route) reservedCap[z] += r.demand;
                reservedUnit[escort] += r.need;
                inCooldown[escort] = 1;
                Event ec; ec.time = curTime + Cooldown; ec.type = 4; ec.key = escort; ec.seq = seqCnt++; ec.zone = escort;
                pending.push_back(ec);
                long long dur = (long long)dist + 1;
                Event comp; comp.time = curTime + dur; comp.type = 2; comp.key = r.id; comp.seq = seqCnt++; comp.reqId = r.id;
                pending.push_back(comp);
                r.score = (long long)r.demand * (dist + 1) + (long long)r.need * (depth[r.src] - depth[escort]);
            } else {
                r.failCnt++;
                if (r.failCnt >= 3) {
                    r.state = 4; // FAILED
                } else {
                    if (r.priority > 0) r.priority--;
                }
            }
        }
        else if (op == 'T') {
            long long x; cin >> x;
            long long newTime = curTime + x;
            vector<Event> toProcess;
            vector<Event> remain;
            for (auto &e : pending) {
                if (e.time <= newTime) toProcess.push_back(e);
                else remain.push_back(e);
            }
            pending.swap(remain);
            sort(toProcess.begin(), toProcess.end(), [](const Event& a, const Event& b){
                if (a.time != b.time) return a.time < b.time;
                if (a.type != b.type) return a.type < b.type;
                if (a.key != b.key) return a.key < b.key;
                return a.seq < b.seq;
            });
            curTime = newTime;
            for (auto &e : toProcess) {
                if (e.cancelled) continue;
                if (e.type == 1) {
                    for (int z : subtree[e.zone]) risk[z] += e.delta;
                } else if (e.type == 2) {
                    int id = e.reqId;
                    if (id >= 1 && id <= (int)reqs.size()) {
                        Request &r = reqs[id - 1];
                        if (r.state == 2) {
                            releaseReq(r);
                            r.state = 3;
                            totalScore += r.score;
                        }
                    }
                } else if (e.type == 3) {
                    int z = e.zone;
                    if (directBlocked[z]) {
                        directBlocked[z] = 0;
                        reopenSeq[z] = -1;
                    }
                } else if (e.type == 4) {
                    inCooldown[e.zone] = 0;
                } else if (e.type == 5) {
                    int id = e.reqId;
                    if (id >= 1 && id <= (int)reqs.size()) {
                        Request &r = reqs[id - 1];
                        if (r.state == 1) r.state = 6;
                    }
                }
            }
        }
        else if (op == 'B') {
            int zone; long long dur; cin >> zone >> dur;
            if (!directBlocked[zone]) {
                directBlocked[zone] = 1;
                Event e; e.time = curTime + dur; e.type = 3; e.key = zone; e.seq = seqCnt++; e.zone = zone;
                pending.push_back(e);
                reopenSeq[zone] = e.seq;
            }
        }
        else if (op == 'R') {
            int zone; cin >> zone;
            if (directBlocked[zone]) {
                directBlocked[zone] = 0;
                long long s = reopenSeq[zone];
                for (auto &e : pending) if (e.seq == s) e.cancelled = true;
                reopenSeq[zone] = -1;
            }
        }
        else if (op == 'W') {
            int zone; long long dc, delay; cin >> zone >> dc >> delay;
            Event e; e.time = curTime + delay; e.type = 1; e.key = zone; e.seq = seqCnt++; e.zone = zone; e.delta = dc;
            pending.push_back(e);
        }
        else if (op == 'S') {
            int zone; long long ci, ui; cin >> zone >> ci >> ui;
            capTot[zone] += ci;
            unitTot[zone] += ui;
        }
        else if (op == 'C') {
            int id; cin >> id;
            if (id >= 1 && id <= (int)reqs.size()) {
                Request &r = reqs[id - 1];
                if (r.state == 1) r.state = 5;
                else if (r.state == 2) {
                    releaseReq(r);
                    r.state = 5;
                }
            }
        }
    }

    cout << totalScore;
    return 0;
}