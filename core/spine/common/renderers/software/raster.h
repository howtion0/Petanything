#include "openspine/openspine.h"
typedef struct {float x,y,u,v;uint32_t light,dark;} osp_vertex;
void osp_triangle(uint16_t*,int,int,const osp_texture*,const osp_vertex[3],int);
