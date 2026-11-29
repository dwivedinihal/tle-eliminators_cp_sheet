#include<bits/stdc++.h>
using namespace std;
using ll = long long;
void solve(){
    ll n,k,p;
    cin >> n >> k >> p;
    vector<ll> arr(n);
    for(int i = 0; i < n; i++) cin >> arr[i];

    // sort krdo, jisse ki least joy value, juice mae use ho ske, agar unn 'k' fruits ka sum p se kum hua toh
    sort(arr.begin(), arr.end());
    // 2. Build 1-based prefix sum array: pref[i] = sum of first i elements
    vector<ll> pref(n + 1, 0);
    for (int i = 0; i < n; i++) {
        pref[i + 1] = pref[i] + arr[i];
    }

    ll ans = 0;
    // 3. Jump in steps of k
    for (int i = 0; i < n; i += k) {
        if (i + k <= n) {
            // Sum of elements from index i to (i + k - 1) in O(1)
            ll group_sum = pref[i + k] - pref[i];
            ans += max(p, group_sum);
        } else {
            // Remaining elements from index i to (n - 1) in O(1)
            ans += pref[n] - pref[i];
        }
    }
    cout << ans << endl;

}
int main(){
    int t;
    cin >> t;

    while(t--){
        solve();
    }
    return 0;
}