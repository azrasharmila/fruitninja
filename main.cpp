#include <GL/glut.h>
#include <cmath>
#include <vector>
#include <algorithm>
#include <ctime>
#include <cstdlib>
#include <string>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;


const int WINDOW_W = 900;
const int WINDOW_H = 650;
const float GRAVITY = -0.0012f;
const int SPAWN_INTERVAL_MS = 500;
const int MAX_TRAIL_POINTS = 40;
const float TRAIL_POINT_LIFE = 0.35f;
const int START_LIVES = 3;


enum FruitType {APPLE, ORANGE, WATERMELON, BANANA, BOMB};

struct Fruit {
    FruitType type;
    float x, y;
    float vx, vy;
    float radius;
    bool sliced;
    float rotation;
    float rotSpeed;
};

struct Particle {
    float x, y, vx, vy, life, r, g, b, a;
};

struct TrailPoint {
    float x, y, t;
    float r, g, b;
};

struct FruitPiece {
    float x, y, vx, vy, rotation, rotSpeed, radius;
    float r, g, b;
    float life;
};


vector<Fruit> fruits;
vector<Particle> particles;
vector<TrailPoint> trail;
vector<FruitPiece> fruitPieces;

int score = 0;
int livesLeft = START_LIVES;
bool gameOver = false;
int combo = 0;

float mouseX = 0, mouseY = 0;
float lastSpawn = 0;


float nowTime() {
    return static_cast<float>(glutGet(GLUT_ELAPSED_TIME)) / 1000.0f;
}

// Sound
void playSliceSound() {
#ifdef _WIN32
    Beep(1200, 80);
#endif
}

void playBombSound() {
#ifdef _WIN32
    Beep(250, 200);
#endif
}

// Drawing
void drawText(float x, float y, const string &s){
    glRasterPos2f(x, y);
    for(char c: s) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, c);
}

void drawFilledCircle(float cx, float cy, float r, float R, float G, float B){
    glColor3f(R,G,B);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    for(int i=0;i<=360;i++){
        float ang = i * M_PI/180.0f;
        glVertex2f(cx + cos(ang)*r, cy + sin(ang)*r);
    }
    glEnd();
}

void drawFilledCircle(float cx, float cy, float r){
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx,cy);
    for(int i=0;i<=360;i++){
        float ang = i * M_PI/180.0f;
        glVertex2f(cx + cos(ang)*r, cy + sin(ang)*r);
    }
    glEnd();
}



void drawAppleShape(float cx, float cy, float r){
    glPushMatrix();
    glTranslatef(cx, cy, 0);


    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.7f, 0.7f, 0.07f);
    drawFilledCircle(0, 0, r*1.15f);


    glBegin(GL_TRIANGLE_FAN);
    glColor3f(0.92f, 0.12f, 0.16f);
    glVertex2f(0,0);
    for (int i = 0; i <= 360; i++) {
        float a = i * M_PI / 180.0f;

        float lx = 0.35f * cos(a);
        float ly = 0.35f * sin(a);

        float shade = 0.88f + 0.12f * exp(-((lx-0.3f)*(lx-0.3f)+(ly-0.3f)*(ly-0.3f))*5.0f);
        glColor3f(0.92f*shade, 0.12f*shade, 0.16f*shade);
        glVertex2f(cos(a) * r * (1.02f - 0.03f*sin(a)), sin(a) * r * 1.05f);
    }
    glEnd();

    // glossy fruit highlight
    glColor4f(1,1,1,0.36f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(r*0.28f, r*0.45f);
    for(int i=0;i<=80;i++){
        float a = i * M_PI / 180.0f;
        glVertex2f(r*0.28f + cos(a)*r*0.28f, r*0.45f + sin(a)*r*0.18f);
    }
    glEnd();

    // stem
    glColor3f(0.37f,0.23f,0.08f);
    glBegin(GL_QUADS);
    glVertex2f(-3, r*0.88f);  glVertex2f(3, r*0.88f);
    glVertex2f(2, r*1.18f);   glVertex2f(-2, r*1.18f);
    glEnd();

    // leaf
    glColor3f(0.12f, 0.56f, 0.14f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(6, r * 1.05f);
    for(int i=0;i<=180;i++){
        float a = i * M_PI / 180.0f;
        glVertex2f(6 + cos(a)*r*0.45f, r*1.05f + sin(a)*r*0.23f);
    }
    glEnd();


    glColor3f(0.15f, 0.05f, 0.05f);
    glLineWidth(1.3f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<=360;i++){
        float a=i*M_PI/180.0f;
        glVertex2f(cos(a)*r, sin(a)*r*1.05f);
    }
    glEnd();
    glLineWidth(1.0);

    glDisable(GL_BLEND);
    glPopMatrix();
}

// orange
void drawOrangeShape(float cx, float cy, float r){
    glPushMatrix();
    glTranslatef(cx, cy, 0);


    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1.0f, 0.65f, 0.08f, 0.06f);
    drawFilledCircle(0, 0, r*1.18f);


    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0f, 0.56f, 0.02f);
    glVertex2f(0,0);
    for(int i=0;i<=360;i++){
        float a=i*M_PI/180.0f;
        float noise = 1.0f + 0.03f * sin(a*7.0f + (rand()%100)/100.0f);
        float cxp = cos(a)*r*noise;
        float cyp = sin(a)*r*noise* (0.98f + 0.02f*sin(a));
        float shade = 0.94f + 0.06f * cos(a*3.0f);
        glColor3f(1.0f*shade, 0.56f*shade, 0.04f);
        glVertex2f(cxp, cyp);
    }
    glEnd();


    glColor3f(0.85f,0.38f,0.02f);
    drawFilledCircle(0, r*0.05f, r*0.11f);

    // highlight
    glColor4f(1,1,1,0.28f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(r*0.36f, r*0.26f);
    for(int i=0;i<=70;i++){
        float a=i*M_PI/180.0f;
        glVertex2f(r*0.36f + cos(a)*r*0.22f, r*0.26f + sin(a)*r*0.14f);
    }
    glEnd();


    glColor3f(0.18f,0.08f,0.02f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<=360;i++){ float a=i*M_PI/180.0f; glVertex2f(cos(a)*r, sin(a)*r); }
    glEnd();

    glDisable(GL_BLEND);
    glPopMatrix();
}

// watermelon
void drawWatermelon(float cx, float cy, float radius){
    glPushMatrix();
    glTranslatef(cx, cy, 0);


    drawFilledCircle(0, 0, radius * 1.18f, 0.06f, 0.42f, 0.10f);


    drawFilledCircle(0, 0, radius * 1.04f, 0.16f, 0.78f, 0.28f);


    drawFilledCircle(0, 0, radius * 0.93f, 0.96f, 0.96f, 0.92f);

    // red flesh
    glBegin(GL_TRIANGLE_FAN);
    glColor3f(0.95f, 0.20f, 0.22f);
    glVertex2f(0,0);
    for(int i=0;i<=360;i++){
        float a = i * M_PI / 180.0f;
        float rr = radius * 0.85f * (0.98f + 0.02f * sin(3.0f*a));
        float shade = 0.92f + 0.08f * cos(a*2.0f) * 0.5f;
        glColor3f(0.95f*shade, 0.20f*shade, 0.22f*shade);
        glVertex2f(cos(a)*rr, sin(a)*rr);
    }
    glEnd();


    glColor3f(0,0,0);
    int seedRings = 3;
    for(int ring=0; ring<seedRings; ++ring){
        int seeds = 6 + ring*2;
        float ringRadius = radius * (0.25f + ring*0.16f);
        for(int i=0;i<seeds;i++){
            float angle = (i * (360.0f / seeds) + (ring%2?10:0)) * M_PI/180.0f;
            float sx = cos(angle) * ringRadius;
            float sy = sin(angle) * ringRadius;
            float sxw = sx*0.9f, syw = sy*1.02f;
            drawFilledCircle(sxw, syw, radius * 0.035f);
        }
    }


    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1,1,1,0.18f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(radius*0.12f, radius*0.2f);
    for(int i=0;i<=60;i++){
        float a = i * M_PI / 180.0f;
        glVertex2f(radius*0.12f + cos(a)*radius*0.22f, radius*0.2f + sin(a)*radius*0.12f);
    }
    glEnd();
    glDisable(GL_BLEND);

    glPopMatrix();
}

//  banana
void drawBananaShape(float cx, float cy, float r){
    glPushMatrix();
    glTranslatef(cx, cy, 0);


    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0f, 0.94f, 0.12f);
    glVertex2f(0,0);
    for(int i=0;i<=360;i++){
        float a = i * M_PI / 180.0f;

        float x = cos(a) * r * 1.55f;
        float y = sin(a) * r * 0.6f;

        y += 0.25f * r * sin(a*1.8f);

        float shade = 1.0f - 0.18f * fabs(sin(a*0.7f));
        glColor3f(1.0f * shade, 0.95f * shade, 0.12f);
        glVertex2f(x, y);
    }
    glEnd();


    glColor3f(0.36f,0.22f,0.06f);
    drawFilledCircle(-r*1.45f, 0, r*0.14f);
    drawFilledCircle(r*1.45f, 0, r*0.14f);

    // highlight
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(1,1,1,0.22f);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(0, r*0.28f);
    for(int i=0;i<=120;i++){
        float a = (i*0.6f) * M_PI / 180.0f;
        glVertex2f(cos(a)*r*0.9f, r*0.28f + sin(a)*r*0.22f);
    }
    glEnd();
    glDisable(GL_BLEND);

    glColor3f(0.14f,0.08f,0.02f);
    glLineWidth(1.2f);
    glBegin(GL_LINE_LOOP);
    for(int i=0;i<=360;i++){ float a=i*M_PI/180.0f; float x = cos(a)*r*1.55f; float y = sin(a)*r*0.6f + 0.25f*r*sin(a*1.8f); glVertex2f(x,y); }
    glEnd();
    glLineWidth(1.0f);

    glPopMatrix();
}


void drawFruit(const Fruit &f){
    if (f.sliced) return;
    glPushMatrix();
    glTranslatef(f.x,f.y,0);
    glRotatef(f.rotation,0,0,1);
    switch(f.type){
        case APPLE: drawAppleShape(0,0,f.radius); break;
        case ORANGE: drawOrangeShape(0,0,f.radius); break;
        case WATERMELON: drawWatermelon(0,0,f.radius); break;
        case BANANA: drawBananaShape(0,0,f.radius*0.95f); break;
        case BOMB: drawFilledCircle(0,0,f.radius,0.08f,0.08f,0.08f); break;
    }
    glPopMatrix();
}


void spawnParticles(float cx,float cy,int count,float speed,float r,float g,float b){
    for(int i=0;i<count;i++){
        Particle p;
        float ang = (rand()%360)*M_PI/180.0f;
        float sp = speed*(0.5f+rand()%100/100.0f);
        p.vx = cos(ang)*sp; p.vy = sin(ang)*sp+0.3f;
        p.x = cx; p.y = cy;
        p.life = 0.45f + rand()%100/500.0f;
        p.r = r*(0.85f + (rand()%20)/100.0f);
        p.g = g*(0.85f + (rand()%20)/100.0f);
        p.b = b*(0.85f + (rand()%20)/100.0f);
        p.a = 1.0f;
        particles.push_back(p);
    }
}


FruitType randomFruitType(){
    int r = rand()%100;
    if(r<10) return BOMB;
    if(r<35) return APPLE;
    if(r<60) return ORANGE;
    if(r<85) return WATERMELON;
    return BANANA;
}

void spawnFruit(){
    int numToSpawn = (rand()%100 < 30) ? 2 : 1;
    for(int fcnt=0; fcnt<numToSpawn; fcnt++){
        Fruit f;
        f.type = randomFruitType();
        f.x = 60 + rand()%(WINDOW_W-120);
        f.y = -20;
        f.radius = 20 + rand()%18;
        float sx = ((rand()%200)-100)/100.0f;
        f.vx = sx*0.6f;
         //  speed
        f.vy = 1.4f + (rand()%80)/100.0f + fabs(sx)*0.3f;
        f.sliced = false;
        f.rotation = rand()%360;
        f.rotSpeed = (rand()%100-50)/50.0f;
        fruits.push_back(f);
    }
}


bool hoverSlice(Fruit &f){
    float dx = mouseX - f.x;
    float dy = mouseY - f.y;
    float dist = sqrt(dx*dx + dy*dy);
    return dist <= f.radius*1.4f;
}


void spawnFruitPieces(Fruit &f){
    int numPieces = (f.type == BANANA) ? 3 : 2;
    for(int i=0;i<numPieces;i++){
        FruitPiece p;
        p.x = f.x; p.y = f.y;

        float angle = (i - (numPieces-1)/2.0f) * M_PI/5.0f + (rand()%20-10)*M_PI/180.0f;
        float baseSpeed = 1.0f + static_cast<float>(rand()%100)/100.0f;
        // make pieces fly
        p.vx = f.vx + cos(angle)*baseSpeed*1.6f + ((rand()%100)-50)/150.0f;
        p.vy = f.vy + sin(angle)*baseSpeed*1.6f + ((rand()%80))/200.0f + 0.4f;
        p.rotation = f.rotation + ((rand()%40)-20);
        p.rotSpeed = f.rotSpeed * ((rand()%2)?1:-1) * (0.6f + (rand()%100)/200.0f);
        p.radius = f.radius / numPieces * 1.05f;

        switch(f.type){
            case APPLE: p.r=0.9f; p.g=0.1f; p.b=0.15f; break;
            case ORANGE: p.r=1.0f; p.g=0.55f; p.b=0.0f; break;
            case WATERMELON: p.r=0.82f; p.g=0.12f; p.b=0.14f; break;
            case BANANA: p.r=1.0f; p.g=0.9f; p.b=0.0f; break;
            case BOMB: p.r=0.1f; p.g=0.1f; p.b=0.1f; break;
        }
        // fuuit vanish
        p.life = 0.75f + static_cast<float>(rand()%100)/200.0f;
        fruitPieces.push_back(p);
    }
}

void drawFruitPiece(FruitPiece &p){
    glPushMatrix();
    glTranslatef(p.x,p.y,0);
    glRotatef(p.rotation,0,0,1);

    float alpha = p.life / 1.2f;
    if(alpha<0) alpha = 0;
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(p.r, p.g, p.b, alpha);

    drawFilledCircle(0,0,p.radius);
    glDisable(GL_BLEND);
    glPopMatrix();
}

void updateFruitPieces(float dt){
    for(auto &p:fruitPieces){
        p.x += p.vx*dt*60.0f;
        p.y += p.vy*dt*60.0f;
        p.vy += GRAVITY*dt*180.0f;
        p.rotation += p.rotSpeed*dt*100.0f;
        p.life -= dt;
    }
    fruitPieces.erase(remove_if(fruitPieces.begin(),fruitPieces.end(),
        [](FruitPiece &p){ return p.life<=0; }),fruitPieces.end());
}

void drawAllFruitPieces(){
    for(auto &p:fruitPieces) drawFruitPiece(p);
}


void checkHoverSlice(){
    if (gameOver) return;

    bool slicedAny=false;
    for(auto &f:fruits){
        if(!f.sliced && hoverSlice(f)){
            f.sliced = true; slicedAny=true;
            combo++;
            float comboMultiplier = 1.0f + combo*0.1f;


            spawnFruitPieces(f);


            switch(f.type){
                case APPLE: spawnParticles(f.x,f.y,14,1.6f,0.92f,0.12f,0.16f); score += int(10*comboMultiplier); break;
                case ORANGE: spawnParticles(f.x,f.y,12,1.6f,1.0f,0.55f,0.0f); score += int(12*comboMultiplier); break;
                case WATERMELON: spawnParticles(f.x,f.y,16,1.8f,0.82f,0.12f,0.14f); score += int(15*comboMultiplier); break;
                case BANANA: spawnParticles(f.x,f.y,12,1.5f,1.0f,0.9f,0.0f); score += int(8*comboMultiplier); break;
                case BOMB: spawnParticles(f.x,f.y,22,2.0f,0.45f,0.12f,0.06f);
                          livesLeft--; score -=20; playBombSound();
                          combo = 0;
                          if(livesLeft <= 0) gameOver = true;
                          break;
            }
            playSliceSound();
        }
    }
    if(!slicedAny) combo=0;
}


void updateGame(float dt){
    float t = nowTime();

    if(t - lastSpawn > static_cast<float>(SPAWN_INTERVAL_MS)/1000.0f && !gameOver){
        spawnFruit();
        lastSpawn = t;
    }

    for(auto &f:fruits){
        f.x += f.vx*dt*60.0f;
        f.y += f.vy*dt*60.0f;
        f.vy += GRAVITY*dt*180.0f;
        f.rotation += f.rotSpeed*dt*100.0f;
    }

    for(auto &p:particles){
        p.x += p.vx*dt*180.0f;
        p.y += p.vy*dt*180.0f;
        p.vy += GRAVITY*dt*160.0f;
        p.life -= dt;
        p.a = (p.life<0?0:p.life/0.6f);
    }

    particles.erase(remove_if(particles.begin(),particles.end(),
        [](Particle &p){ return p.life<=0||p.a<=0.01f;}),particles.end());

    // remove fruits that are off-screen or sliced and fallen below threshold
    fruits.erase(remove_if(fruits.begin(),fruits.end(),
        [](Fruit &f){ return (f.sliced && f.y<-20) || f.y<-80;}),fruits.end());

    checkHoverSlice();
    updateFruitPieces(dt);
}


void drawParticles(){
    glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    for(auto &p:particles){ glColor4f(p.r,p.g,p.b,p.a); drawFilledCircle(p.x,p.y,3.0f);}
    glDisable(GL_BLEND);
}

void drawTrail(){
    if(trail.size()<2) return;
    glLineWidth(6.0f); glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    float current = nowTime();
    float rainbow[7][3] = { {1,0,0},{1,0.5,0},{1,1,0},{0,1,0},{0,0,1},{0.3,0,0.5},{0.8,0,1} };
    int rainbowIdx=0;
    for(size_t i=1;i<trail.size();i++){
        float t1=current-trail[i-1].t,t2=current-trail[i].t;
        float a1=1.0f-(t1/TRAIL_POINT_LIFE),a2=1.0f-(t2/TRAIL_POINT_LIFE);
        glBegin(GL_TRIANGLES);
        glColor4f(rainbow[rainbowIdx%7][0],rainbow[rainbowIdx%7][1],rainbow[rainbowIdx%7][2],a1); glVertex2f(trail[i-1].x,trail[i-1].y);
        rainbowIdx++;
        glColor4f(rainbow[rainbowIdx%7][0],rainbow[rainbowIdx%7][1],rainbow[rainbowIdx%7][2],a2); glVertex2f(trail[i].x,trail[i].y);
        rainbowIdx++;
        glColor4f(1.0f,1.0f,1.0f,(a1+a2)/2.0f);
        glVertex2f((trail[i-1].x+trail[i].x)/2.0f,(trail[i-1].y+trail[i].y)/2.0f);
        glEnd();
    }
    glDisable(GL_BLEND); glLineWidth(1.0f);
}

void drawScoreboard(){
    glColor3f(0.08f,0.08f,0.08f);
    glBegin(GL_QUADS); glVertex2f(WINDOW_W-220,WINDOW_H-70); glVertex2f(WINDOW_W-10,WINDOW_H-70);
    glVertex2f(WINDOW_W-10,WINDOW_H-10); glVertex2f(WINDOW_W-220,WINDOW_H-10); glEnd();
    glColor3f(1,1,1); stringstream ss; ss<<"Score: "<<score; drawText(WINDOW_W-210,WINDOW_H-40,ss.str());
    ss.str(""); ss.clear(); ss<<"Lives: "<<livesLeft; drawText(WINDOW_W-210,WINDOW_H-60,ss.str());
    ss.str(""); ss.clear(); ss<<"Combo: "<<combo; drawText(WINDOW_W-210,WINDOW_H-80,ss.str());
    if(gameOver){ glColor3f(1,0,0); drawText(WINDOW_W/2-50,WINDOW_H/2,"GAME OVER"); }
}

void display(){
    glClear(GL_COLOR_BUFFER_BIT);

    glBegin(GL_QUADS);
    glColor3f(0.05f,0.09f,0.16f); glVertex2f(0,0);
    glColor3f(0.08f,0.12f,0.22f); glVertex2f(WINDOW_W,0);
    glColor3f(0.04f,0.08f,0.16f); glVertex2f(WINDOW_W,WINDOW_H);
    glColor3f(0.02f,0.05f,0.12f); glVertex2f(0,WINDOW_H);
    glEnd();

    for(auto &f:fruits) drawFruit(f);
    drawAllFruitPieces();
    drawParticles(); drawTrail(); drawScoreboard();
    glutSwapBuffers();
}


void idleFunc(){ static float lastT=0; float t=nowTime(); float dt=t-lastT; if(lastT==0) dt=0.016f; if(dt>0.033f) dt=0.033f; updateGame(dt); lastT=t; glutPostRedisplay(); }
void reshape(int w,int h){ glViewport(0,0,w,h); glMatrixMode(GL_PROJECTION); glLoadIdentity(); gluOrtho2D(0,w,0,h); glMatrixMode(GL_MODELVIEW); }
void passiveMove(int x,int y){
    mouseX=(float)x; mouseY=(float)(WINDOW_H-y);
    TrailPoint tp; tp.x=mouseX; tp.y=mouseY; tp.t=nowTime(); tp.r=0; tp.g=0; tp.b=0;
    trail.push_back(tp);
    if(trail.size()>MAX_TRAIL_POINTS) trail.erase(trail.begin());
    checkHoverSlice();
}
void keyboard(unsigned char key,int x,int y){
    if(key==27) exit(0);
    if(key=='r'||key=='R'){
        fruits.clear(); particles.clear(); fruitPieces.clear(); trail.clear();
        score=0;livesLeft=START_LIVES;combo=0;gameOver=false;
    }
}

int main(int argc,char** argv){
    srand(time(NULL));
    glutInit(&argc,argv);
    glutInitDisplayMode(GLUT_DOUBLE|GLUT_RGB);
    glutInitWindowSize(WINDOW_W,WINDOW_H);
    glutCreateWindow("Fruit Ninja");
    glClearColor(0,0,0,1); glShadeModel(GL_SMOOTH);
    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutPassiveMotionFunc(passiveMove);
    glutKeyboardFunc(keyboard);
    glutIdleFunc(idleFunc);
    glutMainLoop();
    return 0;
}
