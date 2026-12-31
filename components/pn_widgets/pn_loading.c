/*
 * SPDX-FileCopyrightText: 2026 Ore contributors
 * SPDX-License-Identifier: Apache-2.0
 * 中文：Ore 字标等待画面；构建时预缩放的 64×36 灰阶位图，整数 4 倍绘制，无解码或堆分配。
 * English: Ore wordmark waiting view; build-time prescaled 64x36 gray bitmap drawn at integer 4x scale, no decoding or allocation.
 */
#include "pn_widgets.h"
#include "pn_ore_logo.inc"

static void pixel(pn_frame_t *f,int x,int y,int px,int py,int w,int h,uint8_t ink){pn_frame_rect(f,x+px*4,y+py*4,w*4,h*4,ink);}
void pn_w_loading_ore(pn_frame_t *f,int x,int y,unsigned phase){
    if(!f || !f->pixels)return;
    // 只落墨于非纸白像素，保留嵌入式等待框的细边。/ Ink only non-white pixels so the embedded waiting card keeps its hairline border.
    for(unsigned py=0;py<PN_ORE_LOGO_HEIGHT;py++)for(unsigned px=0;px<PN_ORE_LOGO_WIDTH;px++){
        uint8_t ink=pn_ore_logo_pixels[py*PN_ORE_LOGO_WIDTH+px];
        if(ink<15)pixel(f,x,y,(int)px,(int)py,1,1,ink);
    }
    // 字标下方四个进度点随姿态流动，短等待也有可见变化。/ Four progress dots under the wordmark cycle with the pose so even short waits show motion.
    for(unsigned i=0;i<4;i++)pixel(f,x,y,25+(int)i*5,32,2,2,i==phase%4?0:10);
}
void pn_w_loading_pose(pn_frame_t *f,int y,unsigned phase){
    if(!f || !f->pixels)return;
    if(y<0)y=(f->height-PN_UI_LOADING_HEIGHT)/2;
    y+=20;
    int x=f->width/2-128;
    // 只清除插画实际边界，保留嵌入式卡片上沿；各姿态共用该范围。/ Clear only the shared artwork bounds, retaining the embedded card's top border across all poses.
    pn_frame_rect(f,x+8,y+4,240,136,15);pn_w_loading_ore(f,x,y,phase);
}
void pn_loading_motion_begin(pn_loading_motion_t *m,uint64_t now){if(m){m->last_ms=now;m->phase=0;m->active=true;m->advanced=false;}}
bool pn_loading_motion_poll(pn_loading_motion_t *m,uint64_t now){
    if(!m || !m->active)return false;
    if(now<m->last_ms){m->last_ms=now;return false;}
    if(now-m->last_ms<(m->advanced?750u:100u))return false;
    // 第一次直接推进到第二点，让短开书也有可见变化；之后恢复四点循环。/ Start on the second dot so short openings show a change, then resume the four-dot cycle.
    m->last_ms=now;m->phase=m->advanced?(m->phase+1)%4:2;m->advanced=true;return true;
}
