#ifndef UI_APP_MARLIN_H
#define UI_APP_MARLIN_H

#ifdef __cplusplus
extern "C" {
#endif

#define UI_SD_MAX		24
#define UI_SD_NAME_LEN	48
#define UI_SD_DISP_LEN	28

typedef struct {
	int active;			/* 1=打印中（文件区改状态面板） */
	int batch;			/* 1=已发 M752 批量 */
	char name[UI_SD_DISP_LEN];
	int plan;			/* 计划次数：0=无限，1..99 */
	int done;			/* 已完成件数 */
	unsigned piece_ms;		/* 最近一件用时 ms（0=尚无完整件） */
	unsigned cur_ms;		/* 当前件已用时 ms */
	unsigned eta_ms;		/* 预计剩余完成 ms（0=未知/无限） */
	int pct;			/* M27 进度 0..100，-1 未知 */
	unsigned long sd_cur;		/* M27 已读字节 */
	unsigned long sd_total;		/* M27 文件总字节（0=未知） */
	int dirty;			/* UI 需刷新 */
} ui_print_st_t;

/* 排序打印队列项（按点选顺序） */
typedef struct {
	char path[UI_SD_NAME_LEN];
	char name[UI_SD_DISP_LEN];
	int repeat;			/* 0=无限，1..99 */
} ui_print_q_item_t;

void ui_marlin_send(const char *gcode_line); /* 须以 \n 结尾或自动补 */
void ui_marlin_sd_request(void);
void ui_marlin_sd_poll(void); /* 超时重试 M20 + 周期探测插拔 */
int ui_marlin_sd_on_rx(const char *line); /* 1=已消费 */
void ui_marlin_note_rx(const char *line); /* 任意 RX：联机/打印完成监视 */
void ui_marlin_link_poll(void);
int ui_marlin_link_online(void);
void ui_marlin_print_cancel_watch(void); /* M25 停止时清打印监视 */
/* 坐标：周期 M114 + 解析，供顶栏显示 */
void ui_marlin_pos_poll(void);
void ui_marlin_pos_kick(void); /* 移动/回零后尽快再问一次 */
void ui_marlin_pos_pause(int on); /* 点动长按时暂停 M114，避免堵串口队列 */
const char *ui_marlin_pos_x(void);
const char *ui_marlin_pos_y(void);
const char *ui_marlin_pos_z(void);
/* 热端温度：M155 自动上报 + M105 兜底；tool=0/1，未知为 -1 */
int ui_marlin_temp_cur(int tool);
int ui_marlin_temp_tgt(int tool);
int ui_marlin_temp_take_dirty(void);
void ui_marlin_temp_poll(void);
void ui_marlin_temp_kick(void); /* 调温后尽快再问一次 */
void ui_marlin_temp_set(int tool, int celsius); /* M104 Tn Snnn，0..UI_TEMP_MAX */

#define UI_TEMP_MAX		100	/* 系统上限 100℃；主板 MAXTEMP-OVERSHOOT 同为 100 */
int ui_marlin_sd_take_dirty(void);
int ui_marlin_sd_busy(void);
int ui_marlin_sd_count(void);
const char *ui_marlin_sd_name(int i);
const char *ui_marlin_sd_path(int i);
int ui_marlin_sd_is_dir(int i);
void ui_marlin_sd_select(int i); /* 选中发 M23；i<0 取消选中 */
/* repeat: 1=单次；0=无限；2..99=批量次数。批量走 M751+M752 C + M23/M24 */
void ui_marlin_sd_print(int i, int repeat);
/* 按序打印多个文件；每项独立 repeat；当前项完成后自动开下一项 */
void ui_marlin_sd_print_queue(const ui_print_q_item_t *items, int n);
void ui_marlin_print_stop(void); /* 立即停止：M753 + M524 + M25（含无限次/批量） */
void ui_marlin_print_poll(void); /* 打印中轮询 M27 / 刷新计时 */
int ui_marlin_print_active(void);
int ui_marlin_print_take_dirty(void);
const ui_print_st_t *ui_marlin_print_status(void);
int ui_marlin_take_filament_pause(void); /* 打印中断料已原地暂停 */
int ui_marlin_take_no_filament(void);    /* 启动/续打时仍无料 */
void ui_marlin_print_resume(void);       /* 上料后继续：M412 R + M24 */

#ifdef __cplusplus
}
#endif

#endif
