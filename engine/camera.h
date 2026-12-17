#ifndef CAMERA_H
#define CAMERA_H
/* 단위는 픽셀. 추적 구간 안에서 방향을 바꿔도 화면은 흔들리지 않는다. */
typedef struct {
    int x,limit,left,right;
} Camera;
void camera_init(Camera *c,int world_width,int view_width,int margin);
void camera_follow(Camera *c,int anchor_x);
int camera_rise(int feet_y);
#endif
