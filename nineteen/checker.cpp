// Rigorous upper bound for the score of an open unit square, over all tilts in (0,45] degrees and all positions.
//
//   checker <case file> <threads> [first step]
//
// Score of a square = weight of the points it contains - penalties of the classes it belongs to. The case file is
// written by prove.py and explained in PROOF.md. Weights are whole numbers held in doubles; every partial sum is below
// 2^53, so sums are exact. Turned coordinates are 64-bit integers, because every sampled tilt has a rational tangent of
// half the tilt. Floating point is used only for tilt distances, and those are rounded outward.
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <omp.h>
using namespace std;typedef long long ll;typedef __int128 LL;
struct ST{int n;vector<double>m,a;void init(int k){n=1;while(n<k)n*=2;m.assign(2*n,0);a.assign(2*n,0);}
 // iterative range add with lazy-free max
 void add(int l,int r,double w){if(l>=r)return;int L=l+n,R=r+n,l0=L,r0=R-1;for(;L<R;L>>=1,R>>=1){if(L&1){m[L]+=w;a[L]+=w;L++;}if(R&1){--R;m[R]+=w;a[R]+=w;}}up(l0);up(r0);}
 void up(int i){for(i>>=1;i;i>>=1)m[i]=max(m[2*i],m[2*i+1])+a[i];}
 double top()const{return m[1];}};
int m2,K,nb,gn,gu;vector<ll>ep,eq;struct Cls{double w;vector<char>M;};vector<Cls>B;vector<int>X,Y;vector<double>Wt;double cap;
struct Rc{ll a,b,c,d;double w;};

// Atoms are grouped in runs (all atoms on one grid line): along a run both turned coordinates are monotone, so sorted lists come from merging.
struct Run{int b,e;bool dec;};static vector<Run>runs; // atoms b..e-1; dec: v decreases along the run
struct PT{int n;vector<double>s,p;void init(int k){n=1;while(n<k)n*=2;s.assign(2*n,0);p.assign(2*n,0);} // prefix sums with their maximum
 inline void add(int i,double w){int j=i+n;s[j]+=w;p[j]=s[j];for(j>>=1;j;j>>=1){int l=2*j,r=l+1;s[j]=s[l]+s[r];double z=s[l]+p[r];p[j]=p[l]>z?p[l]:z;}}};
struct KV{ll k;int id;};
static void mergeruns(vector<KV>&A,vector<int>&cut,vector<KV>&T){T.resize(A.size());while(cut.size()>2){vector<int>c2;c2.push_back(0);size_t i=0;for(;i+2<cut.size();i+=2){merge(A.begin()+cut[i],A.begin()+cut[i+1],A.begin()+cut[i+1],A.begin()+cut[i+2],T.begin()+cut[i],[](const KV&x,const KV&y){return x.k<y.k;});c2.push_back(cut[i+2]);}
  if(i+1<cut.size()){copy(A.begin()+cut[i],A.begin()+cut[i+1],T.begin()+cut[i]);c2.push_back(cut[i+1]);}A.swap(T);cut.swap(c2);}}
static double sweep(ll p,ll q,double extra,double rho,int bin){
 ll c=q*q-p*p,s=2*p*q,n=q*q+p*p,D=n*m2;ll E=(ll)ceil(extra*(double)D*(1+1e-12))+(extra>0?2:0);ll D2=D+E;
 ll r=(ll)ceil(rho*(double)D*(1+1e-12))+2,lo=-r-D2/2-1;
 static thread_local vector<Rc>R;static thread_local vector<KV>UE,VE,T;vector<int>cu(1,0),cv(1,0);R.clear();UE.clear();VE.clear();
 // events: id = 2*rect + (0 enter/low, 1 leave/high)
 for(auto&g:runs){int r0=R.size();for(int i=g.b;i<g.e;i++){ll u=c*X[i]+s*Y[i],v=-s*X[i]+c*Y[i];if(u<=lo||v<=lo)continue;R.push_back({max(u-D2,lo),u,max(v-D2,lo),v,Wt[i]});}
  int r1=R.size();if(r1==r0)continue;for(int i=r0;i<r1;i++)UE.push_back({R[i].a,2*i});cu.push_back(UE.size());for(int i=r0;i<r1;i++)UE.push_back({R[i].b,2*i+1});cu.push_back(UE.size());
  if(!g.dec){for(int i=r0;i<r1;i++)VE.push_back({R[i].c,2*i});cv.push_back(VE.size());for(int i=r0;i<r1;i++)VE.push_back({R[i].d,2*i+1});cv.push_back(VE.size());}
  else{for(int i=r1-1;i>=r0;i--)VE.push_back({R[i].c,2*i});cv.push_back(VE.size());for(int i=r1-1;i>=r0;i--)VE.push_back({R[i].d,2*i+1});cv.push_back(VE.size());}}
 auto pos=[&](int j,ll sh){return (ll)((LL)D*(2*j-gn)/(2*gu))-D2/2+sh;};int rb=R.size();
 for(auto&b:B)if(b.w!=0){const char*M=&b.M[(size_t)bin*gn*gn];
  for(int a=0;a<gn;a++)for(int e=0;e<2;e++){if(e&&a+1>=gn)break;
   ll x0=e?pos(a+1,-r-1):pos(a,r+1),x1=e?pos(a+1,r+1):pos(a+1,-r-1);if(x1<=lo||x0>=x1)continue;x0=max(x0,lo);
   int j=0;while(j<gn){auto in=[&](int t){return M[a*gn+t]&&(!e||M[(a+1)*gn+t]);};if(!in(j)){j++;continue;}int k=j;while(k<gn&&in(k))k++;ll y0=pos(j,r+1),y1=pos(k,-r-1);y0=max(y0,lo);if(y0<y1)R.push_back({x0,x1,y0,y1,b.w});j=k;}}}
 if((int)R.size()>rb){size_t z=UE.size();for(int i=rb;i<(int)R.size();i++){UE.push_back({R[i].a,2*i});UE.push_back({R[i].b,2*i+1});VE.push_back({R[i].c,2*i});VE.push_back({R[i].d,2*i+1});}
  auto L=[](const KV&x,const KV&y){return x.k<y.k;};sort(UE.begin()+z,UE.end(),L);sort(VE.begin()+z,VE.end(),L);cu.push_back(UE.size());cv.push_back(VE.size());}
 mergeruns(UE,cu,T);mergeruns(VE,cv,T);
 static thread_local vector<int>rk;rk.resize(2*R.size());int k=0;for(size_t i=0;i<VE.size();i++){if(i&&VE[i].k!=VE[i-1].k)k++;rk[VE[i].id]=k;}
 static thread_local PT Tr;Tr.init(k+2);double best=0;
 for(size_t i=0;i<UE.size();){ll u=UE[i].k;while(i<UE.size()&&UE[i].k==u){int id=UE[i].id,re=id>>1;double w=(id&1)?-R[re].w:R[re].w;int l=rk[2*re],h=rk[2*re+1];if(l<h){Tr.add(l,w);Tr.add(h,-w);}i++;}if(i<UE.size())best=max(best,Tr.p[1]);}
 return best;}
static void makeruns(){ // reorder atoms into runs: vertical lines first (x fixed), leftovers by horizontal lines
 int N=X.size();vector<int>cx(2*K+3,0),cy(2*K+3,0);for(int i=0;i<N;i++){cx[X[i]+K]++;cy[Y[i]+K]++;}
 vector<int>o(N);for(int i=0;i<N;i++)o[i]=i;auto vert=[&](int i){return cx[X[i]+K]>=cy[Y[i]+K];};
 sort(o.begin(),o.end(),[&](int a,int b){bool va=vert(a),vb=vert(b);if(va!=vb)return va>vb;if(va)return X[a]!=X[b]?X[a]<X[b]:Y[a]<Y[b];return Y[a]!=Y[b]?Y[a]<Y[b]:X[a]<X[b];});
 vector<int>x2(N),y2(N);vector<double>w2(N);vector<char>ve(N);for(int i=0;i<N;i++){x2[i]=X[o[i]];y2[i]=Y[o[i]];w2[i]=Wt[o[i]];ve[i]=vert(o[i]);}X=x2;Y=y2;Wt=w2;
 for(int i=0;i<N;){int j=i;while(j<N&&ve[j]==ve[i]&&(ve[i]?X[j]==X[i]:Y[j]==Y[i]))j++;runs.push_back({i,j,!ve[i]});i=j;}}
static void rat(double t,ll&p,ll&q){q=1<<19;p=llround(t*q);}
long nsw=0;double worst=0;bool fail=false;double ft=0,fv=0;
// t = tan(theta/2). |theta-theta'| <= 2|t-t'|
static void rec(double t1,double t2,int bin,int depth,double need){ // enlargement test on [t1,t2]
 if(fail)return;double tc=(t1+t2)/2;ll p,q;rat(tc,p,q);double t0=(double)p/q,dl=2*max(t2-t0,t0-t1)*(1+1e-12)+1e-15; // angle distance bound
 double v=sweep(p,q,dl,3.6*dl,bin);
 #pragma omp critical
 {nsw++;if(v<=cap)worst=max(worst,v);}
 if(v<=cap)return;
 if(t2-t1<1e-7){
  #pragma omp critical
  {fail=true;ft=tc;fv=v;}return;}
 rec(t1,tc,bin,depth+1,need);rec(tc,t2,bin,depth+1,need);}
int main(int c,char**a){FILE*f=fopen(a[1],"r");int th=atoi(a[2]);double eta=c>3?atof(a[3]):4e-4;int m,N,nB;
 if(fscanf(f,"%d %d",&m,&K)!=2)return 2;m2=2*m;if(fscanf(f,"%d",&nb)!=1)return 2;ep.resize(nb+1);eq.resize(nb+1);for(int i=0;i<=nb;i++)if(fscanf(f,"%lld %lld",&ep[i],&eq[i])!=2)return 2;
 if(fscanf(f,"%d %d %d",&gu,&gn,&nB)!=3)return 2;B.resize(nB);for(auto&b:B){if(fscanf(f,"%lf",&b.w)!=1)return 2;b.M.resize((size_t)nb*gn*gn);for(int t=0;t<nb;t++)for(int i=0;i<gn;i++){static char buf[4096];if(fscanf(f,"%s",buf)!=1)return 2;for(int j=0;j<gn;j++)b.M[((size_t)t*gn+i)*gn+j]=buf[j]=='1';}}
 if(fscanf(f,"%d",&N)!=1)return 2;X.resize(N);Y.resize(N);Wt.resize(N);for(int i=0;i<N;i++){int x,y;if(fscanf(f,"%d %d %lf",&x,&y,&Wt[i])!=3)return 2;X[i]=2*x-K;Y[i]=2*y-K;}
 if(fscanf(f,"%lf",&cap)!=1)return 2;
 makeruns();
 // exact intervals for small tilts: lower end, upper end (doubles, outward), sample p q
 int nx;if(fscanf(f,"%d",&nx)!=1)return 2;struct Ex{double lo,hi;ll p,q;};vector<Ex>ex(nx);for(auto&e:ex)if(fscanf(f,"%lf %lf %lld %lld",&e.lo,&e.hi,&e.p,&e.q)!=4)return 2;
 auto binof=[&](double t){int b=0;while(b+1<nb&&t>=(double)ep[b+1]/eq[b+1])b++;return b;};omp_set_num_threads(th);double T0=omp_get_wtime();
 double mxE=0;
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<nx;i++){if(fail)continue;double ts=(double)ex[i].p/ex[i].q;double dl=2*max(ex[i].hi-ts,ts-ex[i].lo)*(1+1e-12)+1e-15;double v=sweep(ex[i].p,ex[i].q,0,3.6*dl,binof(ts));
  #pragma omp critical
  {nsw++;mxE=max(mxE,v);if(v>cap&&!fail){fail=true;ft=ts;fv=v;}}}
 printf("small tilts: %d exact ranges, heaviest %.0f = %.6f cap, t %.0f s\n",nx,mxE,mxE/cap,omp_get_wtime()-T0);fflush(stdout);
 if(fail){printf("FAIL exact at tan(t/2)=%.9g value/cap %.6f\n",ft,fv/cap);return 1;}fail=false;
 double t0=nx?ex.back().hi:0;struct Iv{double a,b;int bin;};vector<Iv>iv;for(int b=0;b<nb;b++){double lo=max(t0,(double)ep[b]/eq[b]),hi=(double)ep[b+1]/eq[b+1];double x=lo;while(x<hi-1e-15){double y=min(hi,x+min(5e-4,max(eta*x,1e-9)));if(hi-y<.3*(y-x))y=hi;iv.push_back({x,y,b});x=y;}}
 #pragma omp parallel for schedule(dynamic,1)
 for(int i=0;i<(int)iv.size();i++)rec(iv[i].a,iv[i].b,iv[i].bin,0,0);
 if(fail){printf("FAIL near tilt %.6f deg value/cap %.6f after %ld sweeps, t %.0f s\n",2*atan(ft)*180/M_PI,fv/cap,nsw,omp_get_wtime()-T0);return 1;}
 printf("VERIFIED: every open unit square catches at most %.0f. sweeps %ld, t %.0f s\n",cap,nsw,omp_get_wtime()-T0);return 0;}
