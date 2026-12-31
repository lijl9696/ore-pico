/* SPDX-License-Identifier: Apache-2.0
 * 中文：书签锁屏与离线黄历；所有数据均由控制层提供。/ English: bookmark lock and offline Chinese almanac; all data comes from controllers.
 * 版式：竖屏自上而下为农历、月度阅读热力图、最近阅读、阅读进度；无票根齿痕与静态图文。
 * Layout: lunar date, monthly reading heatmap, current book, reading progress, top to bottom; no ticket perforations or baked-in artwork text.
 */
#include "pn_bookmark_lock.h"
#include "pn_chinese_calendar.h"
#include "pn_brand.h"
#include "pn_widgets.h"
#include "pn_builtin_art.h"
#include <stdio.h>
#include <inttypes.h>
#include <string.h>

void pn_bookmark_lock_from_recent(pn_bookmark_lock_t *lock,const pn_catalog_item_t *last){
    *lock=(pn_bookmark_lock_t){.battery=-1};
    lock->progress_known=last->has_progress && last->progress<=10000;
    if(lock->progress_known)lock->basis=last->progress;
    if(!*last->name || strlen(last->name)>=sizeof lock->book.title){strcpy(lock->book.title,"最近阅读书籍");return;}
    strcpy(lock->book.title,last->name);
    char *dot=strrchr(lock->book.title,'.');if(dot && dot!=lock->book.title)*dot=0;
}

unsigned pn_bookmark_lock_month_days(unsigned year,unsigned month){
    static const unsigned days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(year<1970 || year>2100 || !month || month>12)return 0;
    return days[month-1]+(month==2 && year%4==0 && (year%100!=0 || year%400==0));
}
bool pn_bookmark_lock_date(uint32_t utc,unsigned *year,unsigned *month,unsigned *day,unsigned *weekday){
    if(!year || !month || !day || !weekday)return false;
    uint64_t days=((uint64_t)utc+8u*3600u)/86400u;unsigned week=(unsigned)((days+3u)%7u),y=1970,m=1;
    while(y<=2100){unsigned n=365+(y%4==0 && (y%100!=0 || y%400==0));if(days<n)break;days-=n;y++;}
    if(y>2100)return false;
    while(m<12 && days>=pn_bookmark_lock_month_days(y,m)){days-=pn_bookmark_lock_month_days(y,m);m++;}
    *year=y;*month=m;*day=(unsigned)days+1;*weekday=week;return true;
}
/// 用控制层确认的UTC毫秒结算本月按日阅读数据，失败保持空快照。
/// Settle the monthly per-day reading snapshot with controller-confirmed UTC milliseconds; leave it empty on failure.
void pn_bookmark_lock_month(pn_bookmark_lock_t *snapshot,const pn_reading_stats_t *stats,uint64_t utc_ms){
    if(!snapshot)return;
    snapshot->month=(pn_reading_month_t){0};
    unsigned year=0,month=0,day=0,weekday=0;
    if(!snapshot->date_known || !pn_bookmark_lock_date(snapshot->utc,&year,&month,&day,&weekday))return;
    unsigned days=pn_bookmark_lock_month_days(year,month);
    if(days)snapshot->month=pn_reading_stats_month(stats,utc_ms,month,day,days);
}
static void format_hm(char *out,size_t cap,uint64_t ms){
    uint64_t mins=ms/60000u;
    snprintf(out,cap,"%" PRIu64 ":%02u",mins/60u,(unsigned)(mins%60u));
}
/// 按峰值把当日时长映射到 5 级灰阶热力格；零值保持雾面空格。
/// Map dwell time to five heat shades relative to the month's peak; zero stays an empty fog cell.
static uint8_t heat_shade(uint64_t ms,uint64_t peak){
    if(!ms)return 14;
    static const uint8_t shades[5]={12,10,7,4,1};
    unsigned level=peak?(unsigned)(ms*5u/peak):0u;
    if(level>4u)level=4u;
    return shades[level];
}
/// 双线性采样把已验证书封缩放进任意矩形，附极浅纸面投影与细描边。
/// Bilinearly sample a verified cover into an arbitrary rect with a faint paper shadow and hairline edge.
static void cover_blit(pn_frame_t *frame,const pn_frame_t *cover,int x,int y,int w,int h,bool shadow){
    if(!frame || !cover || !cover->pixels || cover->width<2 || cover->height<2 || w<8 || h<8)return;
    if(shadow){pn_w_round_fill(frame,x+6,y+8,w,h,6,13);pn_w_round_fill(frame,x+3,y+4,w,h,6,14);}
    for(int dy=0;dy<h;dy++){
        float sy=(float)dy*(float)(cover->height-1)/(float)(h-1);
        int iy=(int)sy,ny=iy+1<cover->height?iy+1:iy;float fy=sy-(float)iy;
        for(int dx=0;dx<w;dx++){
            float sx=(float)dx*(float)(cover->width-1)/(float)(w-1);
            int ix=(int)sx,nx=ix+1<cover->width?ix+1:ix;float fx=sx-(float)ix;
            float top=pn_frame_get(cover,ix,iy)*(1.0f-fx)+pn_frame_get(cover,nx,iy)*fx;
            float bot=pn_frame_get(cover,ix,ny)*(1.0f-fx)+pn_frame_get(cover,nx,ny)*fx;
            pn_frame_pixel(frame,x+dx,y+dy,(uint8_t)(top*(1.0f-fy)+bot*fy+0.5f));
        }
    }
    pn_w_outline(frame,x,y,w,h,1,11);
}
/// 横屏画册书封（含纸张投影、书脊压痕与侧边页厚层次，零新增位图）。
/// Landscape editorial cover (layered shadow, spine crease and page-edge thickness; zero extra bitmaps).
static void folio_cover_blit(pn_frame_t *frame,const pn_frame_t *cover,int x,int y,int w,int h){
    if(!frame || !cover || !cover->pixels || cover->width<1 || cover->height<1 || w<8 || h<8)return;
    pn_w_round_fill(frame,x+8,y+10,w+4,h+2,6,13);
    pn_w_round_fill(frame,x+4,y+6,w+4,h+2,5,12);
    pn_frame_rect(frame,x+w,y+3,6,h-2,15);
    pn_frame_rect(frame,x+w+2,y+5,1,h-6,11);
    pn_frame_rect(frame,x+w+4,y+6,1,h-8,10);
    pn_frame_rect(frame,x+w+5,y+3,1,h-2,7);
    pn_frame_rect(frame,x+3,y+h,w+3,5,15);
    pn_frame_rect(frame,x+5,y+h+2,w-1,1,11);
    pn_frame_rect(frame,x+3,y+h+4,w+3,1,7);
    for(int dy=0;dy<h;dy++){
        float sy=(h>1)?((float)dy*(float)(cover->height-1)/(float)(h-1)):0.0f;
        int iy=(int)sy,ny=iy+1<cover->height?iy+1:iy;float fy=sy-(float)iy;
        for(int dx=0;dx<w;dx++){
            float sx=(w>1)?((float)dx*(float)(cover->width-1)/(float)(w-1)):0.0f;
            int ix=(int)sx,nx=ix+1<cover->width?ix+1:ix;float fx=sx-(float)ix;
            float top=pn_frame_get(cover,ix,iy)*(1.0f-fx)+pn_frame_get(cover,nx,iy)*fx;
            float bot=pn_frame_get(cover,ix,ny)*(1.0f-fx)+pn_frame_get(cover,nx,ny)*fx;
            uint8_t shade=(uint8_t)(top*(1.0f-fy)+bot*fy+0.5f);
            if(dx<3)shade=shade>4u?(uint8_t)(shade-4u):0u;
            else if(dx==4 && shade<14u)shade=(uint8_t)(shade+1u);
            pn_frame_pixel(frame,x+dx,y+dy,shade);
        }
    }
    pn_w_outline(frame,x,y,w,h,1,3);
}
/// 章节位置文案；无章节结构时回退到在读书签。/ Chapter position caption, falling back to a generic bookmark label.
static void chapter_line(const pn_bookmark_lock_t *s,char *out,size_t cap){
    if(s->count)snprintf(out,cap,"第 %zu / %zu 章",s->section+1,s->count);
    else snprintf(out,cap,"在读书签");
}
/// 字体大小自适应：逐级缩到宽度上限内，下限 24px。/ Shrink the type until it fits the width, floor 24px.
static int fitted_size(pn_font_t *font,const char *value,int size,int width,bool bold){
    for(;size>=24;size-=2){
        if(pn_font_size(font,size)!=PN_OK)return 24;
        int measured=0;
        if(pn_w_text_width_ex(font,value,bold,&measured)!=PN_OK)return size;
        if(measured<=width)return size;
    }
    return 24;
}
static const char *const WD[7]={"一","二","三","四","五","六","日"};

/// 竖屏书签：纯纸面四段编排（农历 / 月度热力图 / 最近阅读 / 阅读进度），不含票根齿痕。
/// Portrait bookmark: four clean paper sections without any ticket perforations.
#define BT(v,size,x,y,width,align,ink,bold) do {if(status==PN_OK){status=pn_font_size(font,size);if(status==PN_OK)status=pn_w_text_ex(font,frame,v,x,y,width,align,ink,bold);}}while(0)
static pn_status_t render_portrait_bookmark(const pn_bookmark_lock_t *s,const pn_frame_t *cover,pn_font_t *font,pn_frame_t *frame){
    int original=font->pixels;pn_status_t status=pn_bookmark_art_draw(frame);char line[192];
    unsigned year=0,month=0,day=0,weekday=0;
    pn_frame_t default_cover;if(!cover && *s->book.title && pn_builtin_cover_frame(s->book.title,&default_cover)==PN_OK)cover=&default_cover;
    bool dated=s->date_known && pn_bookmark_lock_date(s->utc,&year,&month,&day,&weekday);
    const char *title=*s->book.title?s->book.title:"暂无阅读信息";

    // 顶栏：品牌与电量，仅一条细分隔线。 / Header: brand and battery with a single hairline rule.
    BT("ORE · 阅读书签",18,36,64,300,PN_ALIGN_LEFT,3,true);
    if(s->battery>=0){snprintf(line,sizeof line,"%d%%",s->battery);BT(line,18,556,64,92,PN_ALIGN_RIGHT,4,false);
        pn_w_battery_status(frame,626,46,30,16,s->battery,false,3);}
    else BT("电量 —",18,556,64,92,PN_ALIGN_RIGHT,6,false);
    pn_frame_rect(frame,36,92,612,1,12);

    // ============ 01 农历：大号公历日 + 右侧农历信息列 ============
    BT("01  农历 / LUNAR",17,36,134,360,PN_ALIGN_LEFT,5,true);
    pn_frame_rect(frame,200,152,1,212,13);
    if(dated){
        snprintf(line,sizeof line,"%02u",day);BT(line,96,36,270,156,PN_ALIGN_LEFT,0,true);
        snprintf(line,sizeof line,"%04u · %02u",year,month);BT(line,20,36,312,156,PN_ALIGN_LEFT,4,false);
        snprintf(line,sizeof line,"星期%s",WD[weekday]);BT(line,20,36,346,156,PN_ALIGN_LEFT,5,false);
        pn_chinese_calendar_t cal;
        if(pn_chinese_calendar_lookup(year,month,day,&cal)==PN_OK){
            int lsize=fitted_size(font,cal.lunar,46,424,true);
            BT(cal.lunar,lsize,224,212,424,PN_ALIGN_LEFT,0,true);
            BT(cal.ganzhi,18,224,252,424,PN_ALIGN_LEFT,5,false);
            if(*cal.festival)snprintf(line,sizeof line,"%.64s · %.64s",cal.festival,cal.term);
            else snprintf(line,sizeof line,"%s",*cal.term?cal.term:"静心阅读");
            BT(line,20,224,294,424,PN_ALIGN_LEFT,2,false);
            if(*cal.yi)snprintf(line,sizeof line,"宜 %.160s",cal.yi);else snprintf(line,sizeof line,"宜 静心阅读");
            BT(line,18,224,336,424,PN_ALIGN_LEFT,6,false);
        }else{
            BT("暂无本地历表",30,224,212,424,PN_ALIGN_LEFT,2,true);
            BT("本地历表覆盖 1970—2100",18,224,252,424,PN_ALIGN_LEFT,6,false);
        }
    }else{
        BT("日期待校时",34,224,212,424,PN_ALIGN_LEFT,0,true);
        BT("联网校时后自动呈现农历、节气与月度阅读热力图",18,224,258,424,PN_ALIGN_LEFT,6,false);
        BT("—",96,36,270,156,PN_ALIGN_LEFT,8,true);
    }
    pn_frame_rect(frame,36,394,612,1,12);

    // ============ 02 月度阅读热力图：7 列 × 5/6 行灰阶格 ============
    BT("02  月度阅读热力图 / MONTH",17,36,436,420,PN_ALIGN_LEFT,5,true);
    const pn_reading_month_t *m=&s->month;
    uint64_t total_ms=0,peak=0;unsigned active_days=0;
    for(unsigned i=0;i<PN_READING_MONTH_DAYS;i++){uint64_t v=m->day_ms[i];total_ms+=v;if(v){active_days++;if(v>peak)peak=v;}}
    if(m->month){
        uint64_t mins=total_ms/60000u;
        if(mins>=60u)snprintf(line,sizeof line,"%u 月 · %" PRIu64 " 小时 %" PRIu64 " 分",m->month,mins/60u,mins%60u);
        else snprintf(line,sizeof line,"%u 月 · %" PRIu64 " 分",m->month,mins);
    }else snprintf(line,sizeof line,"校时后记录每日阅读");
    BT(line,17,440,436,208,PN_ALIGN_RIGHT,5,false);
    enum {HX=40,HP=86,HC=74,HY=496,HR=34,HH=28};
    for(unsigned i=0;i<7u;i++)BT(WD[i],16,HX+(int)i*HP,478,HC,PN_ALIGN_CENTER,i>=5u?7:5,false);
    unsigned days=m->days,first=m->first_weekday,today=m->today;
    if(days>PN_READING_MONTH_DAYS)days=PN_READING_MONTH_DAYS;
    if(m->month && days){
        for(unsigned d=1u;d<=days && status==PN_OK;d++){
            unsigned slot=first+(d-1u),row=slot/7u,col=slot%7u;
            if(row>=6u)break;
            int px=HX+(int)col*HP,py=HY+(int)row*HR;
            uint64_t ms=d<=today?m->day_ms[d-1u]:0u;
            uint8_t shade=heat_shade(ms,peak);
            pn_w_round_fill(frame,px,py,HC,HH,6,shade);
            if(d==today)pn_w_round_stroke(frame,px,py,HC,HH,6,1.5f,0);
            snprintf(line,sizeof line,"%u",d);
            BT(line,14,px,py+19,HC,PN_ALIGN_CENTER,shade<=4u?15:6,d==today);
        }
    }else{
        pn_w_round_fill(frame,40,496,606,204,10,14);
        BT("本月阅读足迹将在校时后点亮",20,60,600,566,PN_ALIGN_CENTER,6,false);
    }
    if(m->month)snprintf(line,sizeof line,"本月 %u 天有阅读",active_days);else snprintf(line,sizeof line,"暂无月度统计");
    BT(line,16,40,730,360,PN_ALIGN_LEFT,6,false);
    BT("少",15,438,730,28,PN_ALIGN_LEFT,6,false);
    for(unsigned i=0;i<5u;i++)pn_w_round_fill(frame,470+(int)i*24,716,16,16,4,(const uint8_t[]){14,12,10,7,1}[i]);
    BT("多",15,600,730,28,PN_ALIGN_LEFT,6,false);
    pn_frame_rect(frame,36,750,612,1,12);

    // ============ 03 最近阅读：书封 + 书名作者 + 章节位置卡片 ============
    BT("03  最近阅读 / CURRENT",17,36,792,420,PN_ALIGN_LEFT,5,true);
    pn_w_round_fill(frame,36,810,612,148,18,14);
    pn_w_round_stroke(frame,36,810,612,148,18,1.0f,12);
    if(cover)cover_blit(frame,cover,54,820,92,128,false);
    else{pn_w_round_fill(frame,54,820,92,128,8,13);pn_w_icon(frame,PN_ICON_SHELF,76,866,48,6);}
    int tsize=fitted_size(font,title,30,456,true);
    BT(title,tsize,170,866,456,PN_ALIGN_LEFT,0,true);
    BT(*s->book.author?s->book.author:"本地藏书",18,170,906,456,PN_ALIGN_LEFT,5,false);
    chapter_line(s,line,sizeof line);BT(line,18,170,942,340,PN_ALIGN_LEFT,4,false);
    BT("在 读",16,520,942,108,PN_ALIGN_RIGHT,5,true);
    pn_frame_rect(frame,36,978,612,1,12);

    // ============ 04 阅读进度：大号百分比 + 16 段进度条 + 累计统计 ============
    BT("04  阅读进度 / PROGRESS",17,36,1020,420,PN_ALIGN_LEFT,5,true);
    pn_w_book_percent(line,sizeof line,s->progress_known?s->basis:PN_RECENT_UNKNOWN_PROGRESS);
    BT(line,64,36,1100,250,PN_ALIGN_LEFT,0,true);
    BT("已读",18,36,1136,250,PN_ALIGN_LEFT,5,false);
    unsigned filled=s->progress_known?(16u*(s->basis<=10000u?s->basis:10000u)+5000u)/10000u:0u;
    for(unsigned i=0;i<16u;i++)pn_w_round_fill(frame,300+(int)i*21,1048,17,22,4,i<filled?1:13);
    if(s->progress_known){
        unsigned shown=(s->basis<=10000u?s->basis:10000u)/10u,rem=1000u-shown;
        snprintf(line,sizeof line,"余 %u.%u%%",rem/10u,rem%10u);
    }else snprintf(line,sizeof line,"书签待续");
    BT(line,22,300,1100,336,PN_ALIGN_LEFT,3,true);
    if(s->reading.known){char bhm[24];format_hm(bhm,sizeof bhm,s->reading.total_ms);
        snprintf(line,sizeof line,"累计 %s · %" PRIu64 " 翻页",bhm,s->reading.total_turns);}
    else snprintf(line,sizeof line,"拾起上次的阅读");
    BT(line,18,300,1136,336,PN_ALIGN_LEFT,5,false);
    pn_frame_rect(frame,36,1170,612,1,12);
    BT("LESS NOISE, PURE ORE.",17,36,1202,420,PN_ALIGN_LEFT,5,true);
    snprintf(line,sizeof line,"v%s",PN_PRODUCT_VERSION);BT(line,16,556,1202,92,PN_ALIGN_RIGHT,6,false);
#undef BT
    pn_status_t restored=pn_font_size(font,original);
    return status==PN_OK?restored:status;
}

/// 横屏书签：左页最近阅读与阅读进度，右页农历与月度热力图，同样不含票根装饰。
/// Landscape bookmark: current book + progress on the left, lunar date + monthly heatmap on the right.
#define LT(v,size,x,y,width,align,ink,bold) do {if(status==PN_OK){status=pn_font_size(font,size);if(status==PN_OK)status=pn_w_text_ex(font,frame,v,x,y,width,align,ink,bold);}}while(0)
static pn_status_t render_landscape_bookmark(const pn_bookmark_lock_t *s,const pn_frame_t *cover,pn_font_t *font,pn_frame_t *frame){
    int original=font->pixels;pn_status_t status=PN_OK;char line[192];unsigned year=0,month=0,day=0,weekday=0;
    pn_frame_clear(frame,15);
    pn_frame_t default_cover;if(!cover && *s->book.title && pn_builtin_cover_frame(s->book.title,&default_cover)==PN_OK)cover=&default_cover;
    bool dated=s->date_known && pn_bookmark_lock_date(s->utc,&year,&month,&day,&weekday);
    const char *title=*s->book.title?s->book.title:"暂无阅读信息";

    // 左页：最近阅读 + 阅读进度 / Left folio: current book and progress
    pn_frame_rect(frame,0,0,468,684,14);
    pn_frame_rect(frame,468,0,1,684,11);
    LT("ORE · 最近阅读",17,40,48,240,PN_ALIGN_LEFT,3,true);
    chapter_line(s,line,sizeof line);LT(line,16,264,48,164,PN_ALIGN_RIGHT,5,false);
    pn_frame_rect(frame,40,62,388,1,12);
    if(cover)folio_cover_blit(frame,cover,126,84,216,300);
    else{pn_w_round_fill(frame,130,90,216,300,8,12);pn_w_round_fill(frame,126,84,216,300,8,15);
        pn_w_round_stroke(frame,126,84,216,300,8,1.5f,6);pn_w_icon(frame,PN_ICON_SHELF,202,202,64,6);}
    int tsize=fitted_size(font,title,28,380,true);
    LT(title,tsize,44,444,380,PN_ALIGN_CENTER,0,true);
    LT(*s->book.author?s->book.author:"本地藏书",18,44,480,380,PN_ALIGN_CENTER,5,false);
    pn_frame_rect(frame,48,512,372,1,12);
    pn_w_book_percent(line,sizeof line,s->progress_known?s->basis:PN_RECENT_UNKNOWN_PROGRESS);
    LT(line,44,48,570,240,PN_ALIGN_LEFT,0,true);
    unsigned filled=s->progress_known?(16u*(s->basis<=10000u?s->basis:10000u)+5000u)/10000u:0u;
    for(unsigned i=0;i<16u;i++)pn_w_round_fill(frame,48+(int)i*21,584,17,18,4,i<filled?1:12);
    if(s->reading.known){char bhm[24];format_hm(bhm,sizeof bhm,s->reading.total_ms);
        snprintf(line,sizeof line,"累计 %s · %" PRIu64 " 翻页",bhm,s->reading.total_turns);}
    else snprintf(line,sizeof line,"拾起上次的阅读");
    LT(line,16,48,640,372,PN_ALIGN_LEFT,5,false);
    LT("LESS NOISE, PURE ORE.",15,40,668,388,PN_ALIGN_LEFT,6,false);

    // 右页：农历 + 月度阅读热力图 / Right folio: lunar date and monthly heatmap
    LT("ORE · 农历 / LUNAR",17,512,48,300,PN_ALIGN_LEFT,3,true);
    if(s->battery>=0){snprintf(line,sizeof line,"%d%%",s->battery);LT(line,17,1080,48,92,PN_ALIGN_RIGHT,4,false);
        pn_w_battery_status(frame,1138,32,34,18,s->battery,false,3);}
    else LT("电量 —",17,1040,48,132,PN_ALIGN_RIGHT,6,false);
    pn_frame_rect(frame,512,62,660,1,12);
    if(dated){
        snprintf(line,sizeof line,"%02u",day);LT(line,92,512,190,140,PN_ALIGN_LEFT,0,true);
        snprintf(line,sizeof line,"%04u 年 %u 月 · 星期%s",year,month,WD[weekday]);LT(line,22,672,122,500,PN_ALIGN_LEFT,3,false);
        pn_chinese_calendar_t cal;
        if(pn_chinese_calendar_lookup(year,month,day,&cal)==PN_OK){
            int lsize=fitted_size(font,cal.lunar,40,500,true);
            LT(cal.lunar,lsize,672,176,500,PN_ALIGN_LEFT,0,true);
            LT(cal.ganzhi,17,672,208,500,PN_ALIGN_LEFT,5,false);
            if(*cal.festival)snprintf(line,sizeof line,"%.64s · %.64s",cal.festival,cal.term);
            else snprintf(line,sizeof line,"%s",*cal.term?cal.term:"静心阅读");
            LT(line,18,672,240,500,PN_ALIGN_LEFT,2,false);
            if(*cal.yi)snprintf(line,sizeof line,"宜 %.160s",cal.yi);else snprintf(line,sizeof line,"宜 静心阅读");
            LT(line,17,672,268,500,PN_ALIGN_LEFT,6,false);
        }else LT("暂无本地历表",25,672,176,500,PN_ALIGN_LEFT,2,true);
    }else{
        LT("日期待校时",30,512,150,660,PN_ALIGN_LEFT,0,true);
        LT("联网校时后自动呈现农历节气与月度阅读热力图",18,512,196,660,PN_ALIGN_LEFT,6,false);
    }
    pn_frame_rect(frame,512,282,660,1,12);

    const pn_reading_month_t *m=&s->month;
    uint64_t total_ms=0,peak=0;unsigned active_days=0;
    for(unsigned i=0;i<PN_READING_MONTH_DAYS;i++){uint64_t v=m->day_ms[i];total_ms+=v;if(v){active_days++;if(v>peak)peak=v;}}
    LT("月度阅读热力图 / MONTH",17,512,314,400,PN_ALIGN_LEFT,5,true);
    if(m->month)snprintf(line,sizeof line,"%u 月 · %u 天有阅读",m->month,active_days);
    else snprintf(line,sizeof line,"校时后记录每日阅读");
    LT(line,17,940,314,232,PN_ALIGN_RIGHT,5,false);
    enum {LX=512,LP=94,LC=78,LY=350,LR=48,LH=38};
    for(unsigned i=0;i<7u;i++)LT(WD[i],15,LX+(int)i*LP,344,LC,PN_ALIGN_CENTER,i>=5u?7:5,false);
    unsigned days=m->days,first=m->first_weekday,today=m->today;
    if(days>PN_READING_MONTH_DAYS)days=PN_READING_MONTH_DAYS;
    if(m->month && days){
        for(unsigned d=1u;d<=days && status==PN_OK;d++){
            unsigned slot=first+(d-1u),row=slot/7u,col=slot%7u;
            if(row>=6u)break;
            int px=LX+(int)col*LP,py=LY+(int)row*LR;
            uint64_t ms=d<=today?m->day_ms[d-1u]:0u;
            uint8_t shade=heat_shade(ms,peak);
            pn_w_round_fill(frame,px,py,LC,LH,6,shade);
            if(d==today)pn_w_round_stroke(frame,px,py,LC,LH,6,1.5f,0);
            snprintf(line,sizeof line,"%u",d);
            LT(line,15,px,py+26,LC,PN_ALIGN_CENTER,shade<=4u?15:6,d==today);
        }
    }else{
        pn_w_round_fill(frame,LX,LY,654,LH*6,10,14);
        LT("本月阅读足迹将在校时后点亮",20,560,510,560,PN_ALIGN_CENTER,6,false);
    }
    uint64_t mins=total_ms/60000u;
    snprintf(line,sizeof line,"本月累计 %" PRIu64 " 分",mins);
    LT(line,16,512,668,300,PN_ALIGN_LEFT,6,false);
    for(unsigned i=0;i<5u;i++)pn_w_round_fill(frame,960+(int)i*24,652,16,16,4,(const uint8_t[]){14,12,10,7,1}[i]);
    LT("多",15,1088,668,84,PN_ALIGN_RIGHT,6,false);
#undef LT
    pn_status_t restored=pn_font_size(font,original);
    return status==PN_OK?restored:status;
}

pn_status_t pn_bookmark_lock_render(const pn_bookmark_lock_t *s,const pn_frame_t *cover,pn_font_t *font,const char *hint,pn_frame_t *frame){
    (void)hint;
    if(!s || !font || !font->impl || !frame || !frame->pixels ||
       s->basis>10000 || s->battery>100 || (s->count && s->section>=s->count) ||
       (cover && (!cover->pixels || cover->width!=PN_COVER_WIDTH || cover->height!=PN_COVER_HEIGHT || cover->stride!=PN_COVER_WIDTH/2)))return PN_INVALID;
    if(frame->width==1216 && frame->height==684 && frame->stride==608)return render_landscape_bookmark(s,cover,font,frame);
    if(frame->width!=684 || frame->height!=1216 || frame->stride!=342)return PN_INVALID;
    return render_portrait_bookmark(s,cover,font,frame);
}
