// ============================================================
//  OPENSTRIKE 3D - Complete Final Exam Project (Dev-C++)
//  3D Death Cam, Circular Scope, Radar, Avatars & Multi-Audio
//  Linker: -lopengl32 -lfreeglut -lglu32 -lwinmm
// ============================================================
#include <windows.h>
#include <mmsystem.h>
#include <GL/glut.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

#define PI 3.14159265f
#define D2R(a) ((a)*PI/180.0f)
#define MAXP 700
#define MAXBOTS 8
#define MAXHOLES 40
#define CELL 1.5f

enum { ST_MENU, ST_PLAY, ST_PAUSE, ST_END };

struct Box  { float x0,y0,z0,x1,y1,z1,r,g,b; bool glow; };
struct Bot  { float x,z,yaw,hp,cd,strafeT,strafeDir,walk,deadT,hurtT,flashT,tracerT;
              float sx,sy,sz,ex,ey,ez; bool alive; };
struct Part { float x,y,z,vx,vy,vz,life,size,r,g,b; };
struct Decal{ float x,y,z,nx,ny,nz,life; };

/* ---------------- globals ---------------- */
int   winW=1024, winH=640, savX=100, savY=60, savW=1024, savH=640;
int   mouseUIX=0, mouseUIY=0;
bool  fullscreen=false, keys[256], leftDown=false, rightDown=false;
int   state=ST_MENU;
bool  playerPolice=true;

std::vector<Box> boxes;
GLuint mapList=0;
int   curMap=0;
bool  indoor=false;
float skyR=0.55f,skyG=0.75f,skyB=0.95f, floorR=0.82f,floorG=0.72f,floorB=0.48f;
bool  dayMode=true, flashOn=false, camThird=false;

float px=0,py=0,pz=17,pvy=0,yaw=0,pitch=0,hp=100;
bool  onGround=true, moving=false;
bool  playerDead=false;
float playerDeadT=0;

int   curWeapon=0; // 0 = Pistol, 1 = Knife
int   ammo=30, reserveAmmo=90;
float reloading=0,fireT=0,recoil=0,muzzleT=0,hitMarkerT=0,hurtFlash=0,zoomAmt=0,bobPhase=0,stepT=0;

Bot   bots[MAXBOTS]; int numBots=4;
Part  parts[MAXP];   int partIdx=0;
Decal holes[MAXHOLES]; int holeIdx=0;

int   roundNo=1, wins=0, losses=0, kills=0, roundKills=0;
float roundTime=90, endTimer=0, gameClock=0, menuAng=0, cloudOffset=0;
bool  roundWon=false; const char* endMsg="";
int   lastT=0;
GLUquadric* quadric;
const char* mapNames[3]={"DUST TOWN (Desert)","URBAN STREETS (Italy)","MILITARY OUTPOST"};

float killFeedTimer=0;

float rnd(){ return rand()/(float)RAND_MAX; }
float clampf(float v,float a,float b){ return v<a?a:(v>b?b:v); }

/* ============================================================
   MULTI-CHANNEL AUDIO SYSTEM (MCI)
   ============================================================ */
void playMCI(const char* alias, const char* filepath) {
    char cmd[128];
    sprintf(cmd, "play %s from 0", alias);
    if (mciSendStringA(cmd, NULL, 0, NULL) != 0) {
        sprintf(cmd, "open \"%s\" type waveaudio alias %s", filepath, alias);
        mciSendStringA(cmd, NULL, 0, NULL);
        sprintf(cmd, "play %s from 0", alias);
        mciSendStringA(cmd, NULL, 0, NULL);
    }
}

void initAudio() {
    mciSendStringA("open \"data/shot.wav\" type waveaudio alias s_shot", NULL, 0, NULL);
    mciSendStringA("open \"data/step.wav\" type waveaudio alias s_step", NULL, 0, NULL);
    mciSendStringA("open \"data/hit.wav\" type waveaudio alias s_hit", NULL, 0, NULL);
    mciSendStringA("open \"data/hurt.wav\" type waveaudio alias s_hurt", NULL, 0, NULL);
    mciSendStringA("open \"data/kill.wav\" type waveaudio alias s_kill", NULL, 0, NULL);
    mciSendStringA("open \"data/reload.wav\" type waveaudio alias s_reload", NULL, 0, NULL);
    mciSendStringA("open \"data/click.wav\" type waveaudio alias s_click", NULL, 0, NULL);
    mciSendStringA("open \"data/win.wav\" type waveaudio alias s_win", NULL, 0, NULL);
    mciSendStringA("open \"data/lose.wav\" type waveaudio alias s_lose", NULL, 0, NULL);
}

void stopSteps() {
    mciSendStringA("stop s_step", NULL, 0, NULL);
    mciSendStringA("stop s_reload", NULL, 0, NULL);
}

void sndShot()   { playMCI("s_shot", "data/shot.wav"); }
void sndEnemy()  { playMCI("s_shot", "data/shot.wav"); }
void sndStep()   { playMCI("s_step", "data/step.wav"); }
void sndHit()    { playMCI("s_hit",  "data/hit.wav"); }
void sndHurt()   { playMCI("s_hurt", "data/hurt.wav"); }
void sndKill()   { playMCI("s_kill", "data/kill.wav"); }
void sndReload() { playMCI("s_reload","data/reload.wav"); }
void sndEmpty()  { playMCI("s_click","data/click.wav"); }
void sndClick()  { playMCI("s_click","data/click.wav"); }
void sndWin()    { playMCI("s_win",  "data/win.wav"); }
void sndLose()   { playMCI("s_lose", "data/lose.wav"); }

/* ============================================================
   GEOMETRY HELPERS & PROPS
   ============================================================ */
void cube(float cx,float cy,float cz,float sx,float sy,float sz,float r,float g,float b){
    glPushMatrix(); glTranslatef(cx,cy,cz); glScalef(sx,sy,sz);
    glColor3f(r,g,b); glutSolidCube(1.0); glPopMatrix();
}
void cyl(float x,float y,float z,float rad,float len,float r,float g,float b){
    glPushMatrix(); glTranslatef(x,y,z); glRotatef(180,0,1,0);
    glColor3f(r,g,b); gluCylinder(quadric,rad,rad,len,10,1); glPopMatrix();
}
void faceQuad(float ox,float oy,float oz,float ax,float ay,float az,float bx,float by,float bz,
              float nx,float ny,float nz,float r,float g,float b){
    float la=sqrtf(ax*ax+ay*ay+az*az), lb=sqrtf(bx*bx+by*by+bz*bz);
    int na=(int)ceilf(la/CELL), nb=(int)ceilf(lb/CELL); if(na<1)na=1; if(nb<1)nb=1;
    glNormal3f(nx,ny,nz);
    glBegin(GL_QUADS);
    for(int i=0;i<na;i++) for(int j=0;j<nb;j++){
        float s=((i+j)&1)?0.92f:1.0f; glColor3f(r*s,g*s,b*s);
        float u0=(float)i/na,u1=(float)(i+1)/na,v0=(float)j/nb,v1=(float)(j+1)/nb;
        glVertex3f(ox+ax*u0+bx*v0, oy+ay*u0+by*v0, oz+az*u0+bz*v0);
        glVertex3f(ox+ax*u1+bx*v0, oy+ay*u1+by*v0, oz+az*u1+bz*v0);
        glVertex3f(ox+ax*u1+bx*v1, oy+ay*u1+by*v1, oz+az*u1+bz*v1);
        glVertex3f(ox+ax*u0+bx*v1, oy+ay*u0+by*v1, oz+az*u0+bz*v1);
    }
    glEnd();
}
void drawBox(const Box& k){
    float dx=k.x1-k.x0, dy=k.y1-k.y0, dz=k.z1-k.z0;
    if(k.glow){ GLfloat em[4]={k.r*0.9f,k.g*0.9f,k.b*0.9f,1}; glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,em); }
    faceQuad(k.x0,k.y0,k.z0, 0,0,dz, 0,dy,0, -1,0,0, k.r,k.g,k.b);
    faceQuad(k.x1,k.y0,k.z0, 0,0,dz, 0,dy,0,  1,0,0, k.r,k.g,k.b);
    faceQuad(k.x0,k.y0,k.z0, dx,0,0, 0,0,dz,  0,-1,0, k.r,k.g,k.b);
    faceQuad(k.x0,k.y1,k.z0, dx,0,0, 0,0,dz,  0,1,0, k.r,k.g,k.b);
    faceQuad(k.x0,k.y0,k.z0, dx,0,0, 0,dy,0,  0,0,-1, k.r,k.g,k.b);
    faceQuad(k.x0,k.y0,k.z1, dx,0,0, 0,dy,0,  0,0,1, k.r,k.g,k.b);
    if(k.glow){ GLfloat z4[4]={0,0,0,1}; glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,z4); }
}

void drawBlobShadow(float x, float y, float z, float rad) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.40f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex3f(x, y + 0.02f, z);
    for (int i = 0; i <= 16; i++) {
        float a = i * 2.0f * PI / 16.0f;
        glVertex3f(x + cosf(a) * rad, y + 0.02f, z + sinf(a) * rad);
    }
    glEnd();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawSkyAndClouds() {
    if (indoor) return;
    glDisable(GL_LIGHTING);
    glPushMatrix();
    if (dayMode) {
        glTranslatef(35.0f, 40.0f, -45.0f);
        glColor3f(1.0f, 0.95f, 0.5f);
        glutSolidSphere(3.5, 16, 16);
    } else {
        glTranslatef(30.0f, 38.0f, -40.0f);
        glColor3f(0.85f, 0.9f, 1.0f);
        glutSolidSphere(2.5, 16, 16);
    }
    glPopMatrix();

    glColor4f(1, 1, 1, dayMode ? 0.85f : 0.35f);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (int i = -2; i <= 2; i++) {
        float cx = fmodf(cloudOffset + i * 25.0f + 100.0f, 120.0f) - 60.0f;
        float cz = (float)(i * 18);
        cube(cx, 22.0f, cz, 12.0f, 1.8f, 7.0f, 0.95f, 0.95f, 0.98f);
        cube(cx + 3.0f, 23.2f, cz + 1.0f, 7.0f, 1.6f, 5.0f, 1.0f, 1.0f, 1.0f);
    }
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawBulletHoles() {
    glDisable(GL_LIGHTING);
    for (int i = 0; i < MAXHOLES; i++) {
        Decal& d = holes[i];
        if (d.life <= 0) continue;
        glPushMatrix();
        glTranslatef(d.x + d.nx * 0.02f, d.y + d.ny * 0.02f, d.z + d.nz * 0.02f);
        glColor3f(0.12f, 0.12f, 0.14f);
        glutSolidCube(0.08f);
        glPopMatrix();
    }
    glEnable(GL_LIGHTING);
}

void addBulletHole(float x, float y, float z, float nx, float ny, float nz) {
    Decal& d = holes[holeIdx];
    holeIdx = (holeIdx + 1) % MAXHOLES;
    d.x = x; d.y = y; d.z = z;
    d.nx = nx; d.ny = ny; d.nz = nz;
    d.life = 15.0f;
}

/* ============================================================
   MAP BUILDER
   ============================================================ */
void addBox(float x0,float y0,float z0,float x1,float y1,float z1,float r,float g,float b,bool glow=false){
    Box k={x0,y0,z0,x1,y1,z1,r,g,b,glow}; boxes.push_back(k);
}
void crate(float cx,float cz,float sx,float sz,float h,float r,float g,float b){
    addBox(cx-sx/2,0,cz-sz/2,cx+sx/2,h,cz+sz/2,r,g,b);
}
void addTree(float x, float z, bool palm) {
    if (palm) {
        addBox(x - 0.2f, 0, z - 0.2f, x + 0.2f, 4.5f, z + 0.2f, 0.55f, 0.38f, 0.22f);
        addBox(x - 1.8f, 4.2f, z - 0.5f, x + 1.8f, 4.7f, z + 0.5f, 0.22f, 0.55f, 0.18f);
        addBox(x - 0.5f, 4.2f, z - 1.8f, x + 0.5f, 4.7f, z + 1.8f, 0.20f, 0.50f, 0.15f);
        addBox(x - 1.2f, 4.5f, z - 1.2f, x + 1.2f, 5.0f, z + 1.2f, 0.25f, 0.60f, 0.20f);
    } else {
        addBox(x - 0.25f, 0, z - 0.25f, x + 0.25f, 2.5f, z + 0.25f, 0.45f, 0.30f, 0.15f);
        addBox(x - 1.4f, 2.2f, z - 1.4f, x + 1.4f, 4.2f, z + 1.4f, 0.18f, 0.50f, 0.20f);
        addBox(x - 0.9f, 4.0f, z - 0.9f, x + 0.9f, 5.2f, z + 0.9f, 0.22f, 0.58f, 0.24f);
    }
}
void addBuilding(float x, float z, float sx, float sz, float h, float r, float g, float b, bool redRoof) {
    addBox(x - sx/2, 0, z - sz/2, x + sx/2, h, z - sz/2 + 0.4f, r, g, b);
    addBox(x - sx/2, 0, z - sz/2, x - sx/2 + 0.4f, h, z + sz/2, r, g, b);
    addBox(x + sx/2 - 0.4f, 0, z - sz/2, x + sx/2, h, z + sz/2, r, g, b);
    addBox(x - sx/2, 0, z + sz/2 - 0.4f, x - 0.8f, h, z + sz/2, r, g, b);
    addBox(x + 0.8f, 0, z + sz/2 - 0.4f, x + sx/2, h, z + sz/2, r, g, b);
    addBox(x - 0.8f, 2.2f, z + sz/2 - 0.4f, x + 0.8f, h, z + sz/2, r, g, b);
    addBox(x - sx/2, h, z - sz/2, x + sx/2, h + 0.3f, z + sz/2, r * 0.85f, g * 0.85f, b * 0.85f);
    if (redRoof) {
        addBox(x - sx/2 + 0.3f, h + 0.3f, z - sz/2 + 0.3f, x + sx/2 - 0.3f, h + 1.4f, z + sz/2 - 0.3f, 0.72f, 0.24f, 0.18f);
    }
}

void compileMap(){
    if(mapList==0) mapList=glGenLists(1);
    glNewList(mapList,GL_COMPILE);
    faceQuad(-24,0,-24, 48,0,0, 0,0,48, 0,1,0, floorR,floorG,floorB);
    for(size_t i=0;i<boxes.size();i++) drawBox(boxes[i]);
    glEndList();
}

void buildMap(int m){
    boxes.clear(); curMap=m; indoor=false;
    float wr,wg,wb;
    if(m==0){
        skyR=0.55f;skyG=0.75f;skyB=0.95f; floorR=0.82f;floorG=0.72f;floorB=0.48f; wr=0.78f;wg=0.66f;wb=0.42f;
    } else if(m==1){
        skyR=0.45f;skyG=0.65f;skyB=0.85f; floorR=0.42f;floorG=0.42f;floorB=0.44f; wr=0.68f;wg=0.58f;wb=0.52f;
    } else {
        skyR=0.08f;skyG=0.08f;skyB=0.18f; floorR=0.18f;floorG=0.18f;floorB=0.22f; wr=0.25f;wg=0.28f;wb=0.32f;
    }

    addBox(-24,0,-24,24,6,-23,wr,wg,wb); addBox(-24,0,23,24,6,24,wr,wg,wb);
    addBox(-24,0,-23,-23,6,23,wr,wg,wb); addBox(23,0,-23,24,6,23,wr,wg,wb);

    if(m==0){
        addBuilding(-12, -8, 8, 8, 4.2f, 0.85f, 0.72f, 0.50f, false);
        addBuilding(12, 6, 7, 7, 3.8f, 0.82f, 0.69f, 0.48f, false);
        addBox(-5,0,-4, -4,3.2f,4, 0.85f,0.72f,0.5f);
        addBox(4,0,-4, 5,3.2f,4, 0.85f,0.72f,0.5f);
        addBox(-5,3.2f,-4, 5,3.6f,4, 0.78f,0.65f,0.45f);
        addTree(-16, 8, true); addTree(15, -12, true); addTree(-4, 14, true); addTree(6, -14, true);
        crate(-10,4,2,2,1.2f,0.6f,0.42f,0.2f); crate(10,-4,2,2,1.2f,0.6f,0.42f,0.2f);
        crate(-2,-8,2.5f,2.5f,1.4f,0.5f,0.35f,0.16f); crate(3,8,2.2f,2.2f,1.2f,0.55f,0.38f,0.18f);
        addBox(-15,0,-16,-12,1.2f,-12,0.65f,0.52f,0.36f);
    }
    else if(m==1){
        addBuilding(-13, -7, 8, 9, 4.5f, 0.76f, 0.70f, 0.62f, true);
        addBuilding(13, -7, 8, 9, 4.5f, 0.72f, 0.65f, 0.58f, true);
        addBuilding(-13, 8, 7, 8, 4.0f, 0.78f, 0.68f, 0.60f, true);
        addBuilding(13, 8, 7, 8, 4.0f, 0.74f, 0.66f, 0.58f, true);
        addTree(-4, -6, false); addTree(4, -6, false); addTree(-4, 6, false); addTree(4, 6, false);
        cyl(-2,0,0,0.06f,3.5f,0.2f,0.2f,0.2f); cube(-2,3.5f,0,0.3f,0.3f,0.3f,1,0.9f,0.3f);
        cyl(2,0,0,0.06f,3.5f,0.2f,0.2f,0.2f);  cube(2,3.5f,0,0.3f,0.3f,0.3f,1,0.9f,0.3f);
        addBox(-1.5f,0,-1,1.5f,1.1f,1,0.32f,0.32f,0.35f);
        crate(-8,0,2.2f,2.2f,1.4f,0.48f,0.36f,0.22f); crate(8,0,2.2f,2.2f,1.4f,0.48f,0.36f,0.22f);
    }
    else {
        addBox(-4,0,-4,-3.4f,4,-3.4f,0.2f,0.22f,0.25f);
        addBox(3.4f,0,-4,4,4,-3.4f,0.2f,0.22f,0.25f);
        addBox(-4,0,3.4f,-3.4f,4,4,0.2f,0.22f,0.25f);
        addBox(3.4f,0,3.4f,4,4,4,0.2f,0.22f,0.25f);
        addBox(-4.5f,4,-4.5f,4.5f,4.3f,4.5f,0.3f,0.33f,0.36f);
        addBox(-4.5f,4.3f,-4.5f,4.5f,5.2f,-4.3f,0.15f,0.18f,0.2f);
        addBox(-4.5f,4.3f,4.3f,4.5f,5.2f,4.5f,0.15f,0.18f,0.2f);
        addBox(-16,0,-8,-10,2.6f,-3,0.15f,0.35f,0.75f);
        addBox(-16,0,3,-10,2.6f,8,0.75f,0.22f,0.18f);
        addBox(10,0,-8,16,2.6f,-3,0.20f,0.65f,0.25f);
        addBox(10,0,3,16,2.6f,8,0.75f,0.55f,0.15f);
        addBox(-3,0,-12,3,1.1f,-11,0.45f,0.45f,0.48f);
        addBox(-3,0,11,3,1.1f,12,0.45f,0.45f,0.48f);
    }
    compileMap();
}

bool blocked(float x,float y,float z,float r){
    for(size_t i=0;i<boxes.size();i++){ const Box& b=boxes[i];
        if(x+r>b.x0&&x-r<b.x1&&z+r>b.z0&&z-r<b.z1&&y<b.y1-0.45f&&y+1.7f>b.y0) return true; }
    return false;
}
float groundAt(float x,float z,float y,float r){
    float h=0;
    for(size_t i=0;i<boxes.size();i++){ const Box& b=boxes[i];
        if(x+r>b.x0&&x-r<b.x1&&z+r>b.z0&&z-r<b.z1&&b.y1<=y+0.5f&&b.y1>h) h=b.y1; }
    return h;
}
float rayAABB(float ox,float oy,float oz,float dx,float dy,float dz,
              float x0,float y0,float z0,float x1,float y1,float z1, float& nx, float& ny, float& nz){
    float lo[3]={x0,y0,z0}, hi[3]={x1,y1,z1}, o[3]={ox,oy,oz}, d[3]={dx,dy,dz};
    float tmin=0, tmax=1e9f; int hitNormAxis=-1; float hitNormSign=1;
    for(int i=0;i<3;i++){
        if(fabsf(d[i])<1e-8f){ if(o[i]<lo[i]||o[i]>hi[i]) return -1; }
        else {
            float s=(d[i]>0)?-1.0f:1.0f;
            float t1=(lo[i]-o[i])/d[i], t2=(hi[i]-o[i])/d[i];
            if(t1>t2){float t=t1;t1=t2;t2=t; s=-s;}
            if(t1>tmin){ tmin=t1; hitNormAxis=i; hitNormSign=s; }
            if(t2<tmax) tmax=t2;
            if(tmin>tmax) return -1;
        }
    }
    nx=ny=nz=0;
    if(hitNormAxis==0) nx=hitNormSign;
    else if(hitNormAxis==1) ny=hitNormSign;
    else if(hitNormAxis==2) nz=hitNormSign;
    return tmin;
}

float castWorld(float ox,float oy,float oz,float dx,float dy,float dz,float maxT, float* rnx=NULL, float* rny=NULL, float* rnz=NULL){
    float best=maxT; float bx=0,by=0,bz=0;
    for(size_t i=0;i<boxes.size();i++){ const Box& b=boxes[i];
        float nx,ny,nz;
        float t=rayAABB(ox,oy,oz,dx,dy,dz,b.x0,b.y0,b.z0,b.x1,b.y1,b.z1,nx,ny,nz);
        if(t>=0&&t<best){ best=t; bx=nx; by=ny; bz=nz; } }
    if(rnx) *rnx=bx; if(rny) *rny=by; if(rnz) *rnz=bz;
    return best;
}

void spawnParts(float x,float y,float z,int n,float r,float g,float b,float spd){
    for(int i=0;i<n;i++){ Part& p=parts[partIdx]; partIdx=(partIdx+1)%MAXP;
        p.x=x;p.y=y;p.z=z; p.vx=(rnd()-0.5f)*spd; p.vy=rnd()*spd*0.9f; p.vz=(rnd()-0.5f)*spd;
        p.life=0.5f+rnd()*0.8f; p.size=0.04f+rnd()*0.07f;
        float j=0.7f+rnd()*0.3f; p.r=r*j;p.g=g*j;p.b=b*j; }
}
void updateParts(float dt){
    for(int i=0;i<MAXP;i++){ Part& p=parts[i]; if(p.life<=0) continue;
        p.life-=dt; p.vy-=12*dt; p.x+=p.vx*dt; p.y+=p.vy*dt; p.z+=p.vz*dt;
        if(p.y<0.03f){ p.y=0.03f; p.vy=0; p.vx*=0.6f; p.vz*=0.6f; } }
    for(int i=0;i<MAXHOLES;i++) if(holes[i].life>0) holes[i].life-=dt;
}

/* ============================================================
   LIGHTING (PRESENT THIS TO TEACHER)
   ============================================================ */
void initLighting(){
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE);
    GLfloat spec[4]={0.15f,0.15f,0.15f,1}; glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,spec);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,16);
    glShadeModel(GL_SMOOTH);
}

void updateRoomLight(){
    GLfloat gAmb[4], amb[4], dif[4], spc[4], pos[4];
    if(dayMode){ gAmb[0]=gAmb[1]=gAmb[2]=0.33f; dif[0]=1;dif[1]=0.96f;dif[2]=0.86f; amb[0]=amb[1]=amb[2]=0.15f; spc[0]=spc[1]=spc[2]=0.4f; }
    else       { gAmb[0]=0.06f;gAmb[1]=0.06f;gAmb[2]=0.11f; dif[0]=0.12f;dif[1]=0.15f;dif[2]=0.34f; amb[0]=amb[1]=amb[2]=0.03f; spc[0]=spc[1]=spc[2]=0.1f; }
    gAmb[3]=amb[3]=dif[3]=spc[3]=1;
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT,gAmb);
    glLightfv(GL_LIGHT0,GL_AMBIENT,amb); glLightfv(GL_LIGHT0,GL_DIFFUSE,dif); glLightfv(GL_LIGHT0,GL_SPECULAR,spc);
    if(indoor){ pos[0]=0;pos[1]=7.5f;pos[2]=0;pos[3]=1;
        glLightf(GL_LIGHT0,GL_CONSTANT_ATTENUATION,1.0f); glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,0.03f); glLightf(GL_LIGHT0,GL_QUADRATIC_ATTENUATION,0.002f);
    } else { pos[0]=0.4f;pos[1]=1;pos[2]=0.3f;pos[3]=0;
        glLightf(GL_LIGHT0,GL_CONSTANT_ATTENUATION,1.0f); glLightf(GL_LIGHT0,GL_LINEAR_ATTENUATION,0); glLightf(GL_LIGHT0,GL_QUADRATIC_ATTENUATION,0);
    }
    glLightfv(GL_LIGHT0,GL_POSITION,pos);
    glEnable(GL_LIGHT0);
}

void updateFlashlight(bool active,float ex,float ey,float ez,float dx,float dy,float dz){
    if(!active||!flashOn){ glDisable(GL_LIGHT1); return; }
    GLfloat pos[4]={ex,ey,ez,1}, dir[3]={dx,dy,dz};
    GLfloat dif[4]={1,1,0.85f,1}, amb[4]={0,0,0,1}, spc[4]={0.6f,0.6f,0.5f,1};
    glLightfv(GL_LIGHT1,GL_POSITION,pos);       glLightfv(GL_LIGHT1,GL_SPOT_DIRECTION,dir);
    glLightf (GL_LIGHT1,GL_SPOT_CUTOFF,24.0f);  glLightf (GL_LIGHT1,GL_SPOT_EXPONENT,12.0f);
    glLightfv(GL_LIGHT1,GL_AMBIENT,amb); glLightfv(GL_LIGHT1,GL_DIFFUSE,dif); glLightfv(GL_LIGHT1,GL_SPECULAR,spc);
    glLightf (GL_LIGHT1,GL_CONSTANT_ATTENUATION,0.6f); glLightf(GL_LIGHT1,GL_LINEAR_ATTENUATION,0.05f); glLightf(GL_LIGHT1,GL_QUADRATIC_ATTENUATION,0.002f);
    glEnable(GL_LIGHT1);
}

void setupFogAndClear(){
    float c[4];
    if(dayMode){ c[0]=skyR;c[1]=skyG;c[2]=skyB; } else { c[0]=skyR*0.06f;c[1]=skyG*0.06f;c[2]=skyB*0.12f; }
    c[3]=1;
    glClearColor(c[0],c[1],c[2],1);
    glEnable(GL_FOG); glFogi(GL_FOG_MODE,GL_LINEAR); glFogfv(GL_FOG_COLOR,c);
    glFogf(GL_FOG_START,dayMode?28.0f:10.0f); glFogf(GL_FOG_END,dayMode?90.0f:52.0f);
}

/* ============================================================
   CHARACTERS & WEAPONS
   ============================================================ */
void drawCharacter(float x,float y,float z,float yawDeg,bool police,float walk,bool dead,float deadT,float hurt,bool flash){
    if (!dead) drawBlobShadow(x, 0, z, 0.45f);

    glPushMatrix();
    glTranslatef(x,y,z); glRotatef(-yawDeg,0,1,0);
    if(dead){ float a=deadT*240.0f; if(a>90)a=90; glRotatef(a,1,0,0); }
    float sr,sg,sb,pr,pg,pb;
    if(police){ sr=0.15f;sg=0.3f;sb=0.8f; pr=0.1f;pg=0.1f;pb=0.3f; }
    else      { sr=0.5f;sg=0.35f;sb=0.15f; pr=0.28f;pg=0.25f;pb=0.12f; }
    if(hurt>0){ sr=1;sg=0.3f;sb=0.3f; }
    float sw=dead?0:sinf(walk)*30.0f;
    glPushMatrix(); glTranslatef(-0.14f,0.75f,0); glRotatef(sw,1,0,0);  cube(0,-0.375f,0,0.22f,0.75f,0.25f,pr,pg,pb); glPopMatrix();
    glPushMatrix(); glTranslatef(0.14f,0.75f,0);  glRotatef(-sw,1,0,0); cube(0,-0.375f,0,0.22f,0.75f,0.25f,pr,pg,pb); glPopMatrix();
    cube(0,1.125f,0,0.55f,0.75f,0.3f,sr,sg,sb);
    cube(0,1.72f,0,0.4f,0.4f,0.4f,0.92f,0.72f,0.55f);
    if(police){
        cube(0,1.95f,0,0.44f,0.12f,0.44f,0.05f,0.08f,0.25f);
        cube(0,1.9f,-0.27f,0.44f,0.04f,0.14f,0.02f,0.03f,0.1f);
        cube(0.12f,1.3f,-0.16f,0.08f,0.08f,0.02f,1,0.85f,0.2f);
    } else {
        cube(0,1.74f,0,0.43f,0.43f,0.43f,0.08f,0.08f,0.08f);
        cube(0,1.78f,-0.215f,0.36f,0.07f,0.02f,0.9f,0.85f,0.8f);
        cube(0,1.93f,0,0.45f,0.07f,0.45f,0.8f,0.1f,0.1f);
    }
    cube(-0.3f,1.3f,-0.25f,0.16f,0.16f,0.55f,sr,sg,sb);
    cube( 0.3f,1.3f,-0.25f,0.16f,0.16f,0.55f,sr,sg,sb);
    cube(0.1f,1.28f,-0.6f,0.09f,0.14f,0.7f,0.12f,0.12f,0.12f);
    cyl(0.1f,1.3f,-0.95f,0.025f,0.3f,0.05f,0.05f,0.05f);
    if(flash){ glDisable(GL_LIGHTING); cube(0.1f,1.3f,-1.35f,0.2f,0.2f,0.2f,1,0.9f,0.3f); glEnable(GL_LIGHTING); }
    glPopMatrix();
}

void drawGunModel(){
    float sr,sg,sb; if(playerPolice){sr=0.15f;sg=0.3f;sb=0.8f;} else {sr=0.5f;sg=0.35f;sb=0.15f;}
    cube(0,0.04f,-0.25f,0.075f,0.06f,0.55f,0.35f,0.35f,0.38f);
    cube(0,-0.02f,-0.22f,0.07f,0.07f,0.48f,0.12f,0.12f,0.13f);
    cube(0,-0.12f,0.05f,0.065f,0.16f,0.12f,0.08f,0.08f,0.08f);
    cyl(0,0.045f,-0.52f,0.022f,0.35f,0.05f,0.05f,0.05f);
    glDisable(GL_LIGHTING);
    cube(0,0.08f,-0.50f,0.015f,0.02f,0.02f,0.1f,1.0f,0.2f);
    glEnable(GL_LIGHTING);
    cube(0.12f,-0.12f,0.18f,0.09f,0.10f,0.32f,sr,sg,sb);
    cube(0.08f,-0.08f,0.02f,0.07f,0.07f,0.10f,0.92f,0.72f,0.55f);
    cube(-0.10f,-0.14f,0.05f,0.09f,0.09f,0.65f,sr,sg,sb);
    cube(-0.08f,-0.10f,-0.30f,0.07f,0.07f,0.10f,0.92f,0.72f,0.55f);
    if(muzzleT>0){
        glDisable(GL_LIGHTING);
        cube(0,0.045f,-0.92f,0.16f,0.16f,0.14f,1,0.9f,0.2f);
        cube(0,0.045f,-1.02f,0.08f,0.08f,0.10f,1,1,0.8f);
        glEnable(GL_LIGHTING);
    }
}

void drawKnifeModel(){
    float sr,sg,sb; if(playerPolice){sr=0.15f;sg=0.3f;sb=0.8f;} else {sr=0.5f;sg=0.35f;sb=0.15f;}
    cube(0,-0.05f,-0.12f,0.05f,0.06f,0.25f,0.1f,0.1f,0.12f);
    cube(0,-0.05f,-0.26f,0.08f,0.09f,0.03f,0.2f,0.2f,0.22f);
    cube(0,-0.04f,-0.42f,0.02f,0.07f,0.30f,0.85f,0.88f,0.92f);
    glDisable(GL_LIGHTING);
    cube(0,-0.07f,-0.42f,0.022f,0.015f,0.28f,1,1,1);
    glEnable(GL_LIGHTING);
    cube(0.12f,-0.12f,0.15f,0.09f,0.10f,0.35f,sr,sg,sb);
    cube(0.06f,-0.06f,-0.05f,0.08f,0.08f,0.10f,0.92f,0.72f,0.55f);
}

/* ============================================================
   GAMEPLAY LOGIC
   ============================================================ */
void spawnBots(){
    memset(bots,0,sizeof(bots));
    for(int i=0;i<numBots;i++){ Bot& b=bots[i];
        for(int t=0;t<300;t++){
            b.x=rnd()*34-17; b.z=-17+rnd()*13;
            if(blocked(b.x,0,b.z,0.8f)) continue;
            bool ok=true; for(int j=0;j<i;j++){ float dx=bots[j].x-b.x,dz=bots[j].z-b.z; if(dx*dx+dz*dz<4) ok=false; }
            if(ok) break; }
        b.hp=100; b.alive=true; b.cd=1+rnd(); b.yaw=rnd()*360; b.strafeDir=1;
    }
}
void startRound(){
    stopSteps();
    px=0;py=0;pz=17;pvy=0;yaw=0;pitch=0;hp=100;ammo=30;reserveAmmo=90;reloading=0;
    playerDead=false; playerDeadT=0; moving=false; leftDown=false; rightDown=false;
    numBots=3+roundNo; if(numBots>MAXBOTS) numBots=MAXBOTS;
    spawnBots(); memset(parts,0,sizeof(parts)); memset(holes,0,sizeof(holes));
    roundTime=90; roundKills=0; state=ST_PLAY; hurtFlash=0; zoomAmt=0;
    glutSetCursor(GLUT_CURSOR_NONE); glutWarpPointer(winW/2,winH/2);
}
void beginGame(){ roundNo=1;wins=0;losses=0;kills=0; startRound(); }
void changeMap(int m){ buildMap(m); dayMode=(m!=2); if(state==ST_MENU) spawnBots(); else startRound(); }

void endRound(bool won,const char* msg){
    stopSteps(); // IMMEDIATELY stop footstep audio
    moving=false; leftDown=false; rightDown=false; zoomAmt=0;
    state=ST_END; endTimer=4; roundWon=won; endMsg=msg;
    if(won){ wins++; sndWin(); } else { losses++; sndLose(); }
}

void startReload(){
    if(curWeapon==1||state!=ST_PLAY||reloading>0||ammo>=30||reserveAmmo<=0) return;
    reloading=1.6f; sndReload();
}
void lookDir(float& dx,float& dy,float& dz){
    float yr=D2R(yaw),pr=D2R(pitch); dx=cosf(pr)*sinf(yr); dy=sinf(pr); dz=-cosf(pr)*cosf(yr);
}

void playerFire(){
    if (curWeapon == 1) {
        fireT = 0.35f; recoil = 1.4f;
        sndShot();
        float ex=px,ey=py+1.6f,ez=pz;
        for(int i=0;i<numBots;i++){ Bot& b=bots[i]; if(!b.alive) continue;
            float dist = sqrtf((b.x-ex)*(b.x-ex) + (b.z-ez)*(b.z-ez));
            if (dist < 2.8f) {
                b.hp -= 90.0f; b.hurtT = 0.2f; hitMarkerT = 0.2f;
                spawnParts(b.x, 1.4f, b.z, 30, 0.85f, 0.02f, 0.02f, 4.0f); sndHit();
                if(b.hp <= 0){ b.alive=false; b.deadT=0; kills++; roundKills++; killFeedTimer=2.8f;
                    spawnParts(b.x,1.0f,b.z,45,0.80f,0.02f,0.02f,5.5f); sndKill(); }
                return;
            }
        }
        return;
    }

    bool zoomed=zoomAmt>0.5f;
    ammo--; fireT=zoomed?0.38f:0.11f; recoil=1; muzzleT=0.06f;
    pitch+=zoomed?0.2f:0.6f; if(pitch>89)pitch=89;
    sndShot();
    float dx,dy,dz; lookDir(dx,dy,dz);
    float ex=px,ey=py+1.6f,ez=pz;
    float rnx=0,rny=0,rnz=0;
    float tw=castWorld(ex,ey,ez,dx,dy,dz,150,&rnx,&rny,&rnz), bestT=tw; int hb=-1; bool head=false;
    for(int i=0;i<numBots;i++){ Bot& b=bots[i]; if(!b.alive) continue;
        float nx,ny,nz;
        float th=rayAABB(ex,ey,ez,dx,dy,dz,b.x-0.25f,1.5f,b.z-0.25f,b.x+0.25f,1.95f,b.z+0.25f,nx,ny,nz);
        float tb=rayAABB(ex,ey,ez,dx,dy,dz,b.x-0.38f,0.0f,b.z-0.3f,b.x+0.38f,1.5f,b.z+0.3f,nx,ny,nz);
        if(th>=0&&th<bestT){bestT=th;hb=i;head=true;}
        if(tb>=0&&tb<bestT){bestT=tb;hb=i;head=false;} }
    float hx=ex+dx*bestT,hy=ey+dy*bestT,hz=ez+dz*bestT;
    if(hb>=0){ Bot& b=bots[hb];
        float dmg=head?100.0f:34.0f; if(zoomed) dmg*=2;
        b.hp-=dmg; b.hurtT=0.15f; hitMarkerT=0.18f;
        spawnParts(hx,hy,hz,head?40:22,0.85f,0.02f,0.02f,4.5f); sndHit();
        if(b.hp<=0){ b.alive=false; b.deadT=0; kills++; roundKills++;
            killFeedTimer=2.8f;
            spawnParts(b.x,1.0f,b.z,45,0.80f,0.02f,0.02f,5.5f); sndKill(); }
    } else if(tw<150){
        spawnParts(hx,hy,hz,7,1,0.9f,0.5f,3.0f);
        addBulletHole(hx,hy,hz,rnx,rny,rnz);
    }
}

void updateBots(float dt){
    float accBase=0.28f+0.03f*roundNo; if(accBase>0.6f) accBase=0.6f;
    for(int i=0;i<numBots;i++){ Bot& b=bots[i];
        if(!b.alive){ b.deadT+=dt; continue; }
        b.hurtT-=dt; b.flashT-=dt; b.tracerT-=dt; b.cd-=dt;
        float dx=px-b.x, dz=pz-b.z, dist=sqrtf(dx*dx+dz*dz); if(dist<0.1f) dist=0.1f;
        b.yaw=atan2f(dx,-dz)*180.0f/PI;
        float ox=b.x,oy=1.5f,oz=b.z, ddx=px-ox, ddy=py+1.4f-oy, ddz=pz-oz;
        float d3=sqrtf(ddx*ddx+ddy*ddy+ddz*ddz); if(d3<0.1f) d3=0.1f;
        bool los=castWorld(ox,oy,oz,ddx/d3,ddy/d3,ddz/d3,d3)>=d3-0.05f;
        if(state!=ST_PLAY) continue;
        float dirx=dx/dist, dirz=dz/dist, mx=0,mz=0, spd=2.6f+0.15f*roundNo; if(spd>4) spd=4;
        if(b.strafeT>0){ b.strafeT-=dt; mx=-dirz*b.strafeDir; mz=dirx*b.strafeDir; }
        else if(dist>9||!los){ if(dist>3){ mx=dirx; mz=dirz; } }
        else if(rnd()<dt*0.8f){ b.strafeT=0.6f+rnd()*0.8f; b.strafeDir=(rnd()<0.5f)?-1.0f:1.0f; }
        bool stuck=false;
        float nx=b.x+mx*spd*dt; if(!blocked(nx,0,b.z,0.4f)) b.x=nx; else if(mx!=0) stuck=true;
        float nz=b.z+mz*spd*dt; if(!blocked(b.x,0,nz,0.4f)) b.z=nz; else if(mz!=0) stuck=true;
        if(stuck){ b.strafeT=0.7f; b.strafeDir=(rnd()<0.5f)?-1.0f:1.0f; }
        if(mx!=0||mz!=0) b.walk+=dt*spd*2.5f;
        if(los&&dist<38&&b.cd<=0){
            b.cd=0.45f+rnd()*0.6f; b.flashT=0.08f; b.tracerT=0.07f;
            float fx=sinf(D2R(b.yaw)), fz=-cosf(D2R(b.yaw));
            b.sx=b.x+fx*1.2f; b.sy=1.3f; b.sz=b.z+fz*1.2f;
            float chance=accBase-dist*0.008f; if(chance<0.1f) chance=0.1f;
            if(rnd()<chance){ b.ex=px; b.ey=py+1.2f; b.ez=pz; hp-=6+rnd()*5; hurtFlash=1; sndHurt(); }
            else { b.ex=px+(rnd()-0.5f)*2.4f; b.ey=py+0.8f+rnd()*0.8f; b.ez=pz+(rnd()-0.5f)*2.4f; if(dist<25) sndEnemy(); }
        }
    }
}

void update(float dt){
    if(state==ST_PAUSE) return;

    gameClock+=dt;
    cloudOffset+=dt*1.2f;
    updateParts(dt);
    if(killFeedTimer>0) killFeedTimer-=dt;
    if(state==ST_MENU){ menuAng+=dt*0.25f; return; }

    bool zoomed=(rightDown||keys['z']);
    zoomAmt+=((zoomed?1.0f:0.0f)-zoomAmt)*clampf(dt*12.0f,0,1);
    fireT-=dt; muzzleT-=dt; hitMarkerT-=dt; hurtFlash-=dt*1.5f; if(hurtFlash<0) hurtFlash=0;
    recoil-=dt*8; if(recoil<0) recoil=0;
    if(reloading>0){ reloading-=dt;
        if(reloading<=0){ reloading=0; int need=30-ammo; int take=need<reserveAmmo?need:reserveAmmo; ammo+=take; reserveAmmo-=take; } }

    if(state==ST_PLAY){
        roundTime-=dt;
        float yr=D2R(yaw), fx=sinf(yr),fz=-cosf(yr), rx=cosf(yr),rz=sinf(yr), mx=0,mz=0;
        if(keys['w']){mx+=fx;mz+=fz;} if(keys['s']){mx-=fx;mz-=fz;}
        if(keys['d']){mx+=rx;mz+=rz;} if(keys['a']){mx-=rx;mz-=rz;}
        float ml=sqrtf(mx*mx+mz*mz); moving=ml>0.01f;
        if(moving){ mx/=ml; mz/=ml; }
        float spd=zoomed?3.0f:6.0f;
        float nx=px+mx*spd*dt; if(!blocked(nx,py,pz,0.35f)) px=nx;
        float nz=pz+mz*spd*dt; if(!blocked(px,py,nz,0.35f)) pz=nz;
        if(keys[' ']&&onGround){ pvy=7.5f; onGround=false; }
        pvy-=22*dt; py+=pvy*dt;
        float g=groundAt(px,pz,py,0.3f);
        if(py<=g){ py=g; pvy=0; onGround=true; } else onGround=false;
        if(moving&&onGround){ bobPhase+=dt*spd*1.6f; stepT-=dt; if(stepT<=0){ sndStep(); stepT=0.38f; } }
        if(leftDown&&fireT<=0&&reloading<=0){
            if(curWeapon==1||ammo>0) playerFire();
            else { startReload(); if(reloading<=0){ sndEmpty(); fireT=0.3f; } } }
    }
    updateBots(dt);

    if(state==ST_PLAY){
        int alive=0; for(int i=0;i<numBots;i++) if(bots[i].alive) alive++;
        if(alive==0) endRound(true,"ALL ENEMIES ELIMINATED");
        else if(hp<=0){
            hp=0;
            playerDead=true; playerDeadT=0;
            spawnParts(px, py+1.0f, pz, 40, 0.85f, 0.02f, 0.02f, 5.0f);
            sndKill(); // Death audio feedback
            endRound(false,"YOU WERE KILLED");
        }
        else if(roundTime<=0){ roundTime=0; endRound(false,"TIME IS UP"); }
    } else if(state==ST_END){
        if(playerDead) playerDeadT+=dt; // Animate player falling down in 3D!
        endTimer-=dt; if(endTimer<=0){ roundNo++; startRound(); }
    }
}

/* ============================================================
   3D SCENE RENDERING
   ============================================================ */
void drawScene(){
    drawSkyAndClouds();
    glCallList(mapList);
    drawBulletHoles();
    for(int i=0;i<numBots;i++){ Bot& b=bots[i];
        drawCharacter(b.x,0,b.z,b.yaw,!playerPolice,b.walk,!b.alive,b.deadT,b.hurtT,b.flashT>0); }
    // Draw Player in 3D if in 3rd Person OR if Player just died!
    if((camThird || (state==ST_END && playerDead)) && state!=ST_MENU)
        drawCharacter(px,py,pz,yaw,playerPolice,bobPhase,playerDead,playerDeadT,hurtFlash>0.6f?1.0f:0.0f,muzzleT>0);
    glDisable(GL_LIGHTING);
    glLineWidth(2); glBegin(GL_LINES); glColor3f(1,0.9f,0.3f);
    for(int i=0;i<numBots;i++){ Bot& b=bots[i]; if(b.alive&&b.tracerT>0){ glVertex3f(b.sx,b.sy,b.sz); glVertex3f(b.ex,b.ey,b.ez);} }
    glEnd();
    for(int i=0;i<MAXP;i++){ Part& p=parts[i]; if(p.life>0) cube(p.x,p.y,p.z,p.size,p.size,p.size,p.r,p.g,p.b); }
    glEnable(GL_LIGHTING);
}

/* ============================================================
   HUD, CIRCULAR SCOPE & DASHBOARD
   ============================================================ */
void beginHUD(){
    glMatrixMode(GL_PROJECTION); glPushMatrix(); glLoadIdentity(); gluOrtho2D(0,winW,0,winH);
    glMatrixMode(GL_MODELVIEW);  glPushMatrix(); glLoadIdentity();
    glDisable(GL_LIGHTING); glDisable(GL_DEPTH_TEST); glDisable(GL_FOG);
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
}
void endHUD(){
    glDisable(GL_BLEND); glEnable(GL_DEPTH_TEST); glEnable(GL_FOG);
    glMatrixMode(GL_PROJECTION); glPopMatrix(); glMatrixMode(GL_MODELVIEW); glPopMatrix();
}
void quad2d(float x0,float y0,float x1,float y1){
    glBegin(GL_QUADS); glVertex2f(x0,y0); glVertex2f(x1,y0); glVertex2f(x1,y1); glVertex2f(x0,y1); glEnd();
}
void text(float x,float y,const char* s,void* font=GLUT_BITMAP_HELVETICA_18){
    glRasterPos2f(x,y); for(;*s;s++) glutBitmapCharacter(font,*s);
}
float textW(const char* s,void* font){ float w=0; for(;*s;s++) w+=glutBitmapWidth(font,*s); return w; }
void textC(float cx,float y,const char* s,void* font=GLUT_BITMAP_HELVETICA_18){ text(cx-textW(s,font)/2,y,s,font); }
void textR(float xr,float y,const char* s,void* font=GLUT_BITMAP_HELVETICA_18){ text(xr-textW(s,font),y,s,font); }

void drawCircularScope(){
    float cx = winW / 2.0f, cy = winH / 2.0f;
    float R = winH * 0.43f;

    glColor4f(0.01f, 0.01f, 0.02f, clampf(zoomAmt * 1.05f, 0, 1));
    glBegin(GL_TRIANGLE_STRIP);
    int segs = 64;
    for (int i = 0; i <= segs; i++) {
        float a = i * 2.0f * PI / segs;
        float ca = cosf(a), sa = sinf(a);
        glVertex2f(cx + ca * R, cy + sa * R);
        glVertex2f(cx + ca * (winW + winH), cy + sa * (winW + winH));
    }
    glEnd();

    glColor3f(0.12f, 0.12f, 0.15f); glLineWidth(4.0f);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < segs; i++) {
        float a = i * 2.0f * PI / segs;
        glVertex2f(cx + cosf(a) * R, cy + sinf(a) * R);
    }
    glEnd();

    glColor4f(0.0f, 0.0f, 0.0f, 0.95f); glLineWidth(1.8f);
    glBegin(GL_LINES);
    glVertex2f(cx - R, cy); glVertex2f(cx + R, cy);
    glVertex2f(cx, cy - R); glVertex2f(cx, cy + R);
    glEnd();

    glColor3f(1.0f, 0.15f, 0.15f);
    quad2d(cx - 2.5f, cy - 2.5f, cx + 2.5f, cy + 2.5f);
    for (int d = 45; d < (int)R - 20; d += 45) {
        quad2d(cx + d - 1, cy - 3, cx + d + 1, cy + 3);
        quad2d(cx - d - 1, cy - 3, cx - d + 1, cy + 3);
        quad2d(cx - 3, cy + d - 1, cx + 3, cy + d + 1);
        quad2d(cx - 3, cy - d - 1, cx + 3, cy - d + 1);
    }
}

void drawRadar(){
    float rx = 18, ry = winH - 165, rw = 145, rh = 145;
    float rcx = rx + rw/2.0f, rcy = ry + rh/2.0f;
    glColor4f(0.05f, 0.08f, 0.12f, 0.75f); quad2d(rx, ry, rx + rw, ry + rh);
    glColor3f(0.2f, 0.7f, 0.4f); glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<24;i++){ float a=i*2*PI/24.0f; glVertex2f(rcx+cosf(a)*60, rcy+sinf(a)*60); }
    glEnd();
    glColor3f(0.1f, 1.0f, 0.3f);
    glBegin(GL_TRIANGLES);
    glVertex2f(rcx, rcy + 7); glVertex2f(rcx - 5, rcy - 5); glVertex2f(rcx + 5, rcy - 5);
    glEnd();
    float scale = 2.4f;
    float radYaw = D2R(-yaw);
    for(int i=0;i<numBots;i++){ Bot& b=bots[i]; if(!b.alive) continue;
        float dx = (b.x - px) * scale; float dz = (b.z - pz) * scale;
        float nx = dx * cosf(radYaw) - dz * sinf(radYaw);
        float ny = -(dx * sinf(radYaw) + dz * cosf(radYaw));
        if (nx*nx + ny*ny < 58*58) {
            glColor3f(1.0f, 0.15f, 0.15f);
            quad2d(rcx + nx - 3, rcy + ny - 3, rcx + nx + 3, rcy + ny + 3);
        }
    }
}

void drawPoliceAvatar(float x, float y){
    glColor3f(0.12f, 0.22f, 0.48f); quad2d(x - 22, y - 28, x + 22, y - 2);
    glColor3f(1.0f, 0.85f, 0.2f);   quad2d(x + 5, y - 16, x + 12, y - 8);
    glColor3f(0.92f, 0.72f, 0.55f); quad2d(x - 14, y - 2, x + 14, y + 22);
    glColor3f(0.08f, 0.15f, 0.35f); quad2d(x - 16, y + 8, x + 16, y + 28);
    glColor3f(0.2f, 0.8f, 0.95f);   quad2d(x - 12, y + 6, x + 12, y + 14);
}

void drawTerroristAvatar(float x, float y){
    glColor3f(0.48f, 0.35f, 0.18f); quad2d(x - 22, y - 28, x + 22, y - 2);
    glColor3f(0.15f, 0.15f, 0.15f); quad2d(x - 18, y - 24, x - 10, y - 4);
    glColor3f(0.12f, 0.12f, 0.12f); quad2d(x - 14, y - 2, x + 14, y + 24);
    glColor3f(0.92f, 0.72f, 0.55f); quad2d(x - 10, y + 8, x + 10, y + 14);
    glColor3f(0.85f, 0.15f, 0.15f); quad2d(x - 15, y + 18, x + 15, y + 26);
}

void drawMenu(){
    glColor4f(0.05f, 0.07f, 0.10f, 0.92f); quad2d(0, 0, (float)winW, (float)winH);

    glColor3f(1, 0.8f, 0.2f); textC(winW/2.0f, winH - 50, "OPENSTRIKE 3D", GLUT_BITMAP_TIMES_ROMAN_24);
    glColor3f(0.7f, 0.75f, 0.8f); textC(winW/2.0f, winH - 72, "TACTICAL COMPETITIVE OPERATIONS", GLUT_BITMAP_HELVETICA_12);

    float cx = winW / 2.0f;

    text(cx - 360, winH - 105, "1. CHOOSE YOUR SQUAD:", GLUT_BITMAP_HELVETICA_12);

    float c1x0 = cx - 360, c1x1 = cx - 30, c1y0 = winH - 225, c1y1 = winH - 125;
    bool ctHover = (mouseUIX >= c1x0 && mouseUIX <= c1x1 && mouseUIY >= c1y0 && mouseUIY <= c1y1);
    glColor4f(0.10f, 0.22f, 0.48f, playerPolice ? 0.95f : (ctHover ? 0.65f : 0.40f));
    quad2d(c1x0, c1y0, c1x1, c1y1);
    glColor3f(playerPolice ? 0.3f : 0.2f, playerPolice ? 0.8f : 0.4f, 1.0f); glLineWidth(playerPolice ? 3.0f : 1.0f);
    glBegin(GL_LINE_LOOP); glVertex2f(c1x0, c1y0); glVertex2f(c1x1, c1y0); glVertex2f(c1x1, c1y1); glVertex2f(c1x0, c1y1); glEnd();
    drawPoliceAvatar(c1x0 + 45, (c1y0 + c1y1)/2.0f);
    glColor3f(1, 1, 1);
    text(c1x0 + 85, c1y1 - 32, "COUNTER-TERRORISTS", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.7f, 0.85f, 1.0f);
    text(c1x0 + 85, c1y1 - 52, "POLICE SPECIAL SQUAD", GLUT_BITMAP_HELVETICA_10);
    if (playerPolice) { glColor3f(0.3f, 1, 0.4f); text(c1x0 + 85, c1y0 + 18, "[SELECTED]"); }
    else { glColor3f(0.6f, 0.6f, 0.6f); text(c1x0 + 85, c1y0 + 18, "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10); }

    float c2x0 = cx + 30, c2x1 = cx + 360, c2y0 = winH - 225, c2y1 = winH - 125;
    bool tHover = (mouseUIX >= c2x0 && mouseUIX <= c2x1 && mouseUIY >= c2y0 && mouseUIY <= c2y1);
    glColor4f(0.48f, 0.22f, 0.10f, (!playerPolice) ? 0.95f : (tHover ? 0.65f : 0.40f));
    quad2d(c2x0, c2y0, c2x1, c2y1);
    glColor3f((!playerPolice) ? 1.0f : 0.5f, (!playerPolice) ? 0.6f : 0.3f, (!playerPolice) ? 0.2f : 0.1f); glLineWidth((!playerPolice) ? 3.0f : 1.0f);
    glBegin(GL_LINE_LOOP); glVertex2f(c2x0, c2y0); glVertex2f(c2x1, c2y0); glVertex2f(c2x1, c2y1); glVertex2f(c2x0, c2y1); glEnd();
    drawTerroristAvatar(c2x0 + 45, (c2y0 + c2y1)/2.0f);
    glColor3f(1, 1, 1);
    text(c2x0 + 85, c2y1 - 32, "TERRORISTS", GLUT_BITMAP_HELVETICA_12);
    glColor3f(1.0f, 0.75f, 0.6f);
    text(c2x0 + 85, c2y1 - 52, "ELITE MILITIA", GLUT_BITMAP_HELVETICA_10);
    if (!playerPolice) { glColor3f(1, 0.8f, 0.2f); text(c2x0 + 85, c2y0 + 18, "[SELECTED]"); }
    else { glColor3f(0.6f, 0.6f, 0.6f); text(c2x0 + 85, c2y0 + 18, "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10); }

    text(cx - 360, winH - 250, "2. SELECT DEPLOYMENT MAP:", GLUT_BITMAP_HELVETICA_12);
    const char* pNames[3] = {"DUST TOWN", "URBAN STREETS", "MILITARY BASE"};
    const char* pThemes[3] = {"Desert Courtyard / Sun", "Italy Alleys / Houses", "Night Compound / Tower"};

    for (int i = 0; i < 3; i++) {
        float px0 = cx - 360 + i * 250;
        float px1 = px0 + 220;
        float py0 = winH - 435;
        float py1 = winH - 275;
        bool hover = (mouseUIX >= px0 && mouseUIX <= px1 && mouseUIY >= py0 && mouseUIY <= py1);
        bool sel = (curMap == i);

        glColor4f(sel ? 0.16f : 0.09f, sel ? 0.22f : 0.11f, sel ? 0.30f : 0.15f, 0.92f);
        quad2d(px0, py0, px1, py1);

        if(i==0) glColor3f(0.85f, 0.65f, 0.35f);
        else if(i==1) glColor3f(0.75f, 0.30f, 0.25f);
        else glColor3f(0.25f, 0.50f, 0.85f);
        quad2d(px0, py1 - 26, px1, py1);

        glColor3f(sel ? 0.3f : (hover ? 0.8f : 0.3f), sel ? 1.0f : (hover ? 0.8f : 0.3f), sel ? 0.4f : (hover ? 0.8f : 0.3f));
        glLineWidth(sel ? 3.0f : 1.0f);
        glBegin(GL_LINE_LOOP); glVertex2f(px0, py0); glVertex2f(px1, py0); glVertex2f(px1, py1); glVertex2f(px0, py1); glEnd();

        glColor3f(0.08f, 0.08f, 0.08f); textC((px0+px1)/2.0f, py1 - 19, pNames[i], GLUT_BITMAP_HELVETICA_12);
        glColor3f(0.85f, 0.9f, 0.95f); textC((px0+px1)/2.0f, py0 + 80, pThemes[i], GLUT_BITMAP_HELVETICA_10);
        if (sel) { glColor3f(0.2f, 1.0f, 0.3f); textC((px0+px1)/2.0f, py0 + 22, "[ACTIVE MAP]"); }
        else { glColor3f(0.6f, 0.6f, 0.6f); textC((px0+px1)/2.0f, py0 + 22, "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10); }
    }

    glColor4f(0, 0, 0, 0.60f); quad2d(30, 25, winW - 300, 135);
    glColor3f(1, 0.8f, 0.2f); text(45, 110, "TACTICAL CONTROLS:", GLUT_BITMAP_HELVETICA_12);
    glColor3f(0.85f, 0.85f, 0.85f);
    text(45, 88, "WASD: Move | SPACE: Jump | LMB: Attack | RMB/Z: Zoom | R: Reload", GLUT_BITMAP_HELVETICA_10);
    text(45, 68, "[1]: Desert Eagle  |  [2]: Tactical Combat Knife", GLUT_BITMAP_HELVETICA_10);
    text(45, 48, "F: Flashlight | L: Day/Night | V: 1st/3rd View | ESC: Pause / Menu", GLUT_BITMAP_HELVETICA_10);

    float bx0 = winW - 270, by0 = 35, bx1 = winW - 40, by1 = 115;
    bool btnHover = (mouseUIX >= bx0 && mouseUIX <= bx1 && mouseUIY >= by0 && mouseUIY <= by1);
    glColor4f(btnHover ? 0.18f : 0.12f, btnHover ? 0.90f : 0.75f, btnHover ? 0.40f : 0.28f, 0.98f);
    quad2d(bx0, by0, bx1, by1);
    glColor3f(1, 1, 1); glLineWidth(btnHover ? 3.0f : 2.0f);
    glBegin(GL_LINE_LOOP); glVertex2f(bx0, by0); glVertex2f(bx1, by0); glVertex2f(bx1, by1); glVertex2f(bx0, by1); glEnd();
    glColor3f(0.05f, 0.1f, 0.05f); textC((bx0+bx1)/2.0f, (by0+by1)/2.0f - 6, "START MATCH", GLUT_BITMAP_TIMES_ROMAN_24);
}

void drawPauseMenu(){
    float cx=winW/2.0f, cy=winH/2.0f;
    glColor4f(0,0,0,0.70f); quad2d(0,0,(float)winW,(float)winH);
    glColor4f(0.08f,0.08f,0.12f,0.92f); quad2d(cx-240,cy-160,cx+240,cy+160);
    glColor3f(1,0.8f,0.2f); textC(cx,cy+110,"GAME PAUSED",GLUT_BITMAP_TIMES_ROMAN_24);
    glColor3f(0.4f,1,0.4f); textC(cx,cy+50,"[ESC] or [ENTER]  -  RESUME MATCH");
    glColor3f(1,0.6f,0.2f); textC(cx,cy+10,"[M]  -  MAIN DASHBOARD");
    glColor3f(1,0.3f,0.3f); textC(cx,cy-30,"[Q]  -  QUIT GAME");
    glColor3f(0.7f,0.7f,0.7f);
    textC(cx,cy-90,"[F] Flashlight   [L] Day/Night   [V] View   [1/2] Weapons",GLUT_BITMAP_HELVETICA_12);
}

void drawHUD(){
    beginHUD();
    char buf[160];
    if(state==ST_MENU){ drawMenu(); endHUD(); return; }
    if(state==ST_PAUSE){ drawPauseMenu(); endHUD(); return; }

    drawRadar();

    float cx=winW/2.0f, cy=winH/2.0f;
    if(hurtFlash>0){ glColor4f(0.8f,0,0,hurtFlash*0.4f); quad2d(0,0,(float)winW,(float)winH); }
    if(hp<30&&hp>0){ glColor4f(0.6f,0,0,0.12f+0.08f*sinf(gameClock*8)); quad2d(0,0,(float)winW,(float)winH); }
    if(playerDead){ glColor4f(0.7f,0,0,0.32f); quad2d(0,0,(float)winW,(float)winH); }

    if(!camThird && !playerDead && zoomAmt > 0.6f) {
        drawCircularScope();
    } else if (!playerDead) {
        float spr = (moving ? 6.0f : 0.0f) + recoil * 8.0f;
        if(hitMarkerT > 0) glColor3f(1.0f, 0.1f, 0.1f);
        else glColor3f(0.2f,1,0.2f);
        glLineWidth(2.2f);
        glBegin(GL_LINES);
        glVertex2f(cx-14-spr, cy); glVertex2f(cx-5-spr, cy);
        glVertex2f(cx+5+spr, cy);  glVertex2f(cx+14+spr, cy);
        glVertex2f(cx, cy-14-spr); glVertex2f(cx, cy-5-spr);
        glVertex2f(cx, cy+5+spr);  glVertex2f(cx, cy+14+spr);
        glEnd();
    }

    if(hitMarkerT>0 && !playerDead){
        glColor3f(1,0.15f,0.15f); glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(cx-8,cy-8);glVertex2f(cx-3,cy-3); glVertex2f(cx+8,cy+8);glVertex2f(cx+3,cy+3);
        glVertex2f(cx-8,cy+8);glVertex2f(cx-3,cy+3); glVertex2f(cx+8,cy-8);glVertex2f(cx+3,cy-3);
        glEnd();
    }

    if (killFeedTimer > 0) {
        glColor4f(0.85f, 0.1f, 0.1f, clampf(killFeedTimer, 0, 0.85f));
        quad2d(winW - 240, winH - 110, winW - 15, winH - 85);
        glColor3f(1, 1, 1);
        textR(winW - 25, winH - 103, "[YOU]  KILLED  [BOT]", GLUT_BITMAP_HELVETICA_12);
    }

    float f=clampf(hp/100.0f,0,1);
    glColor4f(0,0,0,0.65f); quad2d(18,18,262,46);
    glColor3f(1-f,f,0.1f); quad2d(20,20,20+240*f,44);
    glColor3f(1,1,1); sprintf(buf,"HP %d",(int)hp); text(26,26,buf);

    if (curWeapon == 1) {
        glColor3f(0.9f, 0.9f, 0.9f); textR(winW-20.0f, 26, "[2] TACTICAL KNIFE", GLUT_BITMAP_TIMES_ROMAN_24);
    } else {
        if(reloading>0) sprintf(buf,"RELOADING..."); else sprintf(buf,"AMMO %d / %d",ammo,reserveAmmo);
        glColor3f(1,0.9f,0.3f); textR(winW-20.0f,26,buf,GLUT_BITMAP_TIMES_ROMAN_24);
    }

    int alive=0; for(int i=0;i<numBots;i++) if(bots[i].alive) alive++;
    sprintf(buf,"ROUND %d    TIME %d    ENEMIES %d",roundNo,(int)ceilf(roundTime),alive);
    glColor3f(1,1,1); textC(cx,winH-30.0f,buf);
    sprintf(buf,"%s  |  %s",playerPolice?"POLICE":"TERRORIST",mapNames[curMap]); text(180,winH-30.0f,buf);
    sprintf(buf,"KILLS %d   WINS %d   LOSSES %d",kills,wins,losses); text(180,winH-54.0f,buf);

    sprintf(buf,"[F] FLASHLIGHT: %s",flashOn?"ON":"OFF"); if(flashOn)glColor3f(0.4f,1,0.4f); else glColor3f(0.6f,0.6f,0.6f); textR(winW-14.0f,winH-30.0f,buf);
    sprintf(buf,"[L] ROOM LIGHT: %s",dayMode?"DAY":"NIGHT"); glColor3f(dayMode?1.0f:0.5f,dayMode?0.9f:0.6f,dayMode?0.3f:1.0f); textR(winW-14.0f,winH-54.0f,buf);
    sprintf(buf,"[V] VIEW: %s",camThird?"3RD PERSON":"1ST PERSON"); glColor3f(0.8f,0.8f,0.8f); textR(winW-14.0f,winH-78.0f,buf);
    glColor3f(0.75f,0.75f,0.75f);
    textC(cx,8,"WASD: move | SPACE: jump | LMB: attack | [1/2]: weapons | F: flashlight | L: day/night | ESC: pause",GLUT_BITMAP_HELVETICA_12);

    if(state==ST_END){
        glColor4f(0,0,0,0.65f); quad2d(0,cy-70,(float)winW,cy+70);
        if(roundWon) glColor3f(0.3f,1,0.3f); else glColor3f(1,0.3f,0.3f);
        textC(cx,cy+20,roundWon?"ROUND WON!":"ROUND LOST!",GLUT_BITMAP_TIMES_ROMAN_24);
        glColor3f(1,1,1); textC(cx,cy-10,endMsg);
        sprintf(buf,"Next round in %d",(int)ceilf(endTimer)); textC(cx,cy-40,buf);
    }
    endHUD();
}

void display(){
    setupFogAndClear();
    glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST); glEnable(GL_LIGHTING); glDisable(GL_BLEND);
    float dx,dy,dz; lookDir(dx,dy,dz);
    float bobY=(moving&&onGround&&state==ST_PLAY)?sinf(bobPhase*2)*0.03f:0;
    float ex=px, ey=py+1.6f+bobY, ez=pz;
    float fov=75.0f+(28.0f-75.0f)*zoomAmt;
    glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluPerspective(fov,(double)winW/winH,0.05,150.0);
    glMatrixMode(GL_MODELVIEW);  glLoadIdentity();

    bool useThirdPerson = camThird || (state == ST_END && playerDead);

    if(state==ST_MENU){
        gluLookAt(sinf(menuAng)*34,16,cosf(menuAng)*34, 0,2,0, 0,1,0);
    } else if(state==ST_END && playerDead){
        // Dramatic 3rd-person death camera orbiting slightly and looking at player falling!
        float deathAng = D2R(yaw) + playerDeadT * 0.4f;
        float camX = px - sinf(deathAng) * 4.5f;
        float camZ = pz + cosf(deathAng) * 4.5f;
        gluLookAt(camX, py + 2.4f, camZ, px, py + 0.6f, pz, 0, 1, 0);
    } else if(useThirdPerson){
        float d=3.5f, tw=castWorld(ex,ey,ez,-dx,-dy,-dz,d+0.3f); if(tw<d+0.3f) d=tw-0.3f; if(d<0.3f) d=0.3f;
        float cxp=ex-dx*d, cyp=ey-dy*d+0.3f, czp=ez-dz*d; if(cyp<0.15f) cyp=0.15f;
        gluLookAt(cxp,cyp,czp, ex+dx*15,ey+dy*15,ez+dz*15, 0,1,0);
    } else {
        gluLookAt(ex,ey,ez, ex+dx,ey+dy,ez+dz, 0,1,0);
    }

    updateRoomLight();
    updateFlashlight(state!=ST_MENU,px,py+1.6f,pz,dx,dy,dz);
    drawScene();

    if(state!=ST_MENU && !useThirdPerson){
        glClear(GL_DEPTH_BUFFER_BIT);
        glPushMatrix();
        glTranslatef(ex,ey,ez); glRotatef(-yaw,0,1,0); glRotatef(pitch,1,0,0);
        float rp=0; if(reloading>0) rp=sinf((1.6f-reloading)/1.6f*PI);
        glTranslatef(0.2f-0.2f*zoomAmt, -0.22f+0.05f*zoomAmt-rp*0.25f, -0.45f+recoil*0.1f);
        glRotatef(recoil*5.0f+rp*25.0f,1,0,0);
        if (curWeapon == 0) drawGunModel();
        else drawKnifeModel();
        glPopMatrix();
    }
    drawHUD();
    glutSwapBuffers();
}

/* ============================================================
   INPUT & DASHBOARD INTERACTIVITY
   ============================================================ */
void toggleFullscreen(){
    if(!fullscreen){ savX=glutGet(GLUT_WINDOW_X); savY=glutGet(GLUT_WINDOW_Y); savW=winW; savH=winH; glutFullScreen(); fullscreen=true; }
    else { glutReshapeWindow(savW,savH); glutPositionWindow(savX,savY); fullscreen=false; }
}
void reshape(int w,int h){ winW=w; winH=(h<1)?1:h; glViewport(0,0,winW,winH); }

void resumeGame(){
    state=ST_PLAY;
    glutSetCursor(GLUT_CURSOR_NONE);
    glutWarpPointer(winW/2,winH/2);
    sndClick();
}

void keyDown(unsigned char k,int,int){
    if(k>='A'&&k<='Z') k=k-'A'+'a';
    keys[k]=true;

    if(k==27){
        if(state==ST_PLAY){
            stopSteps(); moving=false;
            state=ST_PAUSE;
            glutSetCursor(GLUT_CURSOR_LEFT_ARROW);
            sndClick();
            return;
        } else if(state==ST_PAUSE){
            resumeGame();
            return;
        } else if(state==ST_MENU){
            mciSendStringA("close all", NULL, 0, NULL);
            exit(0);
        }
        return;
    }

    if(state==ST_PAUSE){
        if(k==13||k=='c'||k=='p') resumeGame();
        else if(k=='m'){ stopSteps(); state=ST_MENU; glutSetCursor(GLUT_CURSOR_LEFT_ARROW); spawnBots(); sndClick(); }
        else if(k=='q'){ mciSendStringA("close all", NULL, 0, NULL); exit(0); }
        return;
    }

    if(state==ST_MENU){
        if(k=='c'){ playerPolice=true; sndClick(); }
        else if(k=='t'){ playerPolice=false; sndClick(); }
        else if(k==13) beginGame();
        else if(k>='1'&&k<='3'){ changeMap(k-'1'); sndClick(); }
        return;
    }

    if(k=='1'){ curWeapon=0; sndClick(); }
    else if(k=='2'){ curWeapon=1; sndClick(); }
    else if(k=='f'){ flashOn=!flashOn; sndClick(); }
    else if(k=='l'){ dayMode=!dayMode; sndClick(); }
    else if(k=='v') camThird=!camThird;
    else if(k=='r') startReload();
    else if(k=='m'){ stopSteps(); state=ST_MENU; glutSetCursor(GLUT_CURSOR_LEFT_ARROW); spawnBots(); }
}

void keyUp(unsigned char k,int,int){ if(k>='A'&&k<='Z') k=k-'A'+'a'; keys[k]=false; }
void specialDown(int k,int,int){ if(k==GLUT_KEY_F11) toggleFullscreen(); }

void mouseBtn(int b,int s,int,int){
    if(state==ST_PAUSE || state==ST_END) return;

    if(state==ST_MENU){
        if(b==GLUT_LEFT_BUTTON && s==GLUT_DOWN){
            float cx = winW / 2.0f;
            if(mouseUIX >= cx - 360 && mouseUIX <= cx - 30 && mouseUIY >= winH - 225 && mouseUIY <= winH - 125){
                playerPolice=true; sndClick();
            }
            else if(mouseUIX >= cx + 30 && mouseUIX <= cx + 360 && mouseUIY >= winH - 225 && mouseUIY <= winH - 125){
                playerPolice=false; sndClick();
            }
            for(int i=0;i<3;i++){
                float px0 = cx - 360 + i * 250; float px1 = px0 + 220;
                float py0 = winH - 435; float py1 = winH - 275;
                if(mouseUIX >= px0 && mouseUIX <= px1 && mouseUIY >= py0 && mouseUIY <= py1){
                    changeMap(i); sndClick();
                }
            }
            float bx0 = winW - 270, by0 = 35, bx1 = winW - 40, by1 = 115;
            if(mouseUIX >= bx0 && mouseUIX <= bx1 && mouseUIY >= by0 && mouseUIY <= by1){
                sndClick(); beginGame();
            }
        }
        return;
    }

    if(b==GLUT_LEFT_BUTTON)  leftDown =(s==GLUT_DOWN);
    if(b==GLUT_RIGHT_BUTTON) rightDown=(s==GLUT_DOWN);
}

void mouseMove(int x,int y){
    mouseUIX = x; mouseUIY = winH - y;
    if(state==ST_MENU||state==ST_PAUSE||state==ST_END) return;
    int cx=winW/2, cy=winH/2, dx=x-cx, dy=y-cy;
    if(dx==0&&dy==0) return;
    float sens=0.12f*(1.0f-0.6f*zoomAmt);
    yaw+=dx*sens; pitch-=dy*sens; pitch=clampf(pitch,-89,89);
    if(yaw>360)yaw-=360; if(yaw<-360)yaw+=360;
    glutWarpPointer(cx,cy);
}

void tick(int){
    int t=glutGet(GLUT_ELAPSED_TIME); float dt=(t-lastT)/1000.0f; lastT=t; if(dt>0.05f) dt=0.05f;
    update(dt); glutPostRedisplay(); glutTimerFunc(8,tick,0);
}

int main(int argc,char** argv){
    srand((unsigned)GetTickCount());
    initAudio();
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB|GLUT_DEPTH);
    glutInitWindowSize(winW,winH); glutInitWindowPosition(savX,savY);
    glutCreateWindow("OPENSTRIKE 3D - Tactical Competitive Operations");
    quadric=gluNewQuadric(); gluQuadricNormals(quadric,GLU_SMOOTH);
    glEnable(GL_DEPTH_TEST);
    initLighting();
    memset(keys,0,sizeof(keys)); memset(parts,0,sizeof(parts)); memset(holes,0,sizeof(holes));
    buildMap(0); spawnBots();
    glutIgnoreKeyRepeat(1);
    glutDisplayFunc(display); glutReshapeFunc(reshape);
    glutKeyboardFunc(keyDown); glutKeyboardUpFunc(keyUp); glutSpecialFunc(specialDown);
    glutMouseFunc(mouseBtn); glutMotionFunc(mouseMove); glutPassiveMotionFunc(mouseMove);
    lastT=glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(8,tick,0);
    glutMainLoop();
    mciSendStringA("close all", NULL, 0, NULL);
    return 0;
}
