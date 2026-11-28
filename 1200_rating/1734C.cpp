#include<bits/stdc++.h>
using namespace std;
void solve(){
    int n;
    cin >> n;
    string s;
    cin >> s;

    vector<bool> del(n+1, false);
    long long cost = 0;
    for(int k = 1; k <= n; k++){
        for(int j = k; j <= n; j += k){
            if(s[j-1] == '1') break;
            if(!del[j]){
                del[j] = true;
                cost += k;
            }
        }
    }
    cout << cost << endl;
}
int main(){
    int t;
    cin >> t;

    while(t--){
        solve();
    }

    return 0;
}