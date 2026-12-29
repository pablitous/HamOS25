// Chip de mentira: entiende las órdenes, se queja de las que no valen y simula emisoras.
#include "../src/radio/chip_radio.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
#include <map>
struct Fake:ChipBus,AudioTap{uint32_t t=1;bool rst=true,up=false,fm=false,patching=false,ssb=false,dead=false;int patchN=0;std::vector<uint8_t> resp{0x80};uint32_t busy=0,stc=0;std::map<int,int>p;int freq=0,side=0,gpo=0;int64_t lo_[3]={0,0,0};int bad=0,tunes=0;bool rds=false,agc=false;int rg=0;std::vector<uint8_t> patch;
 Fake(){for(int i=0;i<100;i++)for(int j=0;j<8;j++)patch.push_back(j?i:0x15+(i>0));}
 void err(const char*s){bad++;printf("  MAL: %s\n",s);}
 double rf(){double f=fm?freq*1e4:freq*1e3+(ssb?-(int16_t)p[0x100]:0);if(gpo&4)f+=lo_[0]/100.*(1);return f;}
 int rssi(){double f=rf();double a[]={7100e3,95.9e6,121.5e6,145.8e6,10e6};for(double x:a)if(fabs(f-x)<(fm?60e3:3e3))return 50;return 8+(freq%7);}
 bool write(uint8_t ad,const uint8_t*d,int n)override{if(dead)return false;if(ad!=0x63||rst)err("escritura con reset o direccion mala");if(t<busy)err("orden sin permiso");resp={0x80};if(t>=stc&&stc)resp[0]|=1;
  if(d[0]==1){if(lo_[1]!=3276800)err("sin reloj");fm=!(d[1]&15);if(d[1]&0x10)err("cristal");patching=d[1]&0x20;if(patching)patchN=0,ssb=false;else if(patchN*8!=(int)patch.size())ssb=false;else ssb=!fm;if(!patching&&!ssb)patchN=0;up=true;p.clear();busy=t+20;return true;}
  if(!up){err("orden apagado");return true;}
  if(patching){if((d[0]==0x15||d[0]==0x16)&&n==8){patchN++;return true;}err("no es parche");return true;}
  switch(d[0]){case 0x11:up=false;patchN=0;ssb=false;break;case 0x10:resp={0x80,32,'1','0',0,0,'6','0','A'};break;case 0x12:if(n!=6)err("prop");p[d[2]<<8|d[3]]=d[4]<<8|d[5];if((d[2]==0x01)&&!ssb)err("prop SSB sin parche");if((d[2]==0x11||d[2]==0x13||d[2]==0x15||d[2]==0x18)!=fm&&d[2]!=0x40&&d[2]!=1)err("prop de otro modo");break;
  case 0x20:if(!fm||n!=5)err("tune fm");freq=d[2]<<8|d[3];if(freq<6400||freq>10800)err("fm fuera");stc=t+40;tunes++;break;
  case 0x40:if(fm||n!=6)err("tune am");freq=d[2]<<8|d[3];side=d[1]>>6;if(freq<149||freq>30000)err("am fuera");if(ssb!=(side!=0))err("banda lateral");stc=t+40;tunes++;break;
  case 0x14:break;case 0x22:case 0x42:if((d[0]==0x22)!=fm)err("status");resp={0x80,1,d[0],0,(uint8_t)rssi(),20,0,5};if(d[1]&1)stc=0;break;
  case 0x23:case 0x43:if((d[0]==0x23)!=fm)err("rsq");resp={0x80,0,0,0x80,(uint8_t)rssi(),20,0,0};break;
  case 0x24:{resp.assign(13,0);resp[0]=0x80;if(rds){const char*ps="NACIONAL",*rt="Hola desde la radio de prueba\r  ";int k=rg++%13;uint16_t b1=0,b2=0,b3=0;if(k<4){b1=10<<5|k;b3=ps[k*2]<<8|ps[k*2+1];}else if(k<12){int i=k-4;b1=2<<12|10<<5|i;b2=rt[i*4]<<8|rt[i*4+1];b3=rt[i*4+2]<<8|rt[i*4+3];}else{b1=4<<12;b2=1;b3=(21&15)<<12|37<<6;}resp[2]=1;resp[3]=1;resp[6]=b1>>8;resp[7]=b1;resp[8]=b2>>8;resp[9]=b2;resp[10]=b3>>8;resp[11]=b3;}break;}
  case 0x28:case 0x48:if((d[0]==0x28)!=fm)err("agc");agc=!(d[1]&1);break;case 0x80:break;case 0x81:gpo=d[1];break;default:err("orden desconocida");}
  return true;}
 bool read(uint8_t,uint8_t*d,int n)override{if(dead)return false;for(int i=0;i<n;i++)d[i]=i<(int)resp.size()?resp[i]:0;if(t<busy)d[0]=0;return true;}
 void reset(bool a)override{rst=a;if(a){up=false;ssb=false;patchN=0;gpo=0;}}void lo(int o,int64_t c)override{lo_[o]=c;}void lna(bool)override{}void wait(int ms)override{t+=ms;}uint32_t now()override{return t;}
 const uint8_t*ssbPatch(int&n)override{n=patch.size();return patch.data();}
 void spectrum(uint8_t*,int,int)override{}void wave(int8_t*,int)override{}int decoder(int16_t*,int)override{return 0;}};
int main(){Fake f;ChipRadio r(f,f);int bad=0;auto run=[&](int ms){uint32_t e=f.t+ms;while(f.t<e){r.work();f.t+=2;}};auto ok=[&](bool c,const char*s){printf("%s %s\n",c?"ok ":"MAL",s);bad+=!c;};
 RadioStatus s;auto at=[&](int32_t hz,Mode m){uint32_t t=f.t;r.tune(hz,m,defaultFilter(m));run(1);uint32_t d=f.t-t;run(300);r.status(s);printf("   %s %.3f MHz: %u ms, chip %.1f kHz, LO %.3f MHz, recibe %.4f MHz, rssi %d, gpo %d\n",MODE_NAMES[m],hz/1e6,d,s.chipHz/1e3,s.loHz/1e6,f.rf()/1e6,s.rssi,f.gpo);return f.rf();};
 r.volume(40);r.config(RxConfig());
 ok(fabs(at(95900000,FM)-95.9e6)<1,"FM directa");ok(s.ok&&s.part==32,"version");ok(f.p[0x4000]==40&&f.p[0x4001]==0,"volumen");f.rds=true;run(3000);r.status(s);ok(!strcmp(s.ps,"NACIONAL"),"RDS nombre");ok(!strcmp(s.rt,"Hola desde la radio de prueba"),"RDS texto");ok(s.rdsTime&&s.hour==21&&s.minute==37,"RDS hora");f.rds=false;
 ok(fabs(at(10000000,AM)-10e6)<1&&s.rssi==50,"AM");ok(s.ps[0]==0,"RDS limpio");
 ok(fabs(at(7100500,LSB)-7100500)<1&&f.side==1,"LSB");int n=f.tunes;for(int i=0;i<20;i++){r.tune(7100500+i*50,LSB,3);run(4);}ok(f.tunes==n&&fabs(f.rf()-7101450)<1,"SSB fina sin resintonizar");
 ok(fabs(at(14074000,USB)-14074e3)<1&&f.side==2,"USB");ok(fabs(at(14060000,CW)-14059300)<1,"CW con tono");ok(fabs(at(6070000,SYNC_U)-6070e3)<1&&!(f.p[0x101]>>15),"SYNC");
 ok(fabs(at(121500000,AM)-121.5e6)<1&&f.gpo==6&&s.rssi==50,"aerea");ok(fabs(at(145800000,FM)-145.791e6)<1&&f.gpo==6&&!f.fm&&(f.p[0x3102]&15)==0,"2M NFM: AM, shifted, 6 kHz filter");r.tune(145800000,FM,4);run(300);r.status(s);ok(fabs(f.rf()-145.8e6)<1&&f.gpo==4&&f.fm&&f.p[0x1102]==4&&s.rssi==50,"2M wide FM when a filter is chosen");at(137100000,FM);ok(f.fm&&fabs(f.rf()-137.1e6)<1,"satellites in wide FM");at(156800000,FM);ok(!f.fm&&fabs(f.rf()-156.791e6)<1,"marine NFM");r.sweepAsk(156300000,0);run(150);{uint8_t l;ok(r.sweepReady(0,l)&&fabs(f.rf()-156.3e6)<1&&!f.fm,"NFM sweep is centered");}run(800);ok(fabs(f.rf()-156.791e6)<1,"shifted again after the sweep");for(int32_t u:{400000000,435000000,446006250,470000000}){at(u,FM);ok(!f.fm&&f.gpo==6&&f.lo_[0]<16000000000LL&&fabs(f.freq*1e3+f.lo_[0]*.03-(u-9000))<5,"UHF NFM on the third harmonic");}ok(fabs(at(50110000,USB)-50.11e6)<1,"6M USB");ok(fabs(at(95900000,FM)-95.9e6)<1&&f.gpo==0,"vuelve a FM");
 at(7000000,LSB);uint8_t l,mx=0;int where=0,pts=0;uint32_t t0=f.t;for(int k=7000;k<=7200;k+=5){r.sweepAsk(k*1000,0);for(int i=0;i<200&&!r.sweepReady(0,l);i++){r.work();f.t+=2;}pts++;if(l>mx)mx=l,where=k;}printf("   barrido %d puntos, %u ms por punto\n",pts,(f.t-t0)/pts);ok(where==7100,"barrido encuentra la emisora");ok(f.p[0x4001]==3,"barrido en silencio");run(800);ok(f.p[0x4001]==0&&fabs(f.rf()-7e6)<1,"vuelve del barrido");
 {uint8_t q=0;auto wait=[&]{for(int i=0;i<400;i++){r.work();f.t+=2;if(r.sweepReady(0,q))return true;}return false;};
 r.tune(7000000,LSB,3);r.sweepAsk(7100000,0);ok(wait()&&q>150,"barrido pedido junto con la sintonia, como el boton Barrer");r.sweepAsk(7050000,0);ok(wait(),"y sigue con el punto siguiente");
 r.sweepAsk(7100000,0);r.tune(7020000,LSB,3);ok(!wait()&&fabs(f.rf()-7.02e6)<1,"un punto pedido antes de sintonizar se descarta");}
 r.squelch(30);run(300);ok(f.p[0x4001]==3,"squelch cierra");at(7100000,LSB);ok(f.p[0x4001]==0,"squelch abre");r.mute(true);run(200);ok(f.p[0x4001]==3&&!f.agc,"mute, con el AGC quieto");r.tune(95900000,FM,0);run(300);ok(!f.agc,"sigue quieto al cambiar de modo");r.tune(7100000,LSB,3);r.mute(false);run(300);ok(f.p[0x4001]==0&&f.agc,"vuelve el AGC al salir de mute");
 r.volume(0);run(200);ok(f.p[0x4001]==3&&!f.agc,"volumen 0, con el AGC quieto");r.volume(40);run(200);ok(f.p[0x4001]==0&&f.agc,"vuelve el AGC al subir el volumen");RxConfig fixed;fixed.agc=false;r.config(fixed);r.mute(true);run(200);r.mute(false);run(200);ok(!f.agc,"el AGC apagado sigue apagado");r.config(RxConfig());
 f.dead=true;run(3000);r.status(s);ok(!s.ok,"chip desconectado, sin colgarse");f.dead=false;f.resp={0x80};run(5000);r.status(s);ok(s.ok&&fabs(f.rf()-7.1e6)<1,"se recupera solo");
 ok(!f.bad,"ninguna orden invalida");return bad;}
