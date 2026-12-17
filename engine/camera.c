#include "camera.h"

void camera_init(Camera *c,int world_width,int view_width,int margin)
{
    c->x=0;
    c->limit=world_width>view_width?world_width-view_width:0;
    c->left=margin;
    c->right=view_width-margin;
}
void camera_follow(Camera *c,int anchor)
{
    if(anchor-c->x>c->right) c->x=anchor-c->right;
    if(anchor-c->x<c->left) c->x=anchor-c->left;
    if(c->x>c->limit) c->x=c->limit;
    if(c->x<0) c->x=0;
}

/* Ease into upward tracking. Keep ordinary jumps on flat ground still. */
int camera_rise(int feet_y)
{
    int d=112-feet_y;
    if(d<=0) return 0;
    if(d>=80) return 72-feet_y;
    return d*d/160;
}
