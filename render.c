/**************************************************************************
 --               Software 3D Renderer in C + SDL2
 --
 --           Copyright (C) 2025 By Ulrik Hørlyk Hjort
 --
 --  This Program is Free Software; You Can Redistribute It and/or
 --  Modify It Under The Terms of The GNU General Public License
 --  As Published By The Free Software Foundation; Either Version 2
 --  of The License, or (at Your Option) Any Later Version.
 --
 --  This Program is Distributed in The Hope That It Will Be Useful,
 --  But WITHOUT ANY WARRANTY; Without Even The Implied Warranty of
 --  MERCHANTABILITY or FITNESS for A PARTICULAR PURPOSE.  See The
 --  GNU General Public License for More Details.
 --
 -- You Should Have Received A Copy of The GNU General Public License
 -- Along with This Program; if not, See <Http://Www.Gnu.Org/Licenses/>.
***************************************************************************/
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WIDTH 800
#define HEIGHT 600
#define MAX_VERTS 20000
#define MAX_FACES 40000
#define ZFAR 1e9f

typedef struct { float x,y,z; } Vec3;
typedef struct { int a,b,c; } Face;
typedef struct { int x,y; float z; } V2Z;

Vec3 vertices[MAX_VERTS];
Face faces[MAX_FACES];
int vertex_count=0, face_count=0;

Vec3 bb_min, bb_max;

/* Camera */
Vec3 cam_pos;
float cam_yaw = 0.0f;
float cam_pitch = 0.0f;

/* Toggles */
int enable_culling = 1;
int fill_triangles = 1;
int enable_lighting = 1;

/* Z-buffer */
float zbuffer[WIDTH*HEIGHT];

/* ---------- VECTOR MATH ---------- */
Vec3 vsub(Vec3 a, Vec3 b){ return (Vec3){a.x-b.x,a.y-b.y,a.z-b.z}; }
Vec3 vcross(Vec3 a, Vec3 b){ return (Vec3){a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
float vdot(Vec3 a, Vec3 b){ return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 vnorm(Vec3 v){ float l=sqrtf(vdot(v,v)); if(l==0) return v; return (Vec3){v.x/l,v.y/l,v.z/l}; }

/* ---------- OBJ LOADER ---------- */
void load_obj(const char *fn){
    FILE *f=fopen(fn,"r");
    if(!f){ perror(fn); exit(1); }

    bb_min=(Vec3){1e9,1e9,1e9};
    bb_max=(Vec3){-1e9,-1e9,-1e9};

    char l[512];
    while(fgets(l,sizeof(l),f)){
        if(l[0]=='v' && l[1]==' '){
            Vec3 v; sscanf(l,"v %f %f %f",&v.x,&v.y,&v.z);
            vertices[vertex_count++] = v;
            bb_min.x=fminf(bb_min.x,v.x); bb_max.x=fmaxf(bb_max.x,v.x);
            bb_min.y=fminf(bb_min.y,v.y); bb_max.y=fmaxf(bb_max.y,v.y);
            bb_min.z=fminf(bb_min.z,v.z); bb_max.z=fmaxf(bb_max.z,v.z);
        }
        if(l[0]=='f' && l[1]==' '){
            int i[4], n=0; char*t=strtok(l+2," ");
            while(t && n<4){ i[n++]=atoi(t)-1; t=strtok(NULL," "); }
            if(n==3) faces[face_count++] = (Face){i[0],i[1],i[2]};
            if(n==4){
                faces[face_count++] = (Face){i[0],i[1],i[2]};
                faces[face_count++] = (Face){i[0],i[2],i[3]};
            }
        }
    }
    fclose(f);
}

/* ---------- ROTATION ---------- */
Vec3 rx(Vec3 v,float a){ return (Vec3){v.x, v.y*cosf(a)-v.z*sinf(a), v.y*sinf(a)+v.z*cosf(a)}; }
Vec3 ry(Vec3 v,float a){ return (Vec3){v.x*cosf(a)-v.z*sinf(a), v.y, v.x*sinf(a)+v.z*cosf(a)}; }

/* ---------- PROJECTION ---------- */
V2Z project(Vec3 v){
    float f=500;
    return (V2Z){
        (int)((v.x/v.z)*f + WIDTH/2),
        (int)((-v.y/v.z)*f + HEIGHT/2),
        v.z
    };
}

/* ---------- CAMERA ---------- */
void init_camera(void){
    Vec3 c={(bb_min.x+bb_max.x)/2,(bb_min.y+bb_max.y)/2,(bb_min.z+bb_max.z)/2};
    float r=fmaxf(bb_max.x-bb_min.x,fmaxf(bb_max.y-bb_min.y,bb_max.z-bb_min.z))/2;
    cam_pos=(Vec3){c.x,c.y,c.z - r*2.5f};
}

Vec3 cam_forward(void){ return (Vec3){ cosf(cam_pitch)*sinf(cam_yaw), sinf(cam_pitch), cosf(cam_pitch)*cosf(cam_yaw) }; }
Vec3 cam_right(void){ return (Vec3){ cosf(cam_yaw), 0, -sinf(cam_yaw) }; }

/* ---------- Z TRIANGLE ---------- */
float edge(V2Z a,V2Z b,float x,float y){ return (x-a.x)*(b.y-a.y)-(y-a.y)*(b.x-a.x); }

void draw_triangle(SDL_Renderer*r,V2Z v0,V2Z v1,V2Z v2,int shade){
    SDL_SetRenderDrawColor(r,shade,shade,shade,255);
    int minx=fmaxf(0,fminf(v0.x,fminf(v1.x,v2.x)));
    int maxx=fminf(WIDTH-1,fmaxf(v0.x,fmaxf(v1.x,v2.x)));
    int miny=fmaxf(0,fminf(v0.y,fminf(v1.y,v2.y)));
    int maxy=fminf(HEIGHT-1,fmaxf(v0.y,fmaxf(v1.y,v2.y)));
    float area=edge(v0,v1,v2.x,v2.y);
    if(area==0) return;

    for(int y=miny;y<=maxy;y++){
        for(int x=minx;x<=maxx;x++){
            float w0=edge(v1,v2,x,y);
            float w1=edge(v2,v0,x,y);
            float w2=edge(v0,v1,x,y);
            if(w0>=0 && w1>=0 && w2>=0){
                w0/=area; w1/=area; w2/=area;
                float z=w0*v0.z + w1*v1.z + w2*v2.z;
                int idx=y*WIDTH+x;
                if(z<zbuffer[idx]){
                    zbuffer[idx]=z;
                    SDL_RenderDrawPoint(r,x,y);
                }
            }
        }
    }
}

/* ---------- MAIN ---------- */
int main(int ac,char**av){
    if(ac<2){printf("usage: %s model.obj\n",av[0]); return 1;}
    load_obj(av[1]);
    init_camera();

    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window*w=SDL_CreateWindow("Software 3D + Camera + Lighting",
        SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,WIDTH,HEIGHT,0);
    SDL_Renderer*r=SDL_CreateRenderer(w,-1,0);

    Vec3 light_dir = vnorm((Vec3){0.5f,1.0f,-0.8f});

    float ang=0;
    int run=1;
    SDL_Event e;
    Vec3 center={(bb_min.x+bb_max.x)/2,(bb_min.y+bb_max.y)/2,(bb_min.z+bb_max.z)/2};

    while(run){
        for(int i=0;i<WIDTH*HEIGHT;i++) zbuffer[i]=ZFAR;

        while(SDL_PollEvent(&e)){
            if(e.type==SDL_QUIT) run=0;
            if(e.type==SDL_KEYDOWN){
                float ms=0.3f, rs=0.05f;
                Vec3 f=cam_forward(), rgt=cam_right();
                switch(e.key.keysym.sym){
                    case SDLK_ESCAPE: run=0; break;
                    case SDLK_w: cam_pos.x+=f.x*ms; cam_pos.y+=f.y*ms; cam_pos.z+=f.z*ms; break;
                    case SDLK_s: cam_pos.x-=f.x*ms; cam_pos.y-=f.y*ms; cam_pos.z-=f.z*ms; break;
                    case SDLK_a: cam_pos.x-=rgt.x*ms; cam_pos.z-=rgt.z*ms; break;
                    case SDLK_d: cam_pos.x+=rgt.x*ms; cam_pos.z+=rgt.z*ms; break;
                    case SDLK_q: cam_pos.y-=ms; break;
                    case SDLK_e: cam_pos.y+=ms; break;
                    case SDLK_LEFT: cam_yaw-=rs; break;
                    case SDLK_RIGHT: cam_yaw+=rs; break;
                    case SDLK_UP: cam_pitch+=rs; break;
                    case SDLK_DOWN: cam_pitch-=rs; break;
                    case 'f': fill_triangles=!fill_triangles; break;
                    case 'c': enable_culling=!enable_culling; break;
                    case 'l': enable_lighting=!enable_lighting; break;
                }
            }
        }

        SDL_SetRenderDrawColor(r,0,0,0,255);
        SDL_RenderClear(r);

        for(int i=0;i<face_count;i++){
            Vec3 v1=vertices[faces[i].a];
            Vec3 v2=vertices[faces[i].b];
            Vec3 v3=vertices[faces[i].c];

            v1=vsub(v1,center); v2=vsub(v2,center); v3=vsub(v3,center);
            v1=ry(rx(v1,ang*0.5f),ang); v2=ry(rx(v2,ang*0.5f),ang); v3=ry(rx(v3,ang*0.5f),ang);
            v1=vsub(v1,cam_pos); v2=vsub(v2,cam_pos); v3=vsub(v3,cam_pos);

            if(v1.z<=0 || v2.z<=0 || v3.z<=0) continue;

            Vec3 n = vcross(vsub(v2,v1),vsub(v3,v1));
            if(enable_culling && n.z>=0) continue;

            float brightness=1.0f;
            if(enable_lighting){
                Vec3 nn=vnorm(n);
                brightness=fmaxf(0.1f, vdot(nn,light_dir));
            }
            int shade=(int)(brightness*255);

            V2Z p1=project(v1), p2=project(v2), p3=project(v3);
            if(fill_triangles) draw_triangle(r,p1,p2,p3,shade);
            else{
                SDL_SetRenderDrawColor(r,shade,shade,shade,255);
                SDL_RenderDrawLine(r,p1.x,p1.y,p2.x,p2.y);
                SDL_RenderDrawLine(r,p2.x,p2.y,p3.x,p3.y);
                SDL_RenderDrawLine(r,p3.x,p3.y,p1.x,p1.y);
            }
        }

        SDL_RenderPresent(r);
        SDL_Delay(16);
        ang+=0.01f;
    }

    SDL_Quit();
    return 0;
}
