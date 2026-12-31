/* SPDX-License-Identifier: Apache-2.0
 * 中文：本地书签锁屏快照与纯绘制。/ English: local bookmark lock snapshot and drawing only.
 */
#pragma once
#include "pn_cover.h"
#include "pn_font.h"
#include "pn_reading_stats.h"

/// 控制层提供最后确认的数据，不读书或硬件。/ Last confirmed data supplied by the controller, without book or hardware reads.
typedef struct {
    pn_book_display_t book; ///< 本地作品名/作者，空标题表示未阅读 / Local title/author; empty title means no reading yet
    unsigned basis; ///< 来源字节估算进度0..10000 / Source-byte estimated progress, 0..10000
    size_t section,count; ///< 已确认章节，从0开始；count=0无章节 / Confirmed zero-based section; count=0 without sections
    bool progress_known; ///< 进度确实来自已呈现位置 / Progress comes from a presented position
    bool date_known; ///< 仅控制层确认的UTC可设为true / True only for controller-confirmed UTC
    uint32_t utc; ///< 已确认UTC秒，显示固定UTC+8 / Confirmed UTC seconds, displayed at UTC+8
    int battery; ///< 0..100，负数未知 / 0..100, negative when unknown
    pn_reading_summary_t reading; ///< 控制层结算的正文停留和确认翻页 / Controller-settled body dwell and confirmed turns
    pn_reading_month_t month; ///< 当月按日阅读热力图数据 / Per-day reading heatmap for the current month
    char quote[160]; ///< 可选锁屏金句/寄语 / Optional lockscreen motto
} pn_bookmark_lock_t;
/// 重启后用最近阅读恢复书名和全书进度。/ Restore title and book progress from recents after reboot.
void pn_bookmark_lock_from_recent(pn_bookmark_lock_t *lock,const pn_catalog_item_t *last);
/// 公历年月日与周一为0的星期，支持1970..2100；失败不改输出。/ Gregorian date and Monday-zero weekday, 1970..2100; failure leaves outputs unchanged.
bool pn_bookmark_lock_date(uint32_t utc,unsigned *year,unsigned *month,unsigned *day,unsigned *weekday);
/// 公历每月天数，非法日期返回0。/ Gregorian month length, zero for invalid year/month.
unsigned pn_bookmark_lock_month_days(unsigned year,unsigned month);
/// 用控制层确认的UTC毫秒填充当月热力图快照；未校时或越界时保持空快照。/ Fill the monthly heatmap with controller-confirmed UTC milliseconds; empty when unclocked or out of range.
void pn_bookmark_lock_month(pn_bookmark_lock_t *,const pn_reading_stats_t *,uint64_t utc_ms);
/// 只画684×1216或1216×684帧，cover可NULL或184×256已验证缩略图；不分配帧、不读文件、不写进度，恢复字号。
/// Draw a 684x1216 or 1216x684 frame; cover is NULL or a verified 184x256 thumbnail; no allocation, file reads or progress writes; restores font size.
pn_status_t pn_bookmark_lock_render(const pn_bookmark_lock_t *snapshot,const pn_frame_t *cover,pn_font_t *font,const char *hint,pn_frame_t *frame);
