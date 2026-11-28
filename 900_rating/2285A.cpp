#include<bits/stdc++.h>
using namespace std;

void solve(){
    int n;
    cin >> n;

    if(n < 4){
        cout << -1 << endl;
        return;
    }
    else{
        cout << "4 3 2 1 ";
        for(int i = 5; i <= n; i++) cout << i << " ";
        cout << endl;
    }


}
int main(){
    int t;
    cin >> t;

    while(t--){
        solve();
    }

    return 0;
}