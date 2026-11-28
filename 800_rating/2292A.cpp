#include<bits/stdc++.h>
using namespace std;
void solve(){
    int l, a, b;
    cin >> l >> a >> b;

    vector<int> aa,bb;
    aa.push_back(0);
    bb.push_back(0);
    int x = a % l;
    while(x != 0){
        aa.push_back(x);
        x = (x + a) % l;
    }
    int y = b % l;
    while(y != 0){
        bb.push_back(y);
        y = (y + b) % l;
    }

    int cnt = 0;
    set<int> st(aa.begin(), aa.end());
    for(int i = 0; i < bb.size(); i++){
        int xx = bb[i];
        if(st.find(xx) != st.end()) cnt++;
    }
    cout << cnt << endl;
}
int main(){
    int t;
    cin >> t;

    while(t--){
        solve();
    }

    return 0;
}