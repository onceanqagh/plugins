
// ---------------- visualisations (port des fonctions JS, repère local 1024×190) ----------------
static const int VY=84,VHH=190;
static Wavetables* g_wt;
static float pv(int i){return P->get(i);}
static void vgrid(){fb->rect(0,VY,W,VHH,C_BLK);for(int i=0;i<=12;i++)fb->rect(i*W/12,VY,1,VHH,RGB(28,31,38));for(int i=0;i<=4;i++)fb->rect(0,VY+i*VHH/4,W,1,RGB(28,31,38));}
static void vlabel(const std::string& s,int x=12,int y=6){fb->text(1,x,VY+y,s.c_str(),C_DIM);}
static void waveAt(float pos,float* out256){float fp=pos*7;int i0=std::min(6,(int)fp);float fr=fp-i0;
  const float* a=g_wt->at(i0,0);const float* b=g_wt->at(i0+1,0);for(int i=0;i<256;i++){float x=a[i*8],y=b[i*8];out256[i]=x+(y-x)*fr;}}
static void vOsc(int o){vgrid();float pos;std::string lab;float w[256];
  const char* WN[8]={"Sine","Triangle","Saw","Square","Pulse 12%","Formant","Comb","Digital"};
  if(o==1){pos=pv(PP::kO1Wave)/100;}else if(o==2){pos=pv(PP::kO2Wave)/100;}else pos=(int)lroundf(pv(PP::kO3Wave))/7.f;
  waveAt(pos,w);float cy=VY+VHH*.5f;
  char buf[96];if(o<3){snprintf(buf,sizeof buf,"OSC %d  \xc2\xb7  wave %.2f / 8  \xc2\xb7  mutant : %s",o,pos*7+1,P->param(o==1?PP::kO1Mut:PP::kO2Mut).choices[(int)lroundf(pv(o==1?PP::kO1Mut:PP::kO2Mut))].c_str());}
  else snprintf(buf,sizeof buf,"OSC 3  \xc2\xb7  %s",WN[(int)lroundf(pv(PP::kO3Wave))]);
  std::vector<std::pair<float,float>> pts;for(int i=0;i<=512;i++)pts.push_back({i/512.f*W,cy-w[i%256]*VHH*.5f*.8f});
  fb->fillUnder(pts,VY+VHH,C_AC,40);fb->poly(pts,3,C_AC);vlabel(buf);}
static float fmag(int t,float fc,float res,float f){float s=f/fc,k=2*(1-.98f*res),d=sqrtf((1-s*s)*(1-s*s)+k*k*s*s);return t==0?1/d:t==1?s*s/d:s/d;}
static void vFilt(){vgrid();int t1=(int)lroundf(pv(PP::kF1Type)),t2=(int)lroundf(pv(PP::kF2Type));int ty1=t1==0||t1==1?0:t1==2?1:2;
  float c1=pv(PP::kF1Cut),r1=pv(PP::kF1Res)/100,c2=pv(PP::kF2Cut),r2=pv(PP::kF2Res)/100,bal=pv(PP::kBalance)/100;bool par=lroundf(pv(PP::kRoute))==1;
  std::vector<std::pair<float,float>> a,b,t;
  for(int i=0;i<=240;i++){float f=20*powf(900,i/240.f);float m1=fmag(ty1,c1,r1,f);if(t1==1)m1*=m1;float m2=fmag(t2,c2,r2,f);
    float tt=par?m1*(1-bal)+m2*bal:m1*m2;float x=i/240.f*W;
    auto Y=[&](float m){float d=20*log10f(m+1e-6f);return VY+VHH*(1-(clampf(d,-48,24)+48)/72);};
    a.push_back({x,Y(m1)});b.push_back({x,Y(m2)});t.push_back({x,Y(tt)});}
  fb->poly(a,2,RGB(138,147,163));fb->poly(b,2,C_AC2);fb->fillUnder(t,VY+VHH,C_AC,35);fb->poly(t,3,C_AC);
  vlabel("F1 gris \xc2\xb7 F2 vert \xc2\xb7 total orange   (20 Hz \xe2\x80\x94 18 kHz)");
  const char* fl[3]={"100","1k","10k"};float fv[3]={100,1000,10000};for(int i=0;i<3;i++)fb->text(0,(int)(logf(fv[i]/20)/logf(900)*W)+4,VY+VHH-22,fl[i],C_DIM);}
static void vEnv(){vgrid();
  auto draw=[&](float a,float d,float s,float r,int x0,int w,u32 col,const char* lab){float T=a+d+.4f+r;auto sc=[&](float t){return sqrtf(t/T);};
    std::vector<std::pair<float,float>> p;float base=VY+VHH-8,top=VY+30,sy=base-s*(base-top);
    p.push_back({(float)x0,base});p.push_back({x0+sc(a)*w,top});p.push_back({x0+sc(a+d)*w,sy});p.push_back({x0+sc(a+d+.4f)*w,sy});p.push_back({x0+sc(T)*w,base});
    fb->fillUnder(p,base,col,40);fb->poly(p,3,col);vlabel(lab,x0+6);};
  draw(pv(PP::kAmpA)/1000,pv(PP::kAmpD)/1000,pv(PP::kAmpS)/100,pv(PP::kAmpR)/1000,10,490,C_AC,"ENV 1 \xe2\x80\x94 AMP");
  draw(pv(PP::kModA)/1000,pv(PP::kModD)/1000,pv(PP::kModS)/100,pv(PP::kModR)/1000,524,490,C_AC2,"ENV 2 \xe2\x80\x94 MOD (filtre, matrice)");}
static void vLfo(){vgrid();for(int l=0;l<2;l++){int shape=(int)lroundf(pv(l?PP::kL2Shape:PP::kL1Shape));float rate=pv(l?PP::kL2Rate:PP::kL1Rate);
    int x0=10+l*514,w=490;std::vector<std::pair<float,float>> p;
    for(int j=0;j<=240;j++){float ph=fmodf(j/240.f*2,1);float y=shape==0?sinf(6.2831853f*ph):shape==1?4*fabsf(ph-.5f)-1:shape==2?2*ph-1:shape==3?(ph<.5f?1:-1):sinf(floorf(j/40.f)*12.9898f)*0.9f;
      p.push_back({x0+j/240.f*w,VY+VHH*.5f-y*VHH*.36f});}
    fb->poly(p,3,l?C_AC2:C_AC);char b[48];snprintf(b,sizeof b,"LFO %d  \xc2\xb7  %.2f Hz",l+1,rate);vlabel(b,x0+6);}}
static void vFx(){vgrid();float fb_=pv(PP::kDlyFb)/100,mix=pv(PP::kDlyMix)/100,rm=pv(PP::kRevMix)/100;
  vlabel("DELAY (\xc3\xa9chos)  \xc2\xb7  REVERB (queue)");
  for(int n=0;n<14;n++){float a=powf(fb_,(float)n)*(n?mix:1);int hh=(int)(a*(VHH-50));fb->rect(14+n*40,VY+VHH-8-hh,14,hh,C_AC);}
  std::vector<std::pair<float,float>> p;for(int i=0;i<=200;i++){float t=i/200.f;p.push_back({540+t*470,VY+VHH-8-powf(1-t,2.5f)*rm*(VHH-50)});}
  fb->fillUnder(p,VY+VHH-8,C_AC2,40);fb->poly(p,3,C_AC2);char b[24];snprintf(b,sizeof b,"%.1f s",pv(PP::kRevSize));fb->text(1,1000,VY+6,b,C_DIM,2);}
static const char* SRCL[kMxS]={"LFO 1","LFO 2","ENV 2","VELO","WHEEL","KEY"};
static const char* DSTL[kMxD]={"O1 WAV","O2 WAV","O1 PIT","O2 PIT","MUT 1","MUT 2","CUTOFF","RESO","F2 CUT","AMP","DRIVE"};
static void vMod(){vgrid();int act=0;for(int i=0;i<kMxS*kMxD;i++)if(fabsf(pv(PP::kMxBase+i))>.5f)act++;
  char b[96];snprintf(b,sizeof b,"MATRICE DE MODULATION  \xc2\xb7  6 sources \xc3\x97 11 destinations  \xc2\xb7  %d active%s",act,act>1?"s":"");vlabel(b);
  int f=g_focus;if(f<0||f>=kMxS*kMxD)f=0;float v=pv(PP::kMxBase+f);
  snprintf(b,sizeof b,"%s  \xe2\x86\x92  %s",SRCL[f/kMxD],DSTL[f%kMxD]);fb->text(3,24,VY+40,b,C_TX);
  snprintf(b,sizeof b,"%+d %%",(int)lroundf(v));fb->text(4,24,VY+84,b,v<-.5f?C_AC2:C_AC);
  int n=0;for(int i=0;i<kMxS*kMxD&&n<12;i++){float a=pv(PP::kMxBase+i);if(fabsf(a)<=.5f)continue;
    snprintf(b,sizeof b,"%s>%s %+d",SRCL[i/kMxD],DSTL[i%kMxD],(int)lroundf(a));fb->text(0,430+(n/6)*290,VY+34+(n%6)*25,b,a<0?C_AC2:C_AC);n++;}
  if(!act)fb->text(1,430,VY+90,"aucune modulation \xe2\x80\x94 X/Y ou stick pour r\xc3\xa9gler une case",C_DIM);}
static void chip(int x,int y,int w,int h,const char* s,bool on,u32 col=C_AC){fb->rframe(x,y,w,h,6,2,on?col:C_LN,on?col:C_PN);fb->text(1,x+w/2,y+h/2-8,s,on?RGB(0,0,0):C_DIM,1);}
static void vPre(){vgrid();
  for(int b=0;b<NBANK;b++){int x=12+b*200;chip(x,VY+10,190,32,BANKN[b],b==g_bank);if(b==g_curBank)fb->rect(x+10,VY+44,170,3,C_AC2);}
  std::string nm=slotUsed(g_bank,g_focus)?slotName(g_bank,g_focus):"\xe2\x80\x94 vide \xe2\x80\x94";
  fb->text(3,24,VY+62,(slotId(g_bank,g_focus)+"   "+nm).c_str(),C_AC);
  char b[96];snprintf(b,sizeof b,"%s : %s   \xc2\xb7   page %d/5   \xc2\xb7   400 slots utilisateur (USER 1-4)",g_auditioning?"pr\xc3\xa9\xc3\xa9""coute":"charg\xc3\xa9",g_curPre<0?"Random":(slotId(g_curBank,g_curPre)+" "+g_preName).c_str(),g_focus/20+1);
  fb->text(1,24,VY+104,b,C_DIM);
  fb->text(1,24,VY+132,"A charger \xc2\xb7 X pr\xc3\xa9\xc3\xa9couter (maintenir) \xc2\xb7 Y sauver dans le slot \xc2\xb7 fn+B effacer",C_DIM);
  fb->text(1,24,VY+156,"L2/R2 banque \xc2\xb7 Select/Start pr\xc3\xa9c\xc3\xa9dent/suivant \xc2\xb7 2 al\xc3\xa9atoire",C_DIM);}
static void vMidi(){vgrid();char b[128];int np=g_nports.load();
  snprintf(b,sizeof b,"MIDI IN  \xc2\xb7  ports ouverts : %d   \xc2\xb7   canal : %s%s",np,g_midiCh?"":"OMNI",g_midiCh?std::to_string(g_midiCh).c_str():"");fb->text(1,24,VY+12,b,C_DIM);
  fb->text(3,24,VY+44,("dernier : "+g_lastMsg).c_str(),C_AC2);
  if(g_mlearn>=0)fb->text(2,24,VY+96,"EN ATTENTE D'UN CC\xe2\x80\xa6 bouge un potard du contr\xc3\xb4leur",C_AC3);
  else fb->text(1,24,VY+100,np?"A sur un slot = apprendre le CC \xc2\xb7 X/Y = r\xc3\xa9glage cible (fn \xc2\xb1""8) \xc2\xb7 B = effacer":"Aucun p\xc3\xa9riph\xc3\xa9rique MIDI d\xc3\xa9tect\xc3\xa9 (USB-C OTG / adaptateur)",C_DIM);
  fb->text(1,24,VY+134,"Sur n'importe quelle page : fn + A sur un r\xc3\xa9glage = lui assigner un CC",C_DIM);
  fb->text(1,24,VY+158,"Notes, pitch bend, CC1 (mod), CC64 et program change sont aussi re\xc3\xa7us",C_DIM);}
static void vSetup(){vgrid();
  for(int i=0;i<B_COUNT;i++){int x=12+(i%10)*100,y=VY+10+(i/10)*44;chip(x,y,92,36,BKEY[i],g_lastPad.b[i],C_AC3);}
  if(g_sl>=0){std::string nm=g_sl<3?"":(g_sl-3<B_COUNT?BNAME[g_sl-3]:AXN[g_sl-3-B_COUNT]);fb->text(2,24,VY+110,("Appuie sur la touche physique pour : "+nm+"   (8 s)").c_str(),C_AC3);}
  else fb->text(1,24,VY+112,"Test : appuie sur les touches, la pastille s'allume. A sur une case = r\xc3\xa9""assigner (\xc3\xa9""change auto)",C_DIM);
  char b[128];snprintf(b,sizeof b,"stick G : %+.2f %+.2f    stick D : %+.2f %+.2f",g_lastPad.ax[0],g_lastPad.ax[1],g_lastPad.ax[2],g_lastPad.ax[3]);fb->text(1,24,VY+148,b,C_DIM);
  fb->text(1,24,VY+168,"Cases 1 et 2 : \xc3\xa9""changer d'un coup L1/L2 ou R1/R2 si tes \xc3\xa9""paules sont invers\xc3\xa9""es",C_DIM);}
