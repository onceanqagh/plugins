
// ---------------- dessin de l'interface ----------------

static std::string valText(int pi){
  const mpc::Param& p=P->param(pi);float v=P->get(pi);char b[48];
  if(p.kind==mpc::Param::Kind::Choice){int i=clampi((int)lroundf(v),0,(int)p.choices.size()-1);return p.choices[i];}
  if(p.unit=="Hz"){if(v>=1000)snprintf(b,sizeof b,"%.2f kHz",v/1000);else if(v<100&&p.decimals>0)snprintf(b,sizeof b,"%.*f Hz",p.decimals,v);else snprintf(b,sizeof b,"%.0f Hz",v);return b;}
  if(p.unit=="ms"){if(v>=1000)snprintf(b,sizeof b,"%.2f s",v/1000);else snprintf(b,sizeof b,"%.0f ms",v);return b;}
  const char* sg=(p.min<0&&v>0)?"+":"";
  if(p.unit.empty())snprintf(b,sizeof b,"%s%.*f",sg,p.decimals,v);
  else if(p.unit=="%"||p.unit=="ct"||p.unit=="st"||p.unit=="x")snprintf(b,sizeof b,"%s%.*f%s",sg,p.decimals,v,p.unit=="x"?"\xc3\x97":p.unit.c_str());
  else snprintf(b,sizeof b,"%s%.*f %s",sg,p.decimals,v,p.unit.c_str());
  return b;}
static void drawTop(){
  fb->rect(0,0,W,46,RGB(18,19,23));fb->rect(0,45,W,1,C_LN);
  fb->text(2,12,6,"ULTRASYMPL",C_AC);fb->text(0,14,29,"ONCEANQUAGH",C_DIM);
  fb->rframe(176,5,218,36,8,1,C_LN,C_BLK);fb->text(0,285,6,("PRESET  "+(g_curPre<0?std::string("RND"):slotId(g_curBank,g_curPre))).c_str(),C_DIM,1);fb->text(2,285,18,g_preName.c_str(),C_TX,1);
  fb->rrect(404,8,86,30,8,g_play?C_AC3:C_AC2);fb->text(1,447,13,g_play?"PLAY":"EDIT",RGB(0,0,0),1);
  char b[16];snprintf(b,sizeof b,"OCT %+d",g_oct);fb->text(1,502,14,b,C_TX);
  fb->text(0,584,6,"BEND",C_DIM);fb->rframe(584,20,56,10,4,1,C_LN,C_BLK);
  int bw=(int)(fabsf(g_bend)*27);fb->rect(g_bend>=0?612:612-bw,22,bw,6,C_AC2);
  fb->text(0,652,6,"MOD",C_DIM);fb->rframe(652,20,56,10,4,1,C_LN,C_BLK);fb->rect(654,22,(int)(g_mw*52),6,g_mwLatch>=0?C_AC:C_AC2);
  // scope
  fb->rrect(884,7,128,32,6,C_BLK);unsigned sp=g_sp.load();float pk=0;
  int s0=0;for(int i=1;i<512;i++){float a=g_scope[(sp-1024+i-1)&2047],c=g_scope[(sp-1024+i)&2047];if(a<0&&c>=0){s0=i;break;}}
  std::vector<std::pair<float,float>> p;for(int i=0;i<128;i++){float v=g_scope[(sp-1024+s0+i*2)&2047];pk=std::max(pk,fabsf(v));p.push_back({884.f+i,23-clampf(v*14,-15,15)});}
  fb->poly(p,1.5f,C_AC2);
  // niveau
  fb->rect(812,10,10,26,C_BLK);int lv=(int)(clampf(pk,0,1)*26);fb->rect(812,36-lv,10,lv,pk>.9f?RGB(255,80,60):C_AC2);
}
static void drawTabs(){fb->rect(0,46,W,38,RGB(18,19,23));fb->rect(0,83,W,1,C_LN);
  fb->rect(0,46,46,37,RGB(10,11,13));fb->text(0,23,56,"L1 \xe2\x97\x80",C_DIM,1);
  fb->rect(W-46,46,46,37,RGB(10,11,13));fb->text(0,W-23,56,"\xe2\x96\xb6 R1",C_DIM,1);
  int n=(int)g_pages.size(),tw=(W-92)/n;
  for(int i=0;i<n;i++){int x=46+i*tw;bool on=i==g_page;if(on)fb->rect(x,46,tw,37,C_AC);fb->rect(x+tw-1,46,1,37,C_LN);
    fb->text(0,x+tw/2,56,g_pages[i].name,on?RGB(0,0,0):C_DIM,1);}}
static void drawCard(int x,int y,int w,int h,bool focus,bool small,const std::string& label,const std::string& val,bool isEnum,bool act,bool actOn,bool rnd,float barA,float barB,bool bip){
  u32 border=focus?C_AC:C_LN,fill=focus?RGB(32,35,42):C_PN;
  if(act&&actOn){border=C_AC;fill=C_AC;}
  fb->rframe(x,y,w,h,small?8:10,2,border,fill);
  if(focus)fb->frame(x-1,y-1,w+2,h+2,1,RGB(120,60,20));
  if(act){fb->text(3,x+w/2,y+h/2-14,val.c_str(),actOn?RGB(0,0,0):(rnd?C_AC3:C_TX),1);return;}
  if(small){fb->text(0,x+12,y+h/2-9,label.c_str(),C_DIM);fb->text(2,x+w-12,y+h/2-14,val.c_str(),isEnum?C_AC2:C_TX,2);
    if(!isEnum){fb->rrect(x+10,y+h-8,w-20,4,2,C_BLK);float lo=std::min(barA,barB),hi=std::max(barA,barB);fb->rect(x+10+(int)(lo*(w-20)),y+h-8,std::max(1,(int)((hi-lo)*(w-20))),4,C_AC);}return;}
  fb->text(0,x+12,y+h/2-(isEnum?30:36),label.c_str(),C_DIM);
  fb->text(3,x+12,y+h/2-(isEnum?12:18),val.c_str(),isEnum?C_AC2:C_TX);
  if(!isEnum){fb->rrect(x+12,y+h-18,w-24,8,4,C_BLK);float lo=std::min(barA,barB),hi=std::max(barA,barB);
    fb->rect(x+12+(int)(lo*(w-24)),y+h-18,std::max(2,(int)((hi-lo)*(w-24))),8,bip&&barB<barA?C_AC3:C_AC);if(bip)fb->rect(x+12+(w-24)/2,y+h-18,1,8,RGB(90,90,90));}
}
static void drawPreGrid(){const int X0=10,Y0=282,GW=1004,GH=418,G=8;int cw=(GW-3*G)/4,ch=(GH-4*G)/5;int p0=(g_focus/20)*20;
  for(int k=0;k<20;k++){int i=p0+k;if(i>=BSZ)break;int x=X0+(k%4)*(cw+G),y=Y0+(k/4)*(ch+G);bool foc=i==g_focus&&!g_play,cur=g_bank==g_curBank&&i==g_curPre,used=slotUsed(g_bank,i);
    u32 border=foc?C_AC:C_LN,fill=foc?RGB(32,35,42):C_PN;if(cur){border=C_AC;fill=C_AC;}
    fb->rframe(x,y,cw,ch,10,2,border,fill);if(foc)fb->frame(x-1,y-1,cw+2,ch+2,1,RGB(120,60,20));
    fb->text(0,x+12,y+8,slotId(g_bank,i).c_str(),cur?RGB(0,0,0):C_DIM);
    std::string nm=used?slotName(g_bank,i):"\xe2\x80\x94 vide \xe2\x80\x94";fb->text(2,x+cw/2,y+ch/2-2,nm.c_str(),cur?RGB(0,0,0):(used?C_TX:C_DIM),1);}}
static void drawMidiGrid(){const int X0=10,Y0=282,GW=1004,GH=418,G=8;int cw=(GW-3*G)/4,ch=(GH-4*G)/5;
  for(int i=0;i<20;i++){int x=X0+(i%4)*(cw+G),y=Y0+(i/4)*(ch+G);bool foc=i==g_focus&&!g_play;std::string lab,val;bool en=true;
    if(i==0){lab="CANAL MIDI";val=g_midiCh?std::to_string(g_midiCh):"OMNI";}
    else if(i==1){lab="DERNIER";val=g_lastMsg.size()>14?g_lastMsg.substr(0,14):g_lastMsg;}
    else if(i==2){lab="R\xc3\x89GLAGES";val="CC D\xc3\x89""FAUT";}
    else if(i==3){lab="PORTS MIDI";val=std::to_string(g_nports.load());}
    else{int s=i-4;lab=g_mlearn==s?"CC \xe2\x80\xa6":(g_cc[s].cc<0?"CC \xe2\x80\x94":"CC "+std::to_string(g_cc[s].cc));val=upper(P->param(g_cc[s].param).name);if(g_mlearn==s)lab="CC ? (attente)";}
    u32 border=foc?C_AC:C_LN,fill=foc?RGB(32,35,42):C_PN;if(i>=4&&g_mlearn==i-4){border=C_AC3;}
    drawCard(x,y,cw,ch,foc,true,lab,val,en,false,false,false,0,0,false);if(i>=4&&g_mlearn==i-4)fb->frame(x,y,cw,ch,3,C_AC3);}}
static void drawSetupGrid(){const int X0=10,Y0=282,GW=1004,GH=418,G=8,rows=7;int cw=(GW-3*G)/4,ch=(GH-(rows-1)*G)/rows;
  static const char* AL[4]={"STICK G  X","STICK G  Y","STICK D  X","STICK D  Y"};
  for(int i=0;i<SETUP_N;i++){int x=X0+(i%4)*(cw+G),y=Y0+(i/4)*(ch+G);bool foc=i==g_focus&&!g_play;std::string lab,val;
    if(i==0){lab="\xc3\x89CHANGER";val="L1 \xe2\x87\x84 L2";}else if(i==1){lab="\xc3\x89CHANGER";val="R1 \xe2\x87\x84 R2";}else if(i==2){lab="TOUT";val="R\xc3\x89""APPRENDRE";}
    else if(i<3+B_COUNT){lab=BKEY[i-3];val=bindText(g_bind[i-3]);}else{lab=AL[i-3-B_COUNT];val=axText(g_ax[i-3-B_COUNT]);}
    if(g_sl==i)val="\xe2\x80\xa6 appuie";
    drawCard(x,y,cw,ch,foc,true,lab,val,true,false,false,false,0,0,false);if(g_sl==i)fb->frame(x,y,cw,ch,3,C_AC3);}}
static void drawNameEdit(){fb->rectA(0,0,W,H,RGB(0,0,0),190);int bx=132,by=230,bw=760,bh=300;fb->rframe(bx,by,bw,bh,16,3,C_AC,C_PN);
  fb->text(3,W/2,by+24,("SAUVER  "+slotId(g_nmBank,g_nmIdx)).c_str(),C_AC,1);
  int cw=40,x0=bx+(bw-cw*(NAMEL-1))/2;
  for(int i=0;i<NAMEL-1;i++){int x=x0+i*cw,y=by+100;bool cur=i==g_nmCur;fb->rframe(x+2,y,cw-4,56,6,2,cur?C_AC:C_LN,cur?RGB(40,30,24):C_BLK);
    if(i<g_nmLen&&g_nm[i]!=' '){char s[2]={g_nm[i],0};fb->text(3,x+cw/2,y+12,s,C_TX,1);}}
  fb->text(1,W/2,by+184,"\xe2\x96\xb2\xe2\x96\xbc lettre   \xe2\x97\x80\xe2\x96\xb6 position   X supprimer   Y ins\xc3\xa9rer",C_DIM,1);
  fb->text(2,W/2,by+226,"A  SAUVER      B  annuler",C_AC2,1);}
static void drawModGrid(){const int X0=10,Y0=282,G=4,HW=92,HH=30;int cw=(1004-HW-10*G)/11,ch=(418-HH-5*G)/6;
  for(int d=0;d<kMxD;d++)fb->text(0,X0+HW+d*(cw+G)+cw/2,Y0+6,DSTL[d],C_DIM,1);
  for(int s=0;s<kMxS;s++){int y=Y0+HH+s*(ch+G);fb->rframe(X0,y,HW-6,ch,8,2,C_LN,C_PN2);fb->text(0,X0+(HW-6)/2,y+ch/2-9,SRCL[s],C_TX,1);
    for(int d=0;d<kMxD;d++){int i=s*kMxD+d,x=X0+HW+d*(cw+G);bool foc=i==g_focus&&!g_play;float v=pv(PP::kMxBase+i);bool on=fabsf(v)>.5f;
      u32 col=v<0?C_AC2:C_AC;fb->rframe(x,y,cw,ch,8,2,foc?C_AC:(on?col:C_LN),foc?RGB(32,35,42):C_PN);
      if(foc)fb->frame(x-1,y-1,cw+2,ch+2,1,RGB(120,60,20));
      char b[16];if(on)snprintf(b,sizeof b,"%+d",(int)lroundf(v));else snprintf(b,sizeof b,"\xc2\xb7");
      fb->text(1,x+cw/2,y+ch/2-14,b,on?col:C_DIM,1);
      int bw=cw-16;fb->rrect(x+8,y+ch-14,bw,5,2,C_BLK);int half=bw/2,l=(int)(fabsf(v)/100*half);if(on)fb->rect(v>=0?x+8+half:x+8+half-l,y+ch-14,std::max(1,l),5,col);}}}
static void drawGrid(){
  const Page& pg0=g_pages[g_page];if(!strcmp(pg0.viz,"pre")){drawPreGrid();return;}if(!strcmp(pg0.viz,"midi")){drawMidiGrid();return;}if(!strcmp(pg0.viz,"setup")){drawSetupGrid();return;}if(!strcmp(pg0.viz,"mod")){drawModGrid();return;}
  const Page& pg=g_pages[g_page];int n=nItems(),cols=pg.cols,rows=(n+cols-1)/cols;bool pre=false,mod=!strcmp(pg.viz,"mod");
  const int X0=10,Y0=282,GW=1004,GH=418,G=8;int cw=(GW-(cols-1)*G)/cols,ch=(GH-(rows-1)*G)/rows;
  for(int i=0;i<n;i++){int c=i%cols,r=i/cols,x=X0+c*(cw+G),y=Y0+r*(ch+G);bool foc=i==g_focus;
    if(pre){bool rnd=i==P->numPrograms();std::string nm=rnd?"RANDOM":P->programName(i);drawCard(x,y,cw,ch,foc,false,"",nm,false,true,!rnd&&i==g_curPre&&g_preName!="Random",rnd,0,0,false);continue;}
    int pi=pg.ps[i];const mpc::Param& p=P->param(pi);std::string lab=upper(p.name);bool isEnum=p.kind==mpc::Param::Kind::Choice||p.kind==mpc::Param::Kind::Bool;
    float nrm=P->getNormalised(pi);bool bip=p.min<0&&p.max>0;float z=bip?(0-p.min)/(p.max-p.min):0;
    if(p.kind==mpc::Param::Kind::Float&&p.logarithmic)z=0;
    drawCard(x,y,cw,ch,foc&&!g_play,mod,lab,valText(pi),isEnum,false,false,false,z,nrm,bip);}
}
static void drawPlay(){
  const int X0=10,Y0=282;char b[96];
  snprintf(b,sizeof b,"GAMME  %s   \xc2\xb7   tonique C%d   \xc2\xb7   R3 change de gamme   \xc2\xb7   L2/R2 octave",SCN[g_scale],4+g_oct);fb->text(1,X0,Y0+4,b,C_DIM);
  int kw=(1004-7*8)/8;for(int i=0;i<8;i++){int x=X0+i*(kw+8),y=Y0+34;bool on=g_playHeld[PLAYB[i]]>=0;int n=baseNote()+SCV[g_scale][i];
    fb->rframe(x,y,kw,150,10,2,on?C_AC3:C_LN,on?C_AC3:C_PN);fb->text(3,x+kw/2,y+34,PLAYG[i],on?RGB(0,0,0):C_DIM,1);
    snprintf(b,sizeof b,"%s%d",NN[n%12],n/12-1);fb->text(4,x+kw/2,y+74,b,on?RGB(0,0,0):C_TX,1);}
  const char* L[4]={"CUTOFF  (stick D \xe2\x86\x95)","RESO  (stick D \xe2\x86\x94)","BEND  (stick G \xe2\x86\x94)","MOD  (stick G \xe2\x86\x95 \xc2\xb7 L3)"};
  std::string V[4]={valText(PP::kF1Cut),valText(PP::kF1Res),std::to_string((int)lroundf(g_bend*100))+"%",std::to_string((int)lroundf(g_mw*100))+"%"};
  int cw=(1004-3*8)/4;for(int i=0;i<4;i++){int x=X0+i*(cw+8),y=Y0+200;fb->rframe(x,y,cw,92,10,2,C_LN,C_PN);fb->text(0,x+12,y+14,L[i],C_DIM);fb->text(3,x+12,y+40,V[i].c_str(),C_TX);}
}
static void drawFoot(){fb->rect(0,708,W,60,RGB(10,11,13));fb->rect(0,708,W,1,C_LN);const char* vz=g_pages[g_page].viz;
  if(!g_play){
    if(!strcmp(vz,"pre")){fb->text(0,12,714,"D-pad choisir \xc2\xb7 A charger \xc2\xb7 X pr\xc3\xa9\xc3\xa9couter (maintenir) \xc2\xb7 Y sauver (USER) \xc2\xb7 fn+B effacer \xc2\xb7 L1/R1 page",C_DIM);
      fb->text(0,12,736,"L2/R2 banque USINE/USER1-4 \xc2\xb7 Select/Start pr\xc3\xa9c\xc3\xa9dent/suivant \xc2\xb7 2 al\xc3\xa9atoire \xc2\xb7 Menu \xe2\x86\x92 PLAY \xc2\xb7 Home panic",C_DIM);}
    else if(!strcmp(vz,"midi")){fb->text(0,12,714,"D-pad choisir \xc2\xb7 A apprendre le CC (bouge un potard) \xc2\xb7 X/Y r\xc3\xa9glage cible (fn \xc2\xb1""8) \xc2\xb7 B effacer \xc2\xb7 L1/R1 page",C_DIM);
      fb->text(0,12,736,"Case CANAL : X/Y change \xc2\xb7 case R\xc3\x89GLAGES : A = CC par d\xc3\xa9""faut \xc2\xb7 fn+A sur un r\xc3\xa9glage de n'importe quelle page = apprendre",C_DIM);}
    else if(!strcmp(vz,"setup")){fb->text(0,12,714,"D-pad choisir \xc2\xb7 A sur une touche puis appuie sur la touche physique voulue (\xc3\xa9""change auto si d\xc3\xa9j\xc3\xa0 prise) \xc2\xb7 L1/R1 page",C_DIM);
      fb->text(0,12,736,"Maintenir L1+R1+Select+Start 2 s = tout r\xc3\xa9""apprendre \xc2\xb7 les r\xc3\xa9glages sont gard\xc3\xa9s dans buttons.ini",C_DIM);}
    else{fb->text(0,12,714,"D-pad choisir \xc2\xb7 stick D \xe2\x86\x95 valeur \xc2\xb7 X \xe2\x88\x92 / Y + \xc2\xb7 B reset \xc2\xb7 A \xc3\xa9couter \xc2\xb7 fn+A apprendre un CC \xc2\xb7 L1/R1 page",C_DIM);
      fb->text(0,12,736,"L2/R2 octave \xc2\xb7 Select/Start preset \xc2\xb7 Menu \xe2\x86\x92 PLAY \xc2\xb7 fn fin \xc2\xb7 2 random \xc2\xb7 Home panic",C_DIM);}}
  else{fb->text(0,12,714,"D-pad + X A B Y = 8 notes \xc2\xb7 stick D cutoff/reso \xc2\xb7 stick G bend/mod \xc2\xb7 L3 latch mod \xc2\xb7 R3 gamme",C_DIM);
    fb->text(0,12,736,"L2/R2 octave \xc2\xb7 L1/R1 page \xc2\xb7 Select/Start preset \xc2\xb7 Menu \xe2\x86\x92 EDIT \xc2\xb7 Home panic",C_DIM);}
  if(!g_toast.empty()&&SDL_GetTicks()-g_toastT<2600){fb->rrect(8,712,1008,46,10,C_AC);fb->text(2,W/2,724,g_toast.c_str(),RGB(0,0,0),1);}}
static void drawLearn(){
  fb->clear(C_BG);fb->text(3,W/2,60,"ULTRASYMPL BRICK",C_AC,1);fb->text(2,W/2,100,"Apprentissage des boutons",C_TX,1);
  int total=B_COUNT+4;char b[160];
  if(g_learnStep<B_COUNT){snprintf(b,sizeof b,"Appuie sur :  %s",BNAME[g_learnStep]);fb->text(4,W/2,300,b,C_AC2,1);
    if(g_learnStep>=B_MENU)fb->text(2,W/2,380,"(bouton absent ? appuie sur SELECT pour passer)",C_DIM,1);}
  else{snprintf(b,sizeof b,"Pousse le %s",AXN[g_learnStep-B_COUNT]);fb->text(3,W/2,300,b,C_AC2,1);}
  fb->rrect(212,520,600,16,8,C_BLK);fb->rrect(212,520,std::max(16,600*std::min(g_learnStep,total)/total),16,8,C_AC);
  snprintf(b,sizeof b,"%d / %d",std::min(g_learnStep,total),total);fb->text(1,W/2,548,b,C_DIM,1);
  if(g_joy){fb->text(0,W/2,640,SDL_JoystickNameForIndex(0),C_DIM,1);snprintf(b,sizeof b,"%d boutons \xc2\xb7 %d axes \xc2\xb7 %d hats",g_nbtn,g_naxes,g_nhat);fb->text(0,W/2,664,b,C_DIM,1);}
  else fb->text(1,W/2,640,"Aucune manette d\xc3\xa9tect\xc3\xa9e (clavier de secours actif)",C_AC3,1);
}
static void drawAll(){
  fb->clear(C_BG);drawTop();drawTabs();
  const std::string v=g_pages[g_page].viz;
  if(v=="osc")vOsc(g_pages[g_page].osc);else if(v=="filt")vFilt();else if(v=="env")vEnv();else if(v=="lfo")vLfo();else if(v=="fx")vFx();else if(v=="mod")vMod();else if(v=="midi")vMidi();else if(v=="setup")vSetup();else vPre();
  if(g_play)drawPlay();else drawGrid();drawFoot();if(g_nameOn)drawNameEdit();}

// ---------------- logique d'entrée (identique à la version HTML testée) ----------------
static bool fireB(int i,const PadState& S,Uint32 t,bool rep){if(!S.b[i]){g_nextRep[i]=0;return false;}
  if(!g_prev[i]){g_nextRep[i]=t+(rep?380:1000000000u);return true;}if(rep&&t>=g_nextRep[i]){g_nextRep[i]=t+85;return true;}return false;}
static void setMode(bool play){releasePlay();g_play=play;}
static void poll(Uint32 t,float dt){
  PadState S=readPad();float px=S.ax[2],py=S.ax[3];
  S.b[VR]=px<-.6f;S.b[VR+1]=px>.6f;S.b[VR+2]=py<-.6f;S.b[VR+3]=py>.6f;bool fn=S.b[B_FN];
  if(S.b[B_L1]&&S.b[B_R1]&&S.b[B_SELECT]&&S.b[B_START]&&g_joy){static Uint32 hold=0;if(!hold)hold=t;if(t-hold>2000){hold=0;panic();learnStart();return;}}
  g_lastPad=S;drainMidi();
  auto fin=[&](){for(int i=0;i<B_COUNT+4;i++)g_prev[i]=S.b[i];};
  if(g_sl>=0){setupTick();fin();return;}
  if(g_nameOn){nameInput(S,t);fin();return;}
  if(fireB(B_HOME,S,t,0)){panic();auditionStop();}
  if(fireB(B_MENU,S,t,0))setMode(!g_play);
  if(fireB(B_L1,S,t,1))goPage(g_page-1);
  if(fireB(B_R1,S,t,1))goPage(g_page+1);
  bool onPre=!g_play&&!strcmp(g_pages[g_page].viz,"pre");
  if(fireB(B_L2,S,t,0)){if(onPre)bankStep(-1);else g_oct=clampi(g_oct-1,-3,3);}
  if(fireB(B_R2,S,t,0)){if(onPre)bankStep(1);else g_oct=clampi(g_oct+1,-3,3);}
  if(fireB(B_SELECT,S,t,1))stepPreset(-1);
  if(fireB(B_START,S,t,1))stepPreset(1);
  if(fireB(B_TWO,S,t,0))randomize();
  float bend=S.ax[0],mw0=clampf(-S.ax[1],0,1);
  if(fireB(B_L3,S,t,0))g_mwLatch=g_mwLatch>=0?-1:(mw0>.05f?mw0:-1);
  float mw=g_mwLatch>=0?std::max(g_mwLatch,mw0):mw0;
  if(fabsf(bend-g_bend)>.004f||(bend==0&&g_bend!=0)){g_bend=bend;sendBend(bend);}
  if(fabsf(mw-g_mw)>.004f){g_mw=mw;pushMidi(mpc::MidiEvent::cc(0,1,(int)(mw*127)));}
  if(!g_play){
    int n=nItems();const char* vz=g_pages[g_page].viz;
    if(fireB(B_UP,S,t,1))moveFocus(-1,0);if(fireB(B_DOWN,S,t,1))moveFocus(1,0);
    if(fireB(B_LEFT,S,t,1))moveFocus(0,-1);if(fireB(B_RIGHT,S,t,1))moveFocus(0,1);
    if(g_focus>=n)g_focus=n-1;
    if(!strcmp(vz,"pre")){preInput(S,t);}
    else if(!strcmp(vz,"midi")){midiInput(S,t);}
    else if(!strcmp(vz,"setup")){setupInput(S,t);}
    else{
      int pi=g_pages[g_page].ps[g_focus];
      if(fireB(B_X,S,t,1)||fireB(VR,S,t,1))stepParam(pi,-1,fn);
      if(fireB(B_Y,S,t,1)||fireB(VR+1,S,t,1))stepParam(pi,1,fn);
      const mpc::Param& p=P->param(pi);bool isEnum=p.kind==mpc::Param::Kind::Choice||p.kind==mpc::Param::Kind::Bool;
      if(!isEnum&&fabsf(py)>.001f)contParam(pi,-py*dt*(fn?.08f:.5f));
      else if(isEnum){if(fireB(VR+2,S,t,1))stepParam(pi,1,false);if(fireB(VR+3,S,t,1))stepParam(pi,-1,false);}
      if(fireB(B_B,S,t,0)||fireB(B_R3,S,t,0))resetParam(pi);
      if(fn&&fireB(B_A,S,t,0)){ccLearnFromParam(pi);}
      else if(!fn&&S.b[B_A]&&!g_prev[B_A]&&g_audNote<0){g_audNote=baseNote();noteOn(g_audNote);}
      if(!S.b[B_A]&&g_audNote>=0){noteOff(g_audNote);g_audNote=-1;}
    }
  }else{
    if(fabsf(py)>.001f)contParam(PP::kF1Cut,-py*dt*.6f);if(fabsf(px)>.001f)contParam(PP::kF1Res,px*dt*.5f);
    if(fireB(B_R3,S,t,0)){releasePlay();g_scale=(g_scale+1)%4;}
    for(int i=0;i<8;i++){Btn b=PLAYB[i];
      if(S.b[b]&&!g_prev[b]){int nn=baseNote()+SCV[g_scale][i];g_playHeld[b]=nn;noteOn(nn);}
      if(!S.b[b]&&g_prev[b]&&g_playHeld[b]>=0){noteOff(g_playHeld[b]);g_playHeld[b]=-1;}}
  }
  for(int i=0;i<B_COUNT+4;i++)g_prev[i]=S.b[i];
}

// ---------------- programme principal ----------------
struct SEv{int frame;std::string what;};
static int (*vj_attach)(int,int,int,int)=nullptr;static int (*vj_btn)(SDL_Joystick*,int,Uint8)=nullptr;static int (*vj_axis)(SDL_Joystick*,int,Sint16)=nullptr;static int (*vj_hat)(SDL_Joystick*,int,Uint8)=nullptr;
int main(int argc,char** argv){
  std::string shotPath,scr;int maxFrames=0;
  for(int i=1;i<argc;i++){std::string a=argv[i];if(a=="--frames"&&i+1<argc)maxFrames=atoi(argv[++i]);else if(a=="--script"&&i+1<argc)scr=argv[++i];else if(a=="--dir"&&i+1<argc)g_dir=argv[++i];}
  if(argc>0&&g_dir=="."){std::string a=argv[0];size_t k=a.rfind('/');if(k!=std::string::npos)g_dir=a.substr(0,k);}
  if(!loadSDL())return 1;
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
  if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO|SDL_INIT_JOYSTICK)!=0){fprintf(stderr,"SDL_Init: %s\n",SDL_GetError());return 2;}
  bool windowed=getenv("ULTRA_WINDOWED")!=nullptr;
  SDL_Window* win=SDL_CreateWindow("ULTRASYMPL",SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,W,H,windowed?SDL_WINDOW_SHOWN:(SDL_WINDOW_SHOWN|SDL_WINDOW_FULLSCREEN));
  if(!win){fprintf(stderr,"fenetre: %s\n",SDL_GetError());return 3;}
  SDL_Renderer* ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
  if(!ren)ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
  if(!ren){fprintf(stderr,"renderer: %s\n",SDL_GetError());return 4;}
  SDL_Texture* tex=SDL_CreateTexture(ren,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,W,H);
  if(!tex){fprintf(stderr,"texture: %s\n",SDL_GetError());return 5;}
  SDL_ShowCursor(0);
  fb=new FB;g_wt=new Wavetables;
  P=new ULTRASYMPL;g_plug=P;
  SDL_AudioSpec want,have;memset(&want,0,sizeof want);want.freq=44100;want.format=AUDIO_F32SYS;want.channels=2;want.samples=512;want.callback=audioCb;
  SDL_AudioDeviceID dev=SDL_OpenAudioDevice(nullptr,0,&want,&have,0);
  if(!dev)fprintf(stderr,"audio: %s (le son sera coupé)\n",SDL_GetError());
  g_sr=dev?have.freq:44100;P->prepare(g_sr,1024);
  buildPages();loadPreset(0);for(int i=0;i<B_COUNT;i++)g_playHeld[i]=-1;
  if(getenv("ULTRA_VJOY")){void* h=dlopen(getenv("ULTRA_SDL"),RTLD_NOW);if(h){vj_attach=(int(*)(int,int,int,int))dlsym(h,"SDL_JoystickAttachVirtual");
      vj_btn=(int(*)(SDL_Joystick*,int,Uint8))dlsym(h,"SDL_JoystickSetVirtualButton");vj_axis=(int(*)(SDL_Joystick*,int,Sint16))dlsym(h,"SDL_JoystickSetVirtualAxis");vj_hat=(int(*)(SDL_Joystick*,int,Uint8))dlsym(h,"SDL_JoystickSetVirtualHat");}
    if(vj_attach)vj_attach(0,6,16,1);}
  if(SDL_NumJoysticks()>0){g_joy=SDL_JoystickOpen(0);if(g_joy){g_nbtn=SDL_JoystickNumButtons(g_joy);g_naxes=SDL_JoystickNumAxes(g_joy);g_nhat=SDL_JoystickNumHats(g_joy);}}
  bool have_binds=loadBinds();loadUser();if(!loadCC())ccDefaults();midiStart();
  if(!have_binds&&g_joy)learnStart();
  else if(!have_binds){ // clavier uniquement / tests
    for(int i=0;i<4;i++)g_ax[i].idx=-1;}
  g_started=true;if(dev)SDL_PauseAudioDevice(dev,0);
  // script de test : "frame:CLE:val;..."
  std::vector<SEv> sev;{size_t pos=0;while(pos<scr.size()){size_t e=scr.find(';',pos);if(e==std::string::npos)e=scr.size();std::string s=scr.substr(pos,e-pos);pos=e+1;
      size_t c=s.find(':');if(c==std::string::npos)continue;sev.push_back({atoi(s.substr(0,c).c_str()),s.substr(c+1)});}}
  Uint32 last=SDL_GetTicks();int frame=0;bool run=true;
  while(run){
    SDL_Event ev;while(SDL_PollEvent(&ev)){if(ev.type==SDL_QUIT)run=false;}
    Uint32 now=SDL_GetTicks();float dt=std::min(.05f,(now-last)/1000.f);last=now;
    if(!scr.empty())dt=1.f/60;
    for(auto& e:sev)if(e.frame==frame){const std::string& w=e.what;
      if(w.rfind("SHOT:",0)==0){drawAll();fb->bmp(w.substr(5).c_str());}
      else if(w.rfind("PAGE:",0)==0)goPage(atoi(w.c_str()+5));
      else if(w.rfind("FOCUS:",0)==0)g_focus=atoi(w.c_str()+6);
      else if(w.rfind("MIDI:",0)==0){int a,b,c2;sscanf(w.c_str()+5,"%d:%d:%d",&a,&b,&c2);midiPush(a,b,c2);}
      else if(w.rfind("BANK:",0)==0)g_bank=atoi(w.c_str()+5);
      else if(w.rfind("PLAY:",0)==0)setMode(atoi(w.c_str()+5)!=0);
      else if(w.rfind("VB:",0)==0&&g_joy&&vj_btn){int a,b;sscanf(w.c_str()+3,"%d:%d",&a,&b);vj_btn(g_joy,a,(Uint8)b);}
      else if(w.rfind("VA:",0)==0&&g_joy&&vj_axis){int a,b;sscanf(w.c_str()+3,"%d:%d",&a,&b);vj_axis(g_joy,a,(Sint16)b);}
      else if(w.rfind("VH:",0)==0&&g_joy&&vj_hat){vj_hat(g_joy,0,(Uint8)atoi(w.c_str()+3));}
      else if(w.rfind("AX",0)==0&&w.size()>3){g_script.ax[w[2]-'0']=(float)atof(w.c_str()+4);}
      else{size_t c=w.find(':');if(c!=std::string::npos){std::string k=w.substr(0,c);int v=atoi(w.c_str()+c+1);for(int i=0;i<B_COUNT;i++)if(k==BKEY[i])g_script.b[i]=v!=0;}}}
    if(g_learnStep>=0&&g_learnStep<B_COUNT+4){learnTick();drawLearn();}
    else{if(g_learnStep>=B_COUNT+4)g_learnStep=-1;poll(now,dt);drawAll();}
    SDL_UpdateTexture(tex,nullptr,fb->px,W*4);SDL_RenderClear(ren);SDL_RenderCopy(ren,tex,nullptr,nullptr);SDL_RenderPresent(ren);
    frame++;if(maxFrames&&frame>=maxFrames)break;
    Uint32 el=SDL_GetTicks()-now;if(el<16&&scr.empty())SDL_Delay(16-el);
  }
  if(dev)SDL_CloseAudioDevice(dev);SDL_Quit();return 0;}
