    for(int s=0;s<p->skeleton->slotsCount;s++){
        spSlot *slot=p->skeleton->drawOrder[s];spAttachment *a=slot->attachment;
        if(!a)continue;
        float *uv=NULL,r=1,g=1,b=1,alpha=1;int count=0,n=0,*indices=NULL;void *region=NULL;
        int quad[]={0,1,2,2,3,0};
        if(a->type==SP_ATTACHMENT_REGION){spRegionAttachment *m=(void*)a;n=8;uv=m->uvs;indices=quad;count=6;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else if(a->type==SP_ATTACHMENT_MESH){spMeshAttachment *m=(void*)a;n=m->verticesCount;uv=m->uvs;indices=m->triangles;count=m->trianglesCount;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else if(a->type==SP_ATTACHMENT_SKINNED_MESH){spSkinnedMeshAttachment *m=(void*)a;n=m->uvsCount;uv=m->uvs;indices=m->triangles;count=m->trianglesCount;region=m->rendererObject;r=m->r;g=m->g;b=m->b;alpha=m->a;}
        else continue;
        if(!region||n<=0||alpha*slot->a*p->skeleton->a<=0)continue;
        if((size_t)n>p->capacity)return;
        if(a->type==SP_ATTACHMENT_REGION)spRegionAttachment_computeWorldVertices((void*)a,slot->bone,p->vertices);
        else if(a->type==SP_ATTACHMENT_MESH)spMeshAttachment_computeWorldVertices((void*)a,slot,p->vertices);
        else spSkinnedMeshAttachment_computeWorldVertices((void*)a,slot,p->vertices);
        uint32_t color=(channel(alpha*slot->a*p->skeleton->a)<<24)|(channel(r*slot->r*p->skeleton->r)<<16)|(channel(g*slot->g*p->skeleton->g)<<8)|channel(b*slot->b*p->skeleton->b);
        osp_texture *texture=((spAtlasRegion*)region)->page->rendererObject;
        for(int i=0;i+2<count;i+=3){osp_vertex v[3];int valid=1;
            for(int j=0;j<3;j++){int k=indices[i+j]*2;if(k<0||k+1>=n){valid=0;break;}v[j]=(osp_vertex){p->x+p->vertices[k]*p->scale,p->y-p->vertices[k+1]*p->scale,uv[k],uv[k+1],color,0};}
            if(valid)osp_triangle(p->pixels,p->width,p->height,texture,v,slot->data->additiveBlending);
        }
    }
