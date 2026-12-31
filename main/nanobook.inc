// SPDX-License-Identifier: Apache-2.0
// 只使用仓库默认分支，绝不从清单读取主机。/ Pin the host and use the repository default branch.
#define NB_RAW "https://gitee.com/api/v5/repos/rikkk413/nanobook/raw/"
#define NB_KEY PN_SD_PRIVATE "/nanobook.token"

static void nb_clear(online_t *s){
    volatile char *p=s->authorization;
    for(size_t i=0;i<sizeof s->authorization;i++)p[i]=0;
}

// 个性化只修改局部镜像，源码始终保留空槽。/ Provision only a local image, never this source.
static const char nb_slot[150] __attribute__((used))="NB2_UNPROVISIONED_SLOT_A87B4C9E";
static bool nb_load(online_t *s){
    nb_clear(s);
    char path[PN_UPLOAD_FILES_ROOT_MAX+sizeof(NB_KEY)+2];
    int n=snprintf(path,sizeof path,"%s/" NB_KEY,s->sd_root);
    if(n<=0 || (size_t)n>=sizeof path)return false;
    pn_media_lease_t lease;
    if(pn_media_acquire(s->sd_media,PN_MEDIA_READ,&lease)!=PN_OK)return false;
    int fd=open(path,O_RDONLY);
    char *auth=s->authorization;
    size_t used=0;
    bool complete=false;
    if(fd<0 && errno==ENOENT){
        const volatile char *slot=nb_slot;
        while(used<sizeof s->authorization-1 && slot[used]){
            auth[used]=slot[used];
            used++;
        }
        complete=slot[used]==0;
    }else if(fd>=0){
        while(used<sizeof s->authorization-1){
            ssize_t got=read(fd,auth+used,sizeof s->authorization-1-used);
            if(got<=0){complete=got==0;break;}
            used+=(size_t)got;
        }
        close(fd);
    }
    bool valid=pn_media_validate(s->sd_media,&lease)==PN_OK;
    (void)pn_media_release(s->sd_media,&lease);
    while(used && (auth[used-1]=='\r' || auth[used-1]=='\n'))auth[--used]=0;
    size_t begin=!strncmp(auth,"token ",6)?6:!strncmp(auth,"Bearer ",7)?7:0;
    bool ok=complete && valid && begin && used>=begin+8 && used<=begin+128;
    for(size_t i=begin;ok && i<used;i++){
        unsigned char c=auth[i];
        ok=(c>='A'&&c<='Z') || (c>='a'&&c<='z') || (c>='0'&&c<='9') || c=='_' || c=='-' || c=='.';
    }
    if(!ok)nb_clear(s);
    return ok;
}

static bool nb_url(online_t *s,const char *path){
    if(!path || strncmp(path,"assets/share/",13) || !path[13] || strstr(path,"..") ||
       strstr(path,"//") || strstr(path,"/./") || strpbrk(path,"\\?#%"))return false;
    if(pn_online_url_encode_path(path,s->enc_path,sizeof s->enc_path)!=PN_OK)return false;
    int n=snprintf(s->mirror_url,sizeof s->mirror_url,NB_RAW "%s",s->enc_path);
    return n>0 && (size_t)n<sizeof s->mirror_url;
}

static pn_status_t nb_catalog(online_t *s,pn_online_catalog_t *cat){
    for(unsigned i=0;i<cat->item_count;i++){
        pn_online_item_t *item=&cat->items[i];
        if(!item->has_sha256 || !nb_url(s,item->path))return PN_CORRUPT;
        item->gitee_url[0]=0;
    }
    for(unsigned i=0;i<cat->cat_count;i++){
        pn_online_category_t *c=&cat->categories[i];
        if(c->kind==PN_UPLOAD_BOOK)snprintf(c->title,sizeof c->title,"我的书籍与漫画");
    }
    return PN_OK;
}
