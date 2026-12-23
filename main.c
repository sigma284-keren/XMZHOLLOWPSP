#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#define NE 60
#define NB 32
#define NG 80
enum{MENU,HERO,STAGE,OPT,ACH,DEV,PLAY,PAUSE,LEVEL,OVER};
typedef struct{float x,y,vx,vy,hp;int on,t;}Obj;
static SDL_Renderer*R;static SDL_Texture*atlas,*font,*ground[3];
static Obj en[NE],bu[NB],gem[NG];
static int st=MENU,sel,hero,stage,level,xp,kills,frame,cool,dmg,rate,multi,quit;
static float px,py,hp,maxhp,spd;
static struct{int zoom,fps60,sound,map,ach,nolevel;}cfg={2,1,1,1,0,0};
static int god,back,popt,popi;
static const char*an[]={"Darah Pertama","100 Kill","500 Kill","Level 10","Pembunuh Boss","Bertahan 5 Menit","Penakluk"};
static void save(void){FILE*f=fopen("save.dat","wb");if(f){fwrite(&cfg,sizeof cfg,1,f);fclose(f);}}
/* suara disintesis, tanpa file audio */
static volatile int sfx,sfreq;static int mt,ph,mph;
static void audio(void*u,Uint8*out,int len){
    static const int note[]={220,262,330,262,196,247,294,247};
    Sint16*o=(Sint16*)out;(void)u;
    for(int i=0;i<len/2;i++){
        int v=0;
        if(cfg.sound){
            mph+=note[(mt++/8000)%8];v=(mph%22050<11025)?500:-500;
            if(sfx>0){sfx--;ph+=sfreq;v+=(ph%22050<11025)?3000:-3000;}
        }
        o[i]=v;
    }
}
static void beep(int f,int len){sfreq=f;sfx=len;}
static void unlock(int i){if(!(cfg.ach>>i&1)){cfg.ach|=1<<i;popi=i;popt=180;beep(990,6000);save();}}

static SDL_Texture*load(const char*p,int w,int h){
    void*m=malloc(w*h*4);FILE*f=fopen(p,"rb");
    if(!f||!m||fread(m,4,w*h,f)!=(size_t)(w*h)){SDL_Log("gagal baca %s",p);exit(1);}
    fclose(f);
    SDL_Texture*t=SDL_CreateTexture(R,SDL_PIXELFORMAT_ABGR8888,SDL_TEXTUREACCESS_STATIC,w,h);
    SDL_UpdateTexture(t,NULL,m,w*4);SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND);free(m);return t;
}
static void text(int x,int y,const char*s,int hi){
    SDL_SetTextureColorMod(font,255,hi?210:255,hi?60:255);
    for(;*s;s++,x+=9){int c=*s-32;SDL_Rect a={c%16*16,c/16*18,12,18},b={x,y,12,18};SDL_RenderCopy(R,font,&a,&b);}
}
static void box(int x,int y,int w,int h,int r,int g,int b,int a){
    SDL_Rect q={x,y,w,h};SDL_SetRenderDrawColor(R,r,g,b,a);SDL_RenderFillRect(R,&q);
}
static void spr(int i,float x,float y,int s){
    SDL_Rect a={i%10*48,i/10*48,48,48},b={(int)((x-px)/cfg.zoom)+240,(int)((y-py)/cfg.zoom)+136,s/cfg.zoom,s/cfg.zoom};if(b.w<3)b.w=b.h=3;b.x-=b.w/2;b.y-=b.h/2;SDL_RenderCopy(R,atlas,&a,&b);
}
static void small(int i,float x,float y){
    SDL_Rect a={i*16,96,16,16},b={(int)((x-px)/cfg.zoom)+240,(int)((y-py)/cfg.zoom)+136,16/cfg.zoom,16/cfg.zoom};if(b.w<2)b.w=b.h=2;b.x-=b.w/2;b.y-=b.h/2;SDL_RenderCopy(R,atlas,&a,&b);
}
static void start(void){
    SDL_memset(en,0,sizeof en);SDL_memset(bu,0,sizeof bu);SDL_memset(gem,0,sizeof gem);
    px=py=0;level=1;xp=kills=frame=cool=0;multi=1;
    maxhp=hero==1?120:100;hp=maxhp;spd=hero==2?2.3f:2.0f;dmg=10;rate=hero==0?27:30;st=PLAY;
}
static void spawn(int boss){
    for(int i=0;i<NE;i++)if(!en[i].on){
        float a=(rand()%628)/100.f;int t=boss?4:rand()%(frame<3600?2:4);
        en[i]=(Obj){px+cosf(a)*(290+cfg.zoom*30),py+sinf(a)*(290+cfg.zoom*30),0,0,boss?600:10+t*8+frame/600,1,t};return;
    }
}
static void shoot(void){
    int best=-1;float bd=240*240;
    for(int i=0;i<NE;i++)if(en[i].on){float x=en[i].x-px,y=en[i].y-py,d=x*x+y*y;if(d<bd){bd=d;best=i;}}
    if(best<0)return;
    float a=atan2f(en[best].y-py,en[best].x-px);int n=multi;
    for(int i=0;i<NB&&n;i++)if(!bu[i].on){
        float q=a+(n-(multi+1)/2.f)*.18f;bu[i]=(Obj){px,py,cosf(q)*6,sinf(q)*6,0,1,50};n--;
    }
}
static void update(float mx,float my){
    float l=sqrtf(mx*mx+my*my);if(l>1){mx/=l;my/=l;}
    px+=mx*spd;py+=my*spd;frame++;
    /* wave: jeda spawn turun pelan, jumlah dibatasi */
    int gap=50-frame/600*3;if(gap<18)gap=18;
    int alive=0;for(int i=0;i<NE;i++)alive+=en[i].on;
    if(frame%gap==0&&alive<15+frame/360&&alive<NE)spawn(0);
    if(frame%7200==0)spawn(1);
    if(++cool>=rate){cool=0;shoot();}
    for(int i=0;i<NE;i++)if(en[i].on){
        Obj*e=&en[i];float x=px-e->x,y=py-e->y,d=sqrtf(x*x+y*y)+.01f,v=e->t==4?.8f:.7f+e->t*.15f;
        e->x+=x/d*v;e->y+=y/d*v;
        if(d<(e->t==4?36:18))if(!god)hp-=e->t==4?.5f:.15f;
    }
    for(int i=0;i<NB;i++)if(bu[i].on){
        Obj*b=&bu[i];b->x+=b->vx;b->y+=b->vy;if(--b->t<=0)b->on=0;
        for(int j=0;j<NE&&b->on;j++)if(en[j].on){
            float x=en[j].x-b->x,y=en[j].y-b->y,r=en[j].t==4?32:14;
            if(x*x+y*y<r*r){
            b->on=0;en[j].hp-=dmg;beep(440,500);
                if(en[j].hp<=0){en[j].on=0;kills++;beep(150,1500);if(en[j].t==4)unlock(4);
                    for(int k=0;k<NG;k++)if(!gem[k].on){gem[k]=(Obj){en[j].x,en[j].y,0,0,0,1,0};break;}
                }
            }
        }
    }
    for(int i=0;i<NG;i++)if(gem[i].on){
        float x=px-gem[i].x,y=py-gem[i].y,d=sqrtf(x*x+y*y)+.01f;
        if(d<50){gem[i].x+=x/d*4;gem[i].y+=y/d*4;}
        if(d<12){gem[i].on=0;xp++;beep(880,700);}
    }
    if(kills>0)unlock(0);
    if(kills>=100)unlock(1);
    if(kills>=500)unlock(2);
    if(level>=10)unlock(3);
    if(frame>=60*300)unlock(5);
    if(frame>=60*600&&hp>0)unlock(6);
    if(!cfg.nolevel&&xp>=4+level*2){xp=0;level++;sel=0;st=LEVEL;beep(660,8000);}
    if(hp<=0||frame>=60*600){st=OVER;}
}
static void list(const char*title,const char**item,int n){
    text(240-(int)SDL_strlen(title)*9/2,55,title,0);
    for(int i=0;i<n;i++){
        int y=84+i*25;box(110,y-3,260,23,sel==i?90:30,20,sel==i?110:40,220);
        text(125,y,sel==i?">":" ",1);text(145,y,item[i],sel==i);
    }
    text(150,245,"D-Pad pilih  X ok  O balik",0);
}
static const char*menu[]={"Mulai","Mode","Pengaturan","Achievement","Dev Xemzz","Keluar"},*dev[]={"God mode","Naik level","Panggil boss","Bunuh semua","Buka achievement"},*heroes[]={"Mage","Warrior","Rogue"},
    *stages[]={"Dark Forest","Forgotten Crypt","Sand Temple"},*up[]={"Damage +5","Tembak lebih cepat","Peluru +1"};

static void press(int b){
    int n=st==MENU?6:st==OPT?4:st==DEV?5:st==PAUSE?4:3;
    if(st==OPT&&(b==SDL_CONTROLLER_BUTTON_DPAD_LEFT||b==SDL_CONTROLLER_BUTTON_DPAD_RIGHT||b==SDL_CONTROLLER_BUTTON_A)){
        int d=b==SDL_CONTROLLER_BUTTON_DPAD_LEFT?-1:1;
        if(sel==0)cfg.zoom=(cfg.zoom+d+9)%10+1;else if(sel==1)cfg.fps60^=1;else if(sel==2)cfg.sound^=1;else cfg.map^=1;
        save();return;
    }
    if(b==SDL_CONTROLLER_BUTTON_DPAD_UP)sel=(sel+n-1)%n;
    if(b==SDL_CONTROLLER_BUTTON_DPAD_DOWN)sel=(sel+1)%n;
    if(b==SDL_CONTROLLER_BUTTON_START){if(st==PLAY){st=PAUSE;sel=0;}else if(st==PAUSE)st=PLAY;}
    if(b==SDL_CONTROLLER_BUTTON_B){
        if(st==OPT||st==DEV){st=back;sel=0;}else if(st==ACH)st=MENU,sel=0;else if(st==HERO)st=MENU,sel=0;else if(st==STAGE)st=HERO,sel=hero;else if(st==PAUSE)st=PLAY;
    }
    if(b!=SDL_CONTROLLER_BUTTON_A)return;
    switch(st){
    case MENU:back=MENU;
        if(sel==0)st=HERO;else if(sel==1){cfg.nolevel^=1;save();return;}else if(sel==2)st=OPT;else if(sel==3)st=ACH;else if(sel==4)st=DEV;else quit=1;
        sel=0;break;
    case DEV:
        if(sel==0)god^=1;else if(sel==1)level++;else if(sel==2){if(back==PAUSE)spawn(1);}else if(sel==3){for(int i=0;i<NE;i++)en[i].on=0;}else{cfg.ach=127;save();}
        break;
    case HERO:hero=sel;st=STAGE;sel=0;break;
    case STAGE:stage=sel;start();break;
    case PAUSE:back=PAUSE;
        st=sel==0?PLAY:sel==1?OPT:sel==2?DEV:MENU;sel=0;break;
    case LEVEL:
        if(sel==0)dmg+=5;else if(sel==1){if(rate>10)rate-=3;}else if(multi<5)multi++;
        hp+=15;if(hp>maxhp)hp=maxhp;st=PLAY;break;
    case OVER:st=MENU;sel=0;break;
    }
}
static void draw(void){
    int game=st>=PLAY||((st==OPT||st==DEV)&&back==PAUSE);
    int g=game?stage:0,T=256/cfg.zoom,ox=((int)(px/cfg.zoom)%T+T)%T,oy=((int)(py/cfg.zoom)%T+T)%T;
    for(int y=-oy;y<272;y+=T)for(int x=-ox;x<480;x+=T){SDL_Rect r={x,y,T,T};SDL_RenderCopy(R,ground[g],NULL,&r);}
    if(game){
        for(int i=0;i<NG;i++)if(gem[i].on)small(1,gem[i].x,gem[i].y);
        static const int id[]={6,8,10,12,14};
        for(int i=0;i<NE;i++)if(en[i].on)spr(id[en[i].t]+(frame/15&1),en[i].x,en[i].y,en[i].t==4?80:36);
        for(int i=0;i<NB;i++)if(bu[i].on)small(0,bu[i].x,bu[i].y);
        spr(hero*2+(frame/12&1),px,py,40);
        char s[64];int sec=frame/60;
        box(8,8,104,8,40,0,0,255);if(hp>0)box(10,10,(int)(hp/maxhp*100),4,220,40,40,255);
        box(0,0,480*xp/(4+level*2),3,60,160,255,255);
        if(cfg.nolevel)snprintf(s,sizeof s,"%02d:%02d  Kill %d",sec/60,sec%60,kills);
        else snprintf(s,sizeof s,"Lv %d  %02d:%02d  Kill %d",level,sec/60,sec%60,kills);
        text(250,8,s,0);
        if(cfg.map){
            box(396,192,76,76,0,0,0,160);box(433,229,3,3,80,255,80,255);
            for(int i=0;i<NE;i++)if(en[i].on){int x=(en[i].x-px)/40,y=(en[i].y-py)/40;if(abs(x)<36&&abs(y)<36)box(433+x,229+y,en[i].t==4?5:2,en[i].t==4?5:2,255,60,60,255);}
        }
    }
    if(st!=PLAY)box(0,0,480,272,0,0,0,150);
    if(st==MENU){list("XMZ HOLLOW",menu,6);text(230,109,cfg.nolevel?": No Level":": Normal",0);}
    if(st==OPT){
        char a[32],b[24],c[24],d[24];const char*o[]={a,b,c,d};
        snprintf(a,32,"Zoom out: < %dx >",cfg.zoom);snprintf(b,24,"60 FPS: %s",cfg.fps60?"ON":"OFF");
        snprintf(c,24,"Suara: %s",cfg.sound?"ON":"OFF");snprintf(d,24,"Minimap: %s",cfg.map?"ON":"OFF");
        list("PENGATURAN",o,4);
    }
    if(st==DEV){list("MENU DEV - Xemzz",dev,5);if(god)text(290,84,"ON",1);}
    if(st==ACH){text(180,30,"ACHIEVEMENT",0);for(int i=0;i<7;i++){text(110,60+i*25,cfg.ach>>i&1?"[X]":"[ ]",cfg.ach>>i&1);text(150,60+i*25,an[i],cfg.ach>>i&1);}}
    if(st==HERO){list("Pilih Karakter",heroes,3);SDL_Rect a={sel*96,0,48,48},b={60,120,56,56};SDL_RenderCopy(R,atlas,&a,&b);}
    if(st==STAGE)list("Pilih Map",stages,3);
    if(st==PAUSE){static const char*p[]={"Lanjut","Pengaturan","Dev Xemzz","Menu utama"};list("PAUSE",p,4);}
    if(st==LEVEL)list("LEVEL UP!",up,3);
    if(st==OVER){text(195,110,hp>0?"MENANG!":"KAMU KALAH",1);text(170,160,"Tekan X ke menu",0);}
    if(popt>0){popt--;box(130,24,220,24,60,40,0,230);text(145,27,an[popi],1);}
}
int main(int argc,char**argv){
    (void)argc;(void)argv;
    SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER|SDL_INIT_AUDIO);
    FILE*f=fopen("save.dat","rb");if(f){if(fread(&cfg,sizeof cfg,1,f)!=1)cfg.zoom=2;fclose(f);}
    if(cfg.zoom<1||cfg.zoom>10)cfg.zoom=2;
    SDL_AudioSpec au={0};au.freq=22050;au.format=AUDIO_S16SYS;au.channels=1;au.samples=512;au.callback=audio;
    SDL_AudioDeviceID dv=SDL_OpenAudioDevice(NULL,0,&au,NULL,0);SDL_PauseAudioDevice(dv,0);
    SDL_Window*w=SDL_CreateWindow("XMZ HOLLOW",0,0,480,272,SDL_WINDOW_SHOWN);
    R=SDL_CreateRenderer(w,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    SDL_SetRenderDrawBlendMode(R,SDL_BLENDMODE_BLEND);
    atlas=load("data/atlas.raw",512,256);font=load("data/font.raw",256,128);
    for(int i=0;i<3;i++){char p[24];snprintf(p,sizeof p,"data/g%d.raw",i);ground[i]=load(p,256,256);}
    SDL_GameController*c=SDL_GameControllerOpen(0);
    while(!quit){
        Uint32 t0=SDL_GetTicks();
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT)quit=1;
            if(e.type==SDL_CONTROLLERBUTTONDOWN)press(e.cbutton.button);
        }
        if(st==PLAY){
            #define B(x) SDL_GameControllerGetButton(c,SDL_CONTROLLER_BUTTON_DPAD_##x)
            float mx=B(RIGHT)-B(LEFT),my=B(DOWN)-B(UP);
            int ax=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTX),ay=SDL_GameControllerGetAxis(c,SDL_CONTROLLER_AXIS_LEFTY);
            if(abs(ax)>8000)mx=ax/32767.f;
            if(abs(ay)>8000)my=ay/32767.f;
            update(mx,my);
            if(!cfg.fps60&&st==PLAY)update(mx,my);
        }
        SDL_RenderClear(R);draw();SDL_RenderPresent(R);
        if(!cfg.fps60){Uint32 d=SDL_GetTicks()-t0;if(d<33)SDL_Delay(33-d);}
    }
    SDL_Quit();return 0;
}
