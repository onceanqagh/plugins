
// ---------------- entrées : manette (apprentissage), clavier de secours, script de test ----------------
enum Btn{B_A,B_B,B_X,B_Y,B_L1,B_R1,B_L2,B_R2,B_SELECT,B_START,B_L3,B_R3,B_UP,B_DOWN,B_LEFT,B_RIGHT,B_MENU,B_FN,B_TWO,B_HOME,B_COUNT};
static const char* BNAME[B_COUNT]={"A","B","X","Y","L1","R1","L2","R2","SELECT","START","L3 (clic stick G)","R3 (clic stick D)","D-pad HAUT","D-pad BAS","D-pad GAUCHE","D-pad DROITE","MENU","fn","2","HOME"};
static const char* BKEY[B_COUNT]={"A","B","X","Y","L1","R1","L2","R2","SELECT","START","L3","R3","UP","DOWN","LEFT","RIGHT","MENU","FN","TWO","HOME"};
struct Bind{int type=0;int idx=0;int mask=0;}; // type 0 aucun, 1 bouton, 2 hat (mask), 3 axe (idx, mask=sens ±1)
struct AxBind{int idx=-1;int sign=1;};
static Bind g_bind[B_COUNT];static AxBind g_ax[4];
static SDL_Joystick* g_joy=nullptr;static int g_nbtn=0,g_naxes=0,g_nhat=0;
static std::string g_dir=".";
struct PadState{bool b[B_COUNT+4]={};float ax[4]={};};
static bool g_key[512];
static bool g_prev[B_COUNT+4];static Uint32 g_nextRep[B_COUNT+4];static const int VR=B_COUNT;
static std::string upper(std::string s){for(auto& c:s)c=(char)toupper((unsigned char)c);return s;}
static PadState g_script;                       // injecté par --script (tests)

static bool bindDown(const Bind& b){
  if(!g_joy)return false;
  if(b.type==1)return SDL_JoystickGetButton(g_joy,b.idx)!=0;
  if(b.type==2)return (SDL_JoystickGetHat(g_joy,b.idx)&b.mask)!=0;
  if(b.type==3){float v=SDL_JoystickGetAxis(g_joy,b.idx)/32767.f;return v*b.mask>.6f;}
  return false;}
static void saveBinds(){std::string p=g_dir+"/buttons.ini";FILE* f=fopen(p.c_str(),"w");if(!f)return;
  for(int i=0;i<B_COUNT;i++)fprintf(f,"%s %d %d %d\n",BKEY[i],g_bind[i].type,g_bind[i].idx,g_bind[i].mask);
  for(int i=0;i<4;i++)fprintf(f,"AX%d %d %d\n",i,g_ax[i].idx,g_ax[i].sign);fclose(f);}
static bool loadBinds(){std::string p=g_dir+"/buttons.ini";FILE* f=fopen(p.c_str(),"r");if(!f)return false;char k[32];int a,b,c;int n=0;
  while(fscanf(f,"%31s %d %d",k,&a,&b)==3){
    if(!strncmp(k,"AX",2)){int i=atoi(k+2);if(i>=0&&i<4){g_ax[i].idx=a;g_ax[i].sign=b;n++;}}
    else{if(fscanf(f,"%d",&c)!=1)break;for(int i=0;i<B_COUNT;i++)if(!strcmp(k,BKEY[i])){g_bind[i].type=a;g_bind[i].idx=b;g_bind[i].mask=c;n++;}}}
  fclose(f);return n>=B_COUNT;}
// clavier de secours (tests sur PC)
static const SDL_Scancode KS[B_COUNT]={SDL_SCANCODE_K,SDL_SCANCODE_L,SDL_SCANCODE_J,SDL_SCANCODE_I,SDL_SCANCODE_Q,SDL_SCANCODE_E,SDL_SCANCODE_1,SDL_SCANCODE_3,
  SDL_SCANCODE_TAB,SDL_SCANCODE_RETURN,SDL_SCANCODE_Z,SDL_SCANCODE_X,SDL_SCANCODE_UP,SDL_SCANCODE_DOWN,SDL_SCANCODE_LEFT,SDL_SCANCODE_RIGHT,SDL_SCANCODE_M,SDL_SCANCODE_LSHIFT,SDL_SCANCODE_2,SDL_SCANCODE_ESCAPE};
static PadState readPad(){
  PadState P;const Uint8* ks=SDL_GetKeyboardState(nullptr);
  if(SDL_NumJoysticks()>0||g_joy)SDL_JoystickUpdate();
  for(int i=0;i<B_COUNT;i++){P.b[i]=bindDown(g_bind[i])||(ks&&ks[KS[i]])||g_script.b[i];}
  if(g_bind[B_FN].type==0){   // RG35XX H : pas de touche fn -> MENU maintenu = fn, MENU court = EDIT/PLAY
    static bool wasM=false,fnOn=false;static Uint32 t0=0;Uint32 tn=SDL_GetTicks();bool m=P.b[B_MENU];
    if(m&&!wasM){t0=tn;fnOn=false;}if(m&&tn-t0>350)fnOn=true;
    bool pulse=!m&&wasM&&!fnOn;if(!m)fnOn=false;wasM=m;
    P.b[B_MENU]=pulse;P.b[B_FN]=m&&fnOn;
    if(P.b[B_FN]){
      if(g_bind[B_TWO].type==0&&P.b[B_SELECT]){P.b[B_TWO]=true;P.b[B_SELECT]=false;}
      if(g_bind[B_HOME].type==0&&P.b[B_START]){P.b[B_HOME]=true;P.b[B_START]=false;}
      if(g_bind[B_L3].type==0&&P.b[B_L2]){P.b[B_L3]=true;P.b[B_L2]=false;}
      if(g_bind[B_R3].type==0&&P.b[B_R2]){P.b[B_R3]=true;P.b[B_R2]=false;}}}
  for(int a=0;a<4;a++){float v=0;if(g_joy&&g_ax[a].idx>=0&&g_ax[a].idx<g_naxes)v=SDL_JoystickGetAxis(g_joy,g_ax[a].idx)/32767.f*g_ax[a].sign;P.ax[a]=v;}
  if(ks){P.ax[0]+=(ks[SDL_SCANCODE_D]?1:0)-(ks[SDL_SCANCODE_A]?1:0);P.ax[1]+=(ks[SDL_SCANCODE_S]?1:0)-(ks[SDL_SCANCODE_W]?1:0);
    P.ax[2]+=(ks[SDL_SCANCODE_H]?1:0)-(ks[SDL_SCANCODE_F]?1:0);P.ax[3]+=(ks[SDL_SCANCODE_G]?1:0)-(ks[SDL_SCANCODE_T]?1:0);}
  for(int a=0;a<4;a++){P.ax[a]+=g_script.ax[a];float v=P.ax[a];float dz=.16f;P.ax[a]=fabsf(v)<dz?0:clampf((fabsf(v)-dz)/(1-dz),0,1)*(v<0?-1:1);}
  return P;}

// ---------------- état de l'interface ----------------
struct Page{const char* name;std::vector<int> ps;const char* viz;int osc;int cols;};
using PP=ULTRASYMPL;
static ULTRASYMPL* P;
static std::vector<Page> g_pages;
static int g_page=0,g_focus=0,g_oct=0,g_scale=0,g_curPre=0,g_curBank=0;static bool g_play=false,g_started=false;
static std::string g_preName="Init";
int g_bank=0;
static float g_mwLatch=-1,g_bend=0,g_mw=0,g_lastAx[4];
static int g_playHeld[B_COUNT];static int g_audNote=-1;
static const char* SCN[4]={"Majeur","Mineur","Dorien","Penta mineure"};
static const int SCV[4][8]={{0,2,4,5,7,9,11,12},{0,2,3,5,7,8,10,12},{0,2,3,5,7,9,10,12},{0,3,5,7,10,12,15,17}};
static const Btn PLAYB[8]={B_LEFT,B_DOWN,B_RIGHT,B_UP,B_X,B_A,B_B,B_Y};
static const char* PLAYG[8]={"\xe2\x97\x80","\xe2\x96\xbc","\xe2\x96\xb6","\xe2\x96\xb2","X","A","B","Y"};
static const char* NN[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static std::mt19937 g_rng(12345);

static void buildPages(){
  g_pages={
   {"OSC 1",{PP::kO1Mut,PP::kO1Wave,PP::kO1Semi,PP::kO1Fine,PP::kO1Level,PP::kO1MutAmt,PP::kO1MutRatio},"osc",1,4},
   {"OSC 2",{PP::kO2Mut,PP::kO2Wave,PP::kO2Semi,PP::kO2Fine,PP::kO2Level,PP::kO2MutAmt,PP::kO2MutRatio},"osc",2,4},
   {"OSC 3",{PP::kO3Wave,PP::kO3Semi,PP::kO3Level,PP::kNoise,PP::kRing},"osc",3,4},
   {"FILT 1",{PP::kF1Type,PP::kF1Cut,PP::kF1Res,PP::kF1Drive,PP::kF1Env,PP::kF1Key},"filt",0,4},
   {"FILT 2",{PP::kF2Type,PP::kRoute,PP::kF2Cut,PP::kF2Res,PP::kBalance},"filt",0,4},
   {"ENV",{PP::kAmpA,PP::kAmpD,PP::kAmpS,PP::kAmpR,PP::kModA,PP::kModD,PP::kModS,PP::kModR},"env",0,4},
   {"LFO",{PP::kL1Shape,PP::kL1Rate,PP::kL2Shape,PP::kL2Rate},"lfo",0,4},
   {"MOD",{},"mod",0,11},
   {"FX",{PP::kDlyTime,PP::kDlyFb,PP::kDlyMix,PP::kRevSize,PP::kRevMix,PP::kVolume,PP::kBend},"fx",0,4},
   {"PRESETS",{},"pre",0,4},
   {"MIDI",{},"midi",0,4},
   {"SETUP",{},"setup",0,4}};
  for(int i=0;i<kMxS*kMxD;i++)g_pages[7].ps.push_back(PP::kMxBase+i);
}
static int nItems(){const Page& p=g_pages[g_page];if(!strcmp(p.viz,"pre"))return 100;if(!strcmp(p.viz,"midi"))return 20;if(!strcmp(p.viz,"setup"))return 3+B_COUNT+4;return (int)p.ps.size();}
static void sendBend(float v){int x=clampi((int)(v*8191)+8192,0,16383);mpc::MidiEvent e;e.size=3;e.data[0]=0xE0;e.data[1]=x&127;e.data[2]=x>>7;pushMidi(e);}
static void noteOn(int n,float v=.8f){if(n>=0&&n<128)pushMidi(mpc::MidiEvent::noteOn(0,n,(int)(v*127)));}
static void noteOff(int n){if(n>=0&&n<128)pushMidi(mpc::MidiEvent::noteOff(0,n));}
static int baseNote(){return 60+12*g_oct;}
static void releasePlay(){for(int i=0;i<B_COUNT;i++)if(g_playHeld[i]>=0){noteOff(g_playHeld[i]);g_playHeld[i]=-1;}if(g_audNote>=0){noteOff(g_audNote);g_audNote=-1;}}
static void panic(){releasePlay();pushMidi(mpc::MidiEvent::cc(0,123,0));}
static float rr(float a,float b){return a+(b-a)*std::uniform_real_distribution<float>(0,1)(g_rng);}
static int ri(int n){return (int)(rr(0,1)*n)%n;}
static void randomize(){
  P->setProgram(0);auto S=[&](int i,float v){P->set(i,v);};auto lg=[&](float a,float b){return expf(rr(logf(a),logf(b)));};
  S(PP::kO1Wave,rr(0,100));S(PP::kO2Wave,rr(0,100));S(PP::kO2Semi,(float[]){0,0,7,12,-12,5}[ri(6)]);S(PP::kO2Fine,rr(-12,12));
  S(PP::kO1Mut,ri(5));S(PP::kO1MutAmt,rr(10,80));S(PP::kO1MutRatio,(float[]){1,2,3,4,.5f}[ri(5)]);
  S(PP::kO2Mut,ri(5));S(PP::kO2MutAmt,rr(10,80));S(PP::kO2MutRatio,(float[]){1,2,3,4}[ri(4)]);
  S(PP::kF1Type,ri(4));S(PP::kF1Cut,lg(300,9000));S(PP::kF1Res,rr(0,60));S(PP::kF1Env,rr(-1,4));
  S(PP::kAmpA,lg(3,1200));S(PP::kAmpR,lg(100,2000));S(PP::kAmpS,rr(30,100));S(PP::kModD,lg(100,1500));
  S(PP::kL1Rate,lg(.1f,8));S(PP::kL1Shape,ri(5));S(PP::kRevMix,rr(10,50));S(PP::kDlyMix,rr(0,30));
  for(int i=0;i<kMxS*kMxD;i++)P->set(PP::kMxBase+i,0);
  auto cell=[&](int s,int d,float v){P->set(PP::kMxBase+s*kMxD+d,v);};
  static const int D1[6]={0,1,4,5,6,8};
  cell(ri(2),D1[ri(6)],rr(20,70)*(ri(3)?1:-1));cell(2,6,rr(20,70));cell(3,9,rr(10,40));cell(4,D1[ri(6)],rr(20,60));
  if(ri(2))cell(ri(2),2+ri(2),rr(5,20));
  g_preName="Random";g_curPre=-1;g_curBank=0;}
static bool isAmt(int pi){const std::string& id=P->param(pi).id;return id.size()>=4&&id[0]=='x'&&isdigit((unsigned char)id[1]);}
static void stepParam(int pi,int dir,bool fine){
  const mpc::Param& p=P->param(pi);
  if(p.kind==mpc::Param::Kind::Choice){int n=(int)p.choices.size();int v=(int)lroundf(P->get(pi));P->set(pi,(float)((v+dir+n)%n));}
  else if(p.kind==mpc::Param::Kind::Int||p.kind==mpc::Param::Kind::Bool){P->set(pi,clampf(P->get(pi)+dir,p.min,p.max));}
  else{P->setNormalised(pi,clampf(P->getNormalised(pi)+dir*(fine?.005f:.02f),0,1));if(isAmt(pi)&&fabsf(P->get(pi))<.6f)P->set(pi,0);}
}
static void contParam(int pi,float delta){const mpc::Param& p=P->param(pi);if(p.kind==mpc::Param::Kind::Choice||p.kind==mpc::Param::Kind::Bool)return;
  P->setNormalised(pi,clampf(P->getNormalised(pi)+delta,0,1));if(isAmt(pi)&&fabsf(P->get(pi))<.6f)P->set(pi,0);}
static void resetParam(int pi){P->set(pi,P->param(pi).def);}
static void auditionStop();
static void goPage(int i){auditionStop();g_page=clampi(i,0,(int)g_pages.size()-1);g_focus=0;if(!strcmp(g_pages[g_page].viz,"pre")){g_bank=g_curBank<0?0:g_curBank;g_focus=g_curPre<0?0:g_curPre;}}
static void moveFocus(int dr,int dc){const Page& p=g_pages[g_page];int cols=p.cols,n=nItems(),rows=(n+cols-1)/cols;
  int r=g_focus/cols+dr,c=g_focus%cols+dc;if(r<0||r>=rows||c<0||c>=cols)return;int idx=r*cols+c;if(idx>=n){if(dr!=0)idx=n-1;else return;}g_focus=idx;}

// ---------------- apprentissage des boutons ----------------
static int g_learnStep=-1;static std::vector<int> g_baseAx;static bool g_waitRelease=false;static Uint32 g_learnT=0;static std::string g_learnMsg;
static const char* AXN[4]={"stick GAUCHE vers la DROITE","stick GAUCHE vers le BAS","stick DROIT vers la DROITE","stick DROIT vers le BAS"};
static void learnStart(){g_learnStep=0;g_waitRelease=true;g_learnT=SDL_GetTicks();for(int i=0;i<B_COUNT;i++)g_bind[i]=Bind();
  g_baseAx.assign(std::max(g_naxes,1),0);for(int a=0;a<g_naxes;a++)g_baseAx[a]=SDL_JoystickGetAxis(g_joy,a);}
static bool anyInput(Bind& out){
  if(!g_joy)return false;for(int i=0;i<g_nbtn;i++)if(SDL_JoystickGetButton(g_joy,i)){out.type=1;out.idx=i;return true;}
  for(int h=0;h<g_nhat;h++){int v=SDL_JoystickGetHat(g_joy,h);if(v){out.type=2;out.idx=h;out.mask=v;return true;}}
  for(int a=0;a<g_naxes;a++){int v=SDL_JoystickGetAxis(g_joy,a)-g_baseAx[a];if(abs(v)>20000){out.type=3;out.idx=a;out.mask=v>0?1:-1;return true;}}
  return false;}
static bool idle(){Bind b;return !anyInput(b);}
static void learnTick(){
  const int nAx=4,total=B_COUNT+nAx;if(g_learnStep>=total){return;}
  if(g_waitRelease){if(idle()){g_waitRelease=false;g_learnT=SDL_GetTicks();}return;}
  bool optional=(g_learnStep>=B_MENU&&g_learnStep<B_COUNT)||g_learnStep==B_L3||g_learnStep==B_R3;
  Bind b;
  if(g_learnStep<B_COUNT){
    if(anyInput(b)){
      if(optional&&g_bind[B_SELECT].type==b.type&&g_bind[B_SELECT].idx==b.idx&&g_bind[B_SELECT].mask==b.mask){g_learnStep++;g_waitRelease=true;}   // SELECT = passer
      else{bool dup=false;for(int i=0;i<g_learnStep;i++)if(g_bind[i].type==b.type&&g_bind[i].idx==b.idx&&g_bind[i].mask==b.mask)dup=true;
        if(!dup){g_bind[g_learnStep]=b;g_learnStep++;g_waitRelease=true;}else g_waitRelease=true;}
    }
  }else{int a=g_learnStep-B_COUNT;
    for(int i=0;i<g_naxes;i++){int v=SDL_JoystickGetAxis(g_joy,i)-g_baseAx[i];if(abs(v)>20000){bool used=false;for(int k=0;k<a;k++)if(g_ax[k].idx==i)used=true;
      if(!used){g_ax[a].idx=i;g_ax[a].sign=v>0?1:-1;g_learnStep++;g_waitRelease=true;break;}}}
    if(g_learnStep>=total){saveBinds();}}
}
