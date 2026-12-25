#pragma once
// One timeline for picture and sound. 24 fps, 96 bpm: a beat is 15 frames, a bar 60.
const int FPS=24,NF=480;
const float CLICK_T=1.25f,HUSH=9.375f,LIT=10.f,PART=11.f,SNAP=13.75f,TITLE=15.f;
struct ShotT{float a,b;};
const ShotT ST[5]={{0,2.5f},{2.5f,6.25f},{6.25f,8.125f},{8.125f,10.f},{10.f,20.f}};
inline int shotAt(float t){for(int i=0;i<5;i++)if(t<ST[i].b-1e-4f)return i;return 4;}
