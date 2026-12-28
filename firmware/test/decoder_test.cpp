#include "../src/dsp/decoder.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
struct S:TextSink{std::string s;void put(char c)override{s+=c;}};
static std::vector<int16_t> a;double ph=0;
void tone(double f,double sec,double amp,double noise){int n=sec*8000;for(int i=0;i<n;i++){ph+=2*M_PI*f/8000;double g=(rand()/(double)RAND_MAX+rand()/(double)RAND_MAX-1)*noise;a.push_back(amp*sin(ph)+g);}}
const char*M[]={"A.-","B-...","C-.-.","D-..","E.","F..-.","G--.","H....","I..","J.---","K-.-","L.-..","M--","N-.","O---","P.--.","Q--.-","R.-.","S...","T-","U..-","V...-","W.--","X-..-","Y-.--","Z--..","0-----","1.----","2..---","3...--","4....-","5.....","6-....","7--...","8---..","9----.","/-..-.","?..--.."};
void cw(const char*t,double wpm,double f,double amp,double nz){double d=1.2/wpm;for(;*t;t++){if(*t==' '){tone(f,d*4,0,nz);continue;}for(auto m:M)if(*m==*t)for(const char*p=m+1;*p;p++){tone(f,*p=='.'?d:3*d,amp,nz);tone(f,d,0,nz);}tone(f,2*d,0,nz);}tone(f,1,0,nz);}
static const char L[33]="\0E\nA SIU\rDRJNFCKTZLWHYPQOBG\0MXV",F[33]="\0003\n- \a87\r$4',!:(5\")2#6019?&\0./;";
void rb(int c,bool inv,double nz){auto t=[&](bool mk,double k){tone((mk!=inv)?2125:2295,k/45.45,6000,nz);};t(0,1);for(int i=0;i<5;i++)t(c>>i&1,1);t(1,1.5);}
int main(){int bad=0;
 for(double wpm:{12.,18.,25.,35.})for(double f:{500.,700.,860.}){a.clear();srand(3);CwDecoder d;d.reset();S s;const char*t="VVV CQ CQ DE LU1ABC LU1ABC PSE K 599 73";cw(t,wpm,f,5000,3000);for(size_t i=0;i<a.size();i+=100)d.feed(&a[i],std::min<size_t>(100,a.size()-i),s);bool ok=s.s.find("DE LU1ABC LU1ABC PSE K 599 73")!=std::string::npos;bad+=!ok;printf("%s %g %g wpm=%d tono=%d [%s]\n",ok?"ok":"MAL",wpm,f,d.wpm(),d.pitch(),s.s.c_str());}
 for(int inv=0;inv<2;inv++){a.clear();RttyDecoder d;d.inverted=inv;d.reset();S s;tone(inv?2295:2125,.5,6000,4000);std::string t="CQ CQ DE LU1ABC 599 K";bool fg=0;for(char c:t){const char*q=c==' '?0:(const char*)memchr(L+1,c,31);int code;if(c==' ')code=4;else if(q){if(fg){rb(31,inv,4000);fg=0;}code=q-L;}else{if(!fg){rb(27,inv,4000);fg=1;}code=(const char*)memchr(F+1,c,31)-F;}rb(code,inv,4000);if(c==' ')fg=0;}tone(2125,.2,6000,4000);for(size_t i=0;i<a.size();i+=100)d.feed(&a[i],std::min<size_t>(100,a.size()-i),s);bool ok=s.s.find(t)!=std::string::npos;bad+=!ok;printf("%s rtty [%s]\n",ok?"ok":"MAL",s.s.c_str());}
 return bad;}
