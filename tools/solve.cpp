// はにわ戦争の完全解析。全局面を番号付けし、終局から逆算して勝ち負けを確定させる。メモリ約2GB、0対0は約3分
// g++ -O3 -march=native -fopenmp -o solve tools/solve.cpp
// ./solve 0 0 0 0 -1 1 book/lv6.bin 9 1   ← 0対0(先に1勝したほうが不利)を解き、Lv.99の手順を書き出す
// 引数: 0側の勝ち数 1側の勝ち数 ★(1なら0側が★持ち) 0側から見た価値(+1/0/-1): ★勝ち 勝ち 負け [保存先 K 選び方]
#include <bits/stdc++.h>
#include <omp.h>
using namespace std; typedef uint8_t u8; typedef uint64_t u64;
struct P{int z,o,s;}; // 大きさ,持ち主,★
vector<vector<P>> CS; int NC; int cap[7]; int R[7],MUL[7],NK; bool star;
int TOPO[32],TOPZ[32],TOPS[32],POP[32],PUSH[32][7]; // 種類: o*3+z, 6=★小(0側)
int typ(const P&p){return p.s?6:p.o*3+p.z;}
int NX[512*4][32]; u64 cntN[10][2048], OFF[9][2048][32];
u8 *val[2],*num[2]; u64 TOT; int pay[3];
const int LN[8]={7,56,448,73,146,292,273,84}; bool WIN[512];
struct Ctx{int st[9];int cs[10];u64 pre[10];int own[2];int hand[7];int at;};
static inline u64 rank_(const int*st,int i,int cs,u64 a){for(;i<9;i++){a+=OFF[i][cs][st[i]];cs=NX[cs][st[i]];}return a;}
template<class F> void dfs(int i,Ctx&c,F&f){ if(i==9){f(c);return;}
 for(int s=0;s<NC;s++){int n=NX[c.cs[i]][s];if(n<0)continue;c.st[i]=s;c.cs[i+1]=n;c.pre[i+1]=c.pre[i]+OFF[i][c.cs[i]][s];dfs(i+1,c,f);}}
void prep(Ctx&c){c.own[0]=c.own[1]=0;c.at=-1;for(int i=0;i<9;i++){int s=c.st[i];if(s){c.own[TOPO[s]]|=1<<i;if(TOPS[s])c.at=i;}}
 int k=c.cs[9];for(int t=0;t<7;t++){c.hand[t]=cap[t]-(k/MUL[t])%R[t];}}
template<class F> void all(F f){ // 並列に全局面
 vector<array<int,3>> J;for(int a=0;a<NC;a++)for(int b=0;b<NC;b++)for(int d=0;d<NC;d++)J.push_back({a,b,d});
 #pragma omp parallel for schedule(dynamic,1)
 for(size_t j=0;j<J.size();j++){Ctx c;c.cs[0]=0;c.pre[0]=0;bool ok=true;for(int i=0;i<3;i++){int s=J[j][i],n=NX[c.cs[i]][s];if(n<0){ok=false;break;}c.st[i]=s;c.cs[i+1]=n;c.pre[i+1]=c.pre[i]+OFF[i][c.cs[i]][s];}
  if(ok){auto g=[&](Ctx&x){f(x);};dfs(3,c,g);}}}
// 指した後の決着: 0側から見た価値*, 未決は9
static inline int term(int p,const int*own,int at){int w=WIN[own[1-p]]?1-p:WIN[own[p]]?p:-1;if(w<0)return 9;if(w==1)return pay[2];
 if(star&&at>=0)for(int l:LN)if((l>>at&1)&&(own[0]&l)==l)return pay[0];return pay[1];}
static inline bool can(int s,int t){return PUSH[s][t]>=0;}
// 手を列挙: g(種類,from(-1手持ち),to)
template<class G> inline void moves(const Ctx&c,int p,G g){
 for(int z=0;z<3;z++){int t=p*3+z;if(c.hand[t]>0)for(int i=0;i<9;i++)if(can(c.st[i],t))g(t,-1,i);}
 if(p==0&&star&&c.hand[6]>0)for(int i=0;i<9;i++)if(can(c.st[i],6))g(6,-1,i);
 for(int f=0;f<9;f++)if(c.own[p]>>f&1){int s=c.st[f],t=TOPS[s]?6:p*3+TOPZ[s];for(int i=0;i<9;i++)if(i!=f&&can(c.st[i],t))g(t,f,i);}}
static inline void after(const Ctx&c,int p,int t,int f,int to,int*own,int&at){own[0]=c.own[0];own[1]=c.own[1];at=c.at;
 if(f>=0){own[p]&=~(1<<f);int r=POP[c.st[f]];if(r){own[TOPO[r]]|=1<<f;if(TOPS[r])at=f;}}
 if(c.st[to])own[TOPO[c.st[to]]]&=~(1<<to);if(at==to)at=-1;own[p]|=1<<to;if(t==6)at=to;else if(f>=0&&at==f&&!(POP[c.st[f]]&&TOPS[POP[c.st[f]]]))at=-1;}
static inline u64 idx(const Ctx&c,int f,int nf,int to,int nt){int st[9];memcpy(st,c.st,sizeof st);int m=to;if(f>=0){st[f]=nf;m=min(m,f);}st[to]=nt;return rank_(st,m,c.cs[m],c.pre[m]);}
int main(int ac,char**av){int a=atoi(av[1]),b=atoi(av[2]);star=atoi(av[3]);for(int i=0;i<3;i++)pay[i]=atoi(av[4+i]);
 auto cc=[&](int w,int*c){c[0]=2;c[1]=w==1?1:2;c[2]=w==2?1:2;};cc(a,cap);cc(b,cap+3);cap[6]=star?1:0;if(star)cap[0]=1;
 for(int m=0;m<512;m++){WIN[m]=false;for(int l:LN)if((m&l)==l)WIN[m]=true;}
 for(int x=0;x<27;x++){vector<P>v;int y=x;for(int z=0;z<3;z++,y/=3)if(y%3)v.push_back({z,y%3-1,0});bool ok=true;for(size_t i=1;i<v.size();i++)if(v[i].o==v[i-1].o)ok=false;if(ok){CS.push_back(v);if(star&&v.size()&&v[0].z==0&&v[0].o==0){v[0].s=1;CS.push_back(v);}}}
 NC=CS.size();auto find=[&](vector<P>v){for(int i=0;i<NC;i++){if(CS[i].size()!=v.size())continue;bool e=true;for(size_t j=0;j<v.size();j++)if(typ(CS[i][j])!=typ(v[j]))e=false;if(e)return i;}return -1;};
 for(int s=0;s<NC;s++){auto v=CS[s];TOPO[s]=TOPZ[s]=TOPS[s]=POP[s]=0;if(v.size()){TOPO[s]=v.back().o;TOPZ[s]=v.back().z;TOPS[s]=v.back().s;auto w=v;w.pop_back();POP[s]=find(w);}
  for(int t=0;t<7;t++){P p=t==6?P{0,0,1}:P{t%3,t/3,0};PUSH[s][t]=-1;if(t==6&&!star)continue;if(v.empty()||(v.back().o!=p.o&&v.back().z<p.z)){auto w=v;w.push_back(p);PUSH[s][t]=find(w);}}}
 NK=1;for(int t=0;t<7;t++){R[t]=cap[t]+1;MUL[t]=NK;NK*=R[t];}
 for(int k=0;k<NK;k++)for(int s=0;s<NC;s++){int q[7];for(int t=0;t<7;t++)q[t]=k/MUL[t]%R[t];for(auto&p:CS[s])q[typ(p)]++;int n=0;for(int t=0;t<7;t++){if(q[t]>cap[t]){n=-1;break;}n+=q[t]*MUL[t];}NX[k][s]=n;}
 for(int k=0;k<NK;k++)cntN[9][k]=1;for(int i=8;i>=0;i--)for(int k=0;k<NK;k++){u64 x=0;for(int s=0;s<NC;s++){OFF[i][k][s]=x;if(NX[k][s]>=0)x+=cntN[i+1][NX[k][s]];}cntN[i][k]=x;}
 TOT=cntN[0][0];for(int t=0;t<2;t++){val[t]=(u8*)calloc(TOT,1);num[t]=(u8*)calloc(TOT,1);}
 u64 valid=0;
 all([&](Ctx&c){prep(c);u64 id=c.pre[9];if(WIN[c.own[0]]||WIN[c.own[1]]){val[0][id]=val[1][id]=255;return;}
  for(int p=0;p<2;p++){int n=0,tot=0;bool w=false;int sg=p?-1:1;moves(c,p,[&](int t,int f,int to){tot++;int ow[2],at;after(c,p,t,f,to,ow,at);int r=term(p,ow,at);if(r==9)n++;else if(r*sg>0)w=true;else if(r==0)n+=100;});
   if(w)val[p][id]=1;else if(tot&&n==0)val[p][id]=129;else num[p][id]=tot?min(n,200):200;}});
 // 0の価値の決着や手なしは「負けにならない」ので、数を大きくして負け判定に入らないようにしてある
 int k=1,last=0;for(;k<126;k++){u64 fr=0;
  atomic<u64> F{0};
  all([&](Ctx&c){u64 id=c.pre[9];bool pr=false;for(int t=0;t<2;t++){u8 v=val[t][id];if(v!=k&&v!=128+k)continue;if(!pr){prep(c);pr=true;}F++;
    int p=1-t;bool lose=v>=128; // 手番tの負け→直前の手番pの勝ち
    for(int to=0;to<9;to++)if(c.own[p]>>to&1){int s=c.st[to],ty=TOPS[s]?6:p*3+TOPZ[s],r=POP[s];
     auto hit=[&](u64 q){u8&x=val[p][q];if(__atomic_load_n(&x,__ATOMIC_RELAXED))return;if(lose)__atomic_store_n(&x,(u8)(k+1),__ATOMIC_RELAXED);
       else if(__atomic_sub_fetch(&num[p][q],1,__ATOMIC_RELAXED)==0){u8 z=0;__atomic_compare_exchange_n(&x,&z,(u8)(129+k),false,__ATOMIC_RELAXED,__ATOMIC_RELAXED);}};
     hit(idx(c,-1,0,to,r));for(int f=0;f<9;f++)if(f!=to&&can(c.st[f],ty))hit(idx(c,f,PUSH[c.st[f]][ty],to,r));}}});
  fr=F;if(!fr){break;}last=k;}
 u64 W[2]={0,0},Ls[2]={0,0},Dr[2]={0,0};for(int t=0;t<2;t++)for(u64 i=0;i<TOT;i++){u8 v=val[t][i];if(v==255)continue;valid++;if(!v)Dr[t]++;else if(v<128)W[t]++;else Ls[t]++;}
 auto say=[&](int t){u8 v=val[t][0];return v==0?string("D"):v<128?"W"+to_string(v):"L"+to_string(v-128);};
 printf("%d-%d star=%d pay=%d,%d,%d 局面=%llu 最長=%d手  0側先手:%s  1側先手:%s  (手番側から W勝 L負 D引分)  D局面=%llu\n",a,b,(int)star,pay[0],pay[1],pay[2],(unsigned long long)valid,last,say(0).c_str(),say(1).c_str(),(unsigned long long)(Dr[0]+Dr[1]));
 if(ac>8){ // 手番0側をCPUとして、相手の全応手で到達しうる局面と最善手を書き出す。勝ちまでK手以内は対局中の探索に任せる
  int K=atoi(av[8]),MODE=ac>9?atoi(av[9]):0;int SY[8][9];{auto rot=[](int i){return i%3*3+2-i/3;};auto fl=[](int i){return i/3*3+2-i%3;};int g=0;for(int f=0;f<2;f++){int a[9];for(int i=0;i<9;i++)a[i]=f?fl(i):i;for(int r=0;r<4;r++){for(int i=0;i<9;i++)SY[g][i]=a[i];g++;for(int i=0;i<9;i++)a[i]=rot(a[i]);}}}
  auto fill=[&](Ctx&c){c.cs[0]=0;c.pre[0]=0;for(int i=0;i<9;i++){c.cs[i+1]=NX[c.cs[i]][c.st[i]];c.pre[i+1]=c.pre[i]+OFF[i][c.cs[i]][c.st[i]];}prep(c);};
  auto canon=[&](const Ctx&c){Ctx b;u64 m=~0ull;for(int g=0;g<8;g++){Ctx d;for(int i=0;i<9;i++)d.st[i]=c.st[SY[g][i]];u64 r=rank_(d.st,0,0,0);if(r<m){m=r;b=d;}}fill(b);return b;};
  auto play=[&](const Ctx&c,int t,int f,int to){Ctx d=c;if(f>=0)d.st[f]=POP[c.st[f]];d.st[to]=PUSH[c.st[to]][t];fill(d);return d;};
  unordered_map<u64,u8> book;vector<Ctx> Q;unordered_set<u64> seen;u64 easy=0,bad=0,dn=0,cap_=20000000;int mxd=0;
  auto add=[&](const Ctx&c){Ctx d=canon(c);u64 id=d.pre[9];u8 v=val[0][id];if(v>=128){bad++;return;}if(v&&v<=K){easy++;return;}if(seen.insert(id).second){Q.push_back(d);if(!v)dn++;else mxd=max(mxd,(int)v);}};
  auto human=[&](const Ctx&c){moves(c,1,[&](int t,int f,int to){int ow[2],at;after(c,1,t,f,to,ow,at);int r=term(1,ow,at);if(r==9)add(play(c,t,f,to));else if(r<0)bad++;});};
  Ctx e;memset(e.st,0,sizeof e.st);fill(e);add(e);human(e);
  while(Q.size()&&seen.size()<cap_){Ctx c=Q.back();Q.pop_back();u8 v=val[0][c.pre[9]];double bs=-1e18;int bt=-1,bf=0,bo=0;
   moves(c,0,[&](int t,int f,int to){int ow[2],at;after(c,0,t,f,to,ow,at);int r=term(0,ow,at);if(r!=9){if(r==0&&!v){double sc=-5;if(sc>bs){bs=sc;bt=t;bf=f;bo=to;}}return;}
     Ctx d=play(c,t,f,to);u8 w=val[1][d.pre[9]];double sc;
     if(v){if(w<128)return;sc=-(w-128)*1000;}else{if(w)return;sc=0;}
     int n=0,good=0,neu=0;moves(d,1,[&](int t2,int f2,int o2){n++;int o[2],a2;after(d,1,t2,f2,o2,o,a2);int q=term(1,o,a2);if(q!=9){if(q>0)good++;return;}u8 x=val[0][idx(d,f2,f2>=0?POP[d.st[f2]]:0,o2,PUSH[d.st[o2]][t2])];if(x&&x<128)good++;else if(!x)neu++;});
     sc+=MODE?-neu:(n?(double)good/n*100:0);if(sc>bs){bs=sc;bt=t;bf=f;bo=to;}});
   if(bt<0){bad++;continue;}
   u8 code=bf<0?(bt==6?3:bt)*9+bo:36+bf*9+bo;book[c.pre[9]]=code;
   {int ow[2],at;after(c,0,bt,bf,bo,ow,at);if(term(0,ow,at)==9)human(play(c,bt,bf,bo));}}
  printf("  book=%zu (引分局面=%llu) 残り=%zu K以内=%llu 失敗=%llu 最長勝ち=%d\n",book.size(),(unsigned long long)dn,Q.size(),(unsigned long long)easy,(unsigned long long)bad,mxd);
  vector<pair<u64,u8>> B(book.begin(),book.end());sort(B.begin(),B.end());FILE*f=fopen(av[7],"wb");u64 pr=0;for(auto&x:B){u64 d=x.first-pr;pr=x.first;while(d>127){fputc(d&127|128,f);d>>=7;}fputc(d,f);fputc(x.second,f);}fclose(f);}
}
