// ---------------- banques de presets (usine + 4 banques utilisateur), sauvegarde, MIDI CC, réglages ----------------
#include <pthread.h>
#include <dirent.h>
#include <fcntl.h>
#include <errno.h>
static const int NBANK=5,BSZ=100,NSLOT=(NBANK-1)*BSZ,NAMEL=17;
static const char* BANKN[NBANK]={"USINE","USER 1","USER 2","USER 3","USER 4"};
static const char* BANKC[NBANK]={"F","U1-","U2-","U3-","U4-"};
struct USlot{bool used=false;char name[NAMEL]={0};float p[PP::kNumParams];};
static USlot g_user[NSLOT];
static std::string g_toast;static Uint32 g_toastT=0;
static void toast(const std::string& s){g_toast=s;g_toastT=SDL_GetTicks();}
static PadState g_lastPad;

// --- fichier user.bin ---
static bool saveUser(){std::string p=g_dir+"/user.bin";FILE* f=fopen(p.c_str(),"wb");if(!f)return false;
  const char mg[8]="ULSY2";int np=PP::kNumParams;fwrite(mg,1,8,f);fwrite(&np,4,1,f);
  for(int i=0;i<NSLOT;i++){unsigned char u=g_user[i].used;fwrite(&u,1,1,f);fwrite(g_user[i].name,1,NAMEL,f);fwrite(g_user[i].p,4,np,f);}
  bool ok=fflush(f)==0;fclose(f);return ok;}
static void loadUser(){std::string p=g_dir+"/user.bin";FILE* f=fopen(p.c_str(),"rb");if(!f)return;char mg[8];int np=0;
  if(fread(mg,1,8,f)!=8||strncmp(mg,"ULSY2",5)||fread(&np,4,1,f)!=1||np!=PP::kNumParams){fclose(f);return;}
  for(int i=0;i<NSLOT;i++){unsigned char u=0;if(fread(&u,1,1,f)!=1)break;if(fread(g_user[i].name,1,NAMEL,f)!=(size_t)NAMEL)break;if(fread(g_user[i].p,4,np,f)!=(size_t)np)break;g_user[i].used=u!=0;g_user[i].name[NAMEL-1]=0;}
  fclose(f);}
static bool slotUsed(int bank,int i){return bank==0||g_user[(bank-1)*BSZ+i].used;}
static std::string slotName(int bank,int i){if(bank==0)return P->programName(i);const USlot& s=g_user[(bank-1)*BSZ+i];return s.used?s.name:"";}
static std::string slotId(int bank,int i){char b[16];snprintf(b,sizeof b,"%s%03d",BANKC[bank],i+1);return b;}

// --- chargement ---
static bool loadSlot(int bank,int i){if(bank<0||bank>=NBANK)return false;i=((i%BSZ)+BSZ)%BSZ;
  if(bank==0){if(i>=P->numPrograms())return false;P->setProgram(i);g_preName=P->programName(i);}
  else{USlot& s=g_user[(bank-1)*BSZ+i];if(!s.used)return false;for(int k=0;k<PP::kNumParams;k++)P->set(k,s.p[k]);g_preName=s.name;}
  g_curBank=bank;g_curPre=i;return true;}
static void loadPreset(int i){loadSlot(0,i);}
static void stepPreset(int dir){int b=g_curBank<0?0:g_curBank;int i=g_curPre<0?(dir>0?-1:0):g_curPre;
  for(int k=0;k<BSZ;k++){i+=dir;if(loadSlot(b,i))break;}
  if(!strcmp(g_pages[g_page].viz,"pre")){g_bank=g_curBank;g_focus=g_curPre;}}
static void bankStep(int d){g_bank=(g_bank+d+NBANK)%NBANK;toast(std::string("Banque ")+BANKN[g_bank]);}

// --- préécoute (maintenir X) : charge, joue une note, restaure au relâchement ---
static float g_audSnap[PP::kNumParams];static bool g_auditioning=false;static int g_audSB=0,g_audSP=0;static std::string g_audSN;static int g_audN=-1;
static void auditionStart(int bank,int i){if(g_auditioning)return;if(!slotUsed(bank,i)){toast("Slot vide");return;}
  for(int k=0;k<PP::kNumParams;k++)g_audSnap[k]=P->get(k);g_audSB=g_curBank;g_audSP=g_curPre;g_audSN=g_preName;
  loadSlot(bank,i);g_auditioning=true;g_audN=baseNote();noteOn(g_audN);}
static void auditionStop(){if(!g_auditioning)return;if(g_audN>=0)noteOff(g_audN);g_audN=-1;
  for(int k=0;k<PP::kNumParams;k++)P->set(k,g_audSnap[k]);g_curBank=g_audSB;g_curPre=g_audSP;g_preName=g_audSN;g_auditioning=false;}

// --- éditeur de nom + sauvegarde ---
static bool g_nameOn=false;static char g_nm[NAMEL];static int g_nmLen=0,g_nmCur=0,g_nmBank=1,g_nmIdx=0;
static const char* NCH=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.+#";
static int nchIdx(char c){const char* p=strchr(NCH,c);return p&&c?(int)(p-NCH):1;}
static void nameStart(int bank,int idx){g_nameOn=true;g_nmBank=bank;g_nmIdx=idx;
  std::string s=slotUsed(bank,idx)?slotName(bank,idx):(g_preName=="Random"?"Random":g_preName);
  memset(g_nm,0,sizeof g_nm);strncpy(g_nm,s.c_str(),NAMEL-1);g_nmLen=(int)strlen(g_nm);g_nmCur=std::max(0,g_nmLen-1);if(!g_nmLen){g_nm[0]='A';g_nmLen=1;g_nmCur=0;}}
static void nameSave(){int e=g_nmLen;while(e>0&&g_nm[e-1]==' ')e--;g_nm[e]=0;if(!e){strcpy(g_nm,"Patch");}
  USlot& s=g_user[(g_nmBank-1)*BSZ+g_nmIdx];s.used=true;memset(s.name,0,NAMEL);strncpy(s.name,g_nm,NAMEL-1);for(int k=0;k<PP::kNumParams;k++)s.p[k]=P->get(k);
  bool ok=saveUser();g_curBank=g_nmBank;g_curPre=g_nmIdx;g_preName=s.name;g_nameOn=false;
  toast(ok?("Sauv\xc3\xa9 : "+slotId(g_nmBank,g_nmIdx)+"  "+s.name):std::string("ERREUR d'\xc3\xa9criture user.bin"));}
static bool fireB(int i,const PadState& S,Uint32 t,bool rep);
static void nameInput(const PadState& S,Uint32 t){
  if(fireB(B_UP,S,t,1)||fireB(B_DOWN,S,t,1)){int d=S.b[B_UP]?1:-1;int n=(int)strlen(NCH);if(g_nmCur>=g_nmLen){g_nm[g_nmCur]='A';g_nmLen=g_nmCur+1;}
    g_nm[g_nmCur]=NCH[(nchIdx(g_nm[g_nmCur])+d+n)%n];}
  if(fireB(B_RIGHT,S,t,1)){if(g_nmCur+1>=g_nmLen&&g_nmLen<NAMEL-1){g_nm[g_nmLen++]='A';}if(g_nmCur+1<g_nmLen)g_nmCur++;}
  if(fireB(B_LEFT,S,t,1)&&g_nmCur>0)g_nmCur--;
  if(fireB(B_X,S,t,1)&&g_nmLen>1){memmove(g_nm+g_nmCur,g_nm+g_nmCur+1,g_nmLen-g_nmCur);g_nmLen--;g_nm[g_nmLen]=0;if(g_nmCur>=g_nmLen)g_nmCur=g_nmLen-1;}
  if(fireB(B_Y,S,t,1)&&g_nmLen<NAMEL-1){memmove(g_nm+g_nmCur+1,g_nm+g_nmCur,g_nmLen-g_nmCur+1);g_nm[g_nmCur]='A';g_nmLen++;}
  if(fireB(B_A,S,t,0))nameSave();
  if(fireB(B_B,S,t,0)){g_nameOn=false;toast("Sauvegarde annul\xc3\xa9e");}}
static void preInput(const PadState& S,Uint32 t){
  bool fn=S.b[B_FN];static Uint32 armT=0;static int armS=-1;
  if(fireB(B_A,S,t,0)){if(loadSlot(g_bank,g_focus))toast("Charg\xc3\xa9 : "+slotId(g_bank,g_focus)+"  "+g_preName);else toast("Slot vide");}
  if(S.b[B_X]&&!g_prev[B_X])auditionStart(g_bank,g_focus);
  if(!S.b[B_X]&&g_prev[B_X])auditionStop();
  if(fireB(B_Y,S,t,0)){if(g_bank==0)toast("Banque USINE en lecture seule \xe2\x80\x94 L2/R2 pour aller en USER");else nameStart(g_bank,g_focus);}
  if(fn&&fireB(B_B,S,t,0)){int sl=(g_bank-1)*BSZ+g_focus;
    if(g_bank==0)toast("Impossible d'effacer la banque USINE");else if(!g_user[sl].used)toast("Slot d\xc3\xa9j\xc3\xa0 vide");
    else if(armS==sl&&t-armT<3000){g_user[sl].used=false;memset(g_user[sl].name,0,NAMEL);saveUser();armS=-1;toast("Slot "+slotId(g_bank,g_focus)+" effac\xc3\xa9");}
    else{armS=sl;armT=t;toast("fn+B encore pour effacer "+slotId(g_bank,g_focus));}}}

// --- MIDI CC ---
struct CCSlot{int cc=-1;int param=0;};
static const int NCC=16;static CCSlot g_cc[NCC];static int g_midiCh=0;                  // 0 = omni
static int g_mlearn=-1;static std::string g_lastMsg="\xe2\x80\x94";static std::atomic<int> g_nports{0};
static std::atomic<unsigned> g_mh{0},g_mt{0};static unsigned char g_mq[256][3];
static void midiPush(int a,int b,int c){unsigned h=g_mh.load();if(h-g_mt.load()>=256)return;g_mq[h&255][0]=(unsigned char)a;g_mq[h&255][1]=(unsigned char)b;g_mq[h&255][2]=(unsigned char)c;g_mh.store(h+1);}
static void ccDefaults(){const int d[NCC][2]={{74,PP::kF1Cut},{71,PP::kF1Res},{73,PP::kAmpA},{72,PP::kAmpR},{75,PP::kModD},{76,PP::kL1Rate},{77,PP::kL2Rate},{78,PP::kO1MutAmt},
  {79,PP::kO2MutAmt},{80,PP::kO1Wave},{81,PP::kO2Wave},{82,PP::kF1Env},{83,PP::kF2Cut},{91,PP::kRevMix},{93,PP::kDlyMix},{7,PP::kVolume}};
  for(int i=0;i<NCC;i++){g_cc[i].cc=d[i][0];g_cc[i].param=d[i][1];}g_midiCh=0;}
static void saveCC(){std::string p=g_dir+"/midicc.ini";FILE* f=fopen(p.c_str(),"w");if(!f)return;fprintf(f,"CH %d\n",g_midiCh);for(int i=0;i<NCC;i++)fprintf(f,"S %d %d\n",g_cc[i].cc,g_cc[i].param);fclose(f);}
static bool loadCC(){std::string p=g_dir+"/midicc.ini";FILE* f=fopen(p.c_str(),"r");if(!f)return false;char k[8];int a,b,i=0;
  while(fscanf(f,"%7s",k)==1){if(!strcmp(k,"CH")){if(fscanf(f,"%d",&a)==1)g_midiCh=clampi(a,0,16);}else if(!strcmp(k,"S")){if(fscanf(f,"%d %d",&a,&b)==2&&i<NCC){g_cc[i].cc=a;g_cc[i].param=clampi(b,0,PP::kNumParams-1);i++;}}}
  fclose(f);return i==NCC;}
static void applyCC(int pi,int v){const mpc::Param& p=P->param(pi);
  if(p.kind==mpc::Param::Kind::Choice){int n=(int)p.choices.size();P->set(pi,(float)std::min(n-1,v*n/128));}
  else if(p.kind==mpc::Param::Kind::Bool)P->set(pi,v>=64?p.max:p.min);
  else if(p.kind==mpc::Param::Kind::Int)P->set(pi,roundf(p.min+(p.max-p.min)*v/127.f));
  else{P->setNormalised(pi,v/127.f);if(isAmt(pi)&&fabsf(P->get(pi))<.6f)P->set(pi,0);}}
static void midiMsg(int st,int d1,int d2){
  int ch=st&15,ty=st&0xF0;if(g_midiCh>0&&ch!=g_midiCh-1)return;char b[48];
  if(ty==0x90&&d2>0){noteOn(d1,d2/127.f);snprintf(b,sizeof b,"NOTE %d  vel %d",d1,d2);g_lastMsg=b;}
  else if(ty==0x80||ty==0x90){noteOff(d1);snprintf(b,sizeof b,"NOTE OFF %d",d1);g_lastMsg=b;}
  else if(ty==0xB0){snprintf(b,sizeof b,"CC %d = %d",d1,d2);g_lastMsg=b;
    if(g_mlearn>=0){g_cc[g_mlearn].cc=d1;saveCC();toast("CC "+std::to_string(d1)+" \xe2\x86\x92 "+upper(P->param(g_cc[g_mlearn].param).name));g_mlearn=-1;return;}
    bool hit=false;for(int i=0;i<NCC;i++)if(g_cc[i].cc==d1){applyCC(g_cc[i].param,d2);hit=true;}
    if(!hit)pushMidi(mpc::MidiEvent::cc(0,d1,d2));}
  else if(ty==0xE0){mpc::MidiEvent e;e.size=3;e.data[0]=0xE0;e.data[1]=(unsigned char)d1;e.data[2]=(unsigned char)d2;pushMidi(e);snprintf(b,sizeof b,"PITCH BEND %d",((d2<<7)|d1)-8192);g_lastMsg=b;}
  else if(ty==0xC0){snprintf(b,sizeof b,"PROGRAM %d",d1);g_lastMsg=b;if(!loadSlot(g_curBank<0?0:g_curBank,d1))toast("PC "+std::to_string(d1)+" : slot vide");}
}
static void drainMidi(){unsigned t=g_mt.load(),h=g_mh.load();while(t!=h){midiMsg(g_mq[t&255][0],g_mq[t&255][1],g_mq[t&255][2]);t++;}g_mt.store(t);}
struct MPort{int fd;std::string name;int run,need,have,d0,d1;bool sx;};
static void* midiThread(void*){
  std::vector<MPort> ports;int tick=0;const char* force=getenv("ULTRA_MIDI_DEV");
  while(true){
    if(tick--<=0){tick=1500;
      std::vector<std::string> names;
      if(force)names.push_back(force);
      else{DIR* d=opendir("/dev/snd");if(d){while(dirent* e=readdir(d))if(!strncmp(e->d_name,"midiC",5))names.push_back(std::string("/dev/snd/")+e->d_name);closedir(d);}}
      for(auto& n:names){bool have=false;for(auto& p:ports)if(p.name==n)have=true;if(have)continue;
        int fd=open(n.c_str(),O_RDONLY|O_NONBLOCK);if(fd>=0){MPort p;p.fd=fd;p.name=n;p.run=0;p.need=2;p.have=0;p.d0=p.d1=0;p.sx=false;ports.push_back(p);}}
      g_nports.store((int)ports.size());}
    for(size_t i=0;i<ports.size();){
      unsigned char buf[64];ssize_t n=read(ports[i].fd,buf,sizeof buf);
      if(n<0&&errno!=EAGAIN&&errno!=EINTR){close(ports[i].fd);ports.erase(ports.begin()+i);g_nports.store((int)ports.size());continue;}
      MPort& p=ports[i];
      for(ssize_t k=0;k<n;k++){unsigned char c=buf[k];
        if(c>=0xF8)continue;
        if(c&0x80){if(c==0xF0){p.sx=true;p.run=0;}else if(c==0xF7){p.sx=false;}else if(c>=0xF1){p.run=0;}
          else{p.run=c;p.sx=false;int ty=c&0xF0;p.need=(ty==0xC0||ty==0xD0)?1:2;p.have=0;}}
        else if(!p.sx&&p.run){if(p.have==0)p.d0=c;else p.d1=c;p.have++;if(p.have==p.need){midiPush(p.run,p.d0,p.need==2?p.d1:0);p.have=0;}}}
      i++;}
    usleep(1500);}
  return nullptr;}
static void midiStart(){pthread_t th;if(pthread_create(&th,nullptr,midiThread,nullptr)==0)pthread_detach(th);}
static void ccLearnFromParam(int pi){int s=-1;for(int i=0;i<NCC;i++)if(g_cc[i].param==pi){s=i;break;}
  if(s<0)for(int i=0;i<NCC;i++)if(g_cc[i].cc<0){s=i;break;}if(s<0)s=NCC-1;g_cc[s].param=pi;g_mlearn=s;toast("Tourne un potard MIDI pour "+upper(P->param(pi).name)+" (CC "+std::to_string(s+1)+"/16)");}
// éléments de la page MIDI : 0 canal, 1 dernier message, 2 défauts, 3 ports, 4..19 slots
static void midiInput(const PadState& S,Uint32 t){bool fn=S.b[B_FN];int f=g_focus;
  if(f==0){if(fireB(B_X,S,t,1)){g_midiCh=(g_midiCh+16)%17;saveCC();}if(fireB(B_Y,S,t,1)){g_midiCh=(g_midiCh+1)%17;saveCC();}}
  else if(f==2){if(fireB(B_A,S,t,0)){ccDefaults();g_mlearn=-1;saveCC();toast("CC par d\xc3\xa9""faut restaur\xc3\xa9s");}}
  else if(f>=4){int s=f-4;
    if(fireB(B_A,S,t,0)){if(g_mlearn==s){g_mlearn=-1;toast("Apprentissage annul\xc3\xa9");}else{g_mlearn=s;toast("Tourne un potard MIDI (ou bouge un contr\xc3\xb4leur)\xe2\x80\xa6");}}
    int d=0;if(fireB(B_X,S,t,1))d=-1;if(fireB(B_Y,S,t,1))d=1;
    if(d){int n=PP::kNumParams;g_cc[s].param=((g_cc[s].param+d*(fn?8:1))%n+n)%n;saveCC();}
    if(fireB(B_B,S,t,0)){g_cc[s].cc=-1;if(g_mlearn==s)g_mlearn=-1;saveCC();}}}

// --- page SETUP : réassigner un bouton (échange automatique si déjà pris) ---
static const int SETUP_ACT=3,SETUP_N=SETUP_ACT+B_COUNT+4;
static int g_sl=-1;static Uint32 g_slT=0;static bool g_slWait=false;
static std::string bindText(const Bind& b){char s[32];
  if(b.type==1)snprintf(s,sizeof s,"BTN %d",b.idx);
  else if(b.type==2){const char* d=(b.mask&1)?"\xe2\x86\x91":(b.mask&2)?"\xe2\x86\x92":(b.mask&4)?"\xe2\x86\x93":(b.mask&8)?"\xe2\x86\x90":"?";snprintf(s,sizeof s,"HAT%d %s",b.idx,d);}
  else if(b.type==3)snprintf(s,sizeof s,"AXE %d%c",b.idx,b.mask>0?'+':'-');
  else return "\xe2\x80\x94";return s;}
static std::string axText(const AxBind& a){if(a.idx<0)return "\xe2\x80\x94";char s[24];snprintf(s,sizeof s,"AXE %d%c",a.idx,a.sign>0?'+':'-');return s;}
static void setupBegin(int item){g_sl=item;g_slWait=true;g_slT=SDL_GetTicks();g_baseAx.assign(std::max(g_naxes,1),0);for(int a=0;a<g_naxes;a++)g_baseAx[a]=SDL_JoystickGetAxis(g_joy,a);}
static bool sameBind(const Bind& a,const Bind& b){return a.type==b.type&&a.idx==b.idx&&a.mask==b.mask;}
static void setupTick(){Uint32 t=SDL_GetTicks();int it=g_sl-SETUP_ACT;
  if(!g_joy){g_sl=-1;toast("Aucune manette d\xc3\xa9tect\xc3\xa9""e");return;}
  if(g_slWait){if(idle()){g_slWait=false;g_slT=t;}return;}
  if(t-g_slT>8000){g_sl=-1;toast("Temps \xc3\xa9""coul\xc3\xa9 \xe2\x80\x94 inchang\xc3\xa9");return;}
  if(it<B_COUNT){Bind b;if(anyInput(b)){Bind old=g_bind[it];
      for(int i=0;i<B_COUNT;i++)if(i!=it&&sameBind(g_bind[i],b)){g_bind[i]=old;toast(std::string(BKEY[it])+" \xe2\x87\x84 "+BKEY[i]+"  (\xc3\xa9""chang\xc3\xa9s)");}
      g_bind[it]=b;saveBinds();if(g_toastT+100<t||g_toast.find("\xc3\xa9""chang")==std::string::npos)toast(std::string(BKEY[it])+" = "+bindText(b));g_sl=-1;}}
  else{int a=it-B_COUNT;for(int i=0;i<g_naxes;i++){int v=SDL_JoystickGetAxis(g_joy,i)-g_baseAx[i];if(abs(v)>20000){AxBind old=g_ax[a];
        for(int k=0;k<4;k++)if(k!=a&&g_ax[k].idx==i){g_ax[k]=old;}g_ax[a].idx=i;g_ax[a].sign=v>0?1:-1;saveBinds();toast(std::string(AXN[a])+" = "+axText(g_ax[a]));g_sl=-1;break;}}}}
static void setupInput(const PadState& S,Uint32 t){
  if(!fireB(B_A,S,t,0))return;int f=g_focus;
  if(f==0){std::swap(g_bind[B_L1],g_bind[B_L2]);saveBinds();toast("L1 \xe2\x87\x84 L2 \xc3\xa9""chang\xc3\xa9s");}
  else if(f==1){std::swap(g_bind[B_R1],g_bind[B_R2]);saveBinds();toast("R1 \xe2\x87\x84 R2 \xc3\xa9""chang\xc3\xa9s");}
  else if(f==2){if(g_joy){panic();learnStart();}else toast("Aucune manette d\xc3\xa9tect\xc3\xa9""e");}
  else if(g_joy)setupBegin(f);else toast("Aucune manette d\xc3\xa9tect\xc3\xa9""e");}
