#include "ui_marlin.h"
#include "ui_notify.h"
#include "ui_str.h"
#include "mks_tft_com.h"
#include "mks_tft_fifo.h"
#include "MKS_USART2_IT.h"
#include "time_tick.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

typedef enum { SD_IDLE = 0, SD_WAIT_BEGIN, SD_LISTING } sd_st_t;

static sd_st_t s_st;
static int s_count, s_dirty;
static int s_dir[UI_SD_MAX];
static char s_path[UI_SD_MAX][UI_SD_NAME_LEN];
static char s_name[UI_SD_MAX][UI_SD_DISP_LEN];
static unsigned int s_req_tick;
static int s_retry;
static int s_sd_present = -1;	/* -1未知 0无卡 1有卡 */
static unsigned s_sd_probe_t;
static volatile int s_evt_sd_in;	/* 卡插入：提示 + 刷列表 */
static volatile int s_evt_sd_out;	/* 卡拔出：提示 + 清空列表 */
static volatile int s_evt_sd_refresh; /* 仅刷列表（首次探测有卡） */

/* 联机 / 打印完成：中断只改标志，poll 里发通知 */
static volatile int s_link_online;
static volatile unsigned int s_link_rx_tick;
static volatile int s_evt_link_ok;
static volatile int s_evt_link_lost;
static volatile int s_evt_print_done;
static int s_print_watch;
static int s_link_boot_grace; /* 开机宽限，避免误报 */

#define UI_SD_RETRY_MS	2500
#define UI_SD_MAX_RETRY	8
#define UI_SD_PROBE_MS	5000	/* 周期 M21 探测卡插拔 */
#define UI_LINK_LOST_MS	8000	/* 无 RX 判定掉线；过短会在换件/M84 后误报 */
#define UI_LINK_BOOT_MS	8000
#define UI_LINK_POST_JOB_MS	15000	/* 打完/弹出后主板常安静数秒，勿立刻判掉线 */
#define UI_POS_POLL_MS	400
#define UI_LINK_PING_MS	1500	/* 在线时主动轻量探活 */
#define UI_LINK_OFFLINE_PING_MS	2000
#define UI_M27_POLL_MS	2000
#define UI_PRINT_RX_GRACE_MS	2500	/* 新任务启动后、未见 busy 前，忽略上一轮收尾残留 */
#define UI_PRINT_NEXT_DELAY_MS	800	/* 队列切换：等主板收尾后再开下一项 */
#define UI_TEMP_STALE_MS	4000	/* 自动上报丢失后补发 M105 */
#define UI_TEMP_HOLD_MS	3000	/* 刚发 M104 后，忽略回读把设定改成当前温度 */

/* M114 解析结果（逻辑坐标字符串） */
static char s_pos_x[12] = "0.00";
static char s_pos_y[12] = "0.00";
static char s_pos_z[12] = "0.00";
static unsigned s_pos_tick;
static int s_pos_kick;
static int s_pos_allow;		/* 已弹出「已连接」后再问坐标 */
static int s_link_notified;	/* 避免重复弹联机窗 */
static int s_pos_paused;	/* 移动点动期间暂停 M114 */

/* 打印状态（本地计时 + 串口 Batch count / M27） */
static ui_print_st_t s_job;
static unsigned s_piece_t0;
static unsigned s_job_t0;	/* 本次任务启动时刻 */
static unsigned s_m27_tick;
static int s_m27_armed;		/* 本件已见过 <100% 进度，才采信 100% */
static volatile int s_job_live;	/* 本件已见 busy / 进度，收尾不再当残留 */

/* 排序打印运行队列（路径快照，避免列表刷新打乱下标） */
static ui_print_q_item_t s_run_q[UI_SD_MAX];
static int s_run_q_n;
static int s_run_q_i;
static int s_queue_running;		/* 队列任务未全部结束（含切换间隙） */
static volatile int s_evt_print_next; /* IRQ 里只置位，poll 里真正开下一项 */
static unsigned s_print_next_due;
static volatile unsigned s_job_end_tick; /* 任务结束时刻，用于掉线宽限 */

/* 热端温度：IRQ 只改数值/脏位，主循环刷屏 */
static volatile int s_temp_cur[2] = { -1, -1 };
static volatile int s_temp_tgt[2] = { -1, -1 };
static volatile int s_temp_dirty;
static unsigned s_temp_tick;
static unsigned s_temp_hold_tick[2];
static int s_temp_armed;
static int s_temp_kick;

/* 断料：IRQ 置事件，主循环弹窗 */
static volatile int s_evt_filament_pause;
static volatile int s_evt_no_filament;
static volatile int s_filament_paused;

static void print_clear_run_q(void)
{
	s_run_q_n = 0;
	s_run_q_i = 0;
	s_queue_running = 0;
	s_evt_print_next = 0;
	s_print_next_due = 0;
}

static void print_launch_path(const char *path, const char *name, int repeat);

/* 轮询类指令：等 ok 期间不要再塞队列，否则 15 槽很快塞满，点屏无动作 */
static int uart_can_poll(void)
{
	if (usart2Data.prWaitStatus != pr_wait_idle)
		return 0;
	if (checkFIFO(&gcodeCmdTxFIFO) == fifo_full)
		return 0;
	return 1;
}

void ui_marlin_send(const char *gcode_line)
{
	char buf[FIFO_SIZE];
	int n;

	if (!gcode_line || !gcode_line[0])
		return;
	strncpy(buf, gcode_line, sizeof(buf) - 2);
	buf[sizeof(buf) - 2] = 0;
	n = (int)strlen(buf);
	if (n == 0)
		return;
	if (buf[n - 1] != '\n') {
		buf[n] = '\n';
		buf[n + 1] = 0;
	}
	if (pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)buf) == fifo_full) {
		ui_marlin_uart_resume();
		(void)pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)buf);
	}
}

static void make_name(const char *path, char *out, int out_len, int is_dir)
{
	const char *basep = path, *p, *dot;
	int n, keep, i;

	if (!path || !out || out_len < 2) {
		if (out && out_len > 0) out[0] = 0;
		return;
	}
	for (p = path; *p; p++)
		if (*p == '/' || *p == '\\')
			basep = p + 1;
	if (!basep[0])
		basep = path;
	n = (int)strlen(basep);
	/* 文件只显示主名，去掉 .gcode/.gco 等后缀；目录保留原名 */
	if (!is_dir && n > 0) {
		dot = 0;
		for (p = basep; *p; p++)
			if (*p == '.')
				dot = p;
		if (dot && dot > basep)
			n = (int)(dot - basep);
	}
	keep = out_len - 1;
	if (n > keep) {
		if (keep > 3) {
			memcpy(out, basep, keep - 2);
			out[keep - 2] = '.';
			out[keep - 1] = '.';
			out[keep] = 0;
		} else {
			memcpy(out, basep, keep);
			out[keep] = 0;
		}
	} else {
		for (i = 0; i < n; i++)
			out[i] = (char)toupper((unsigned char)basep[i]);
		out[n] = 0;
	}
}

void ui_marlin_sd_request(void)
{
	/* 保持旧列表显示，收到 Begin 再清空，End 再刷新，避免闪空 */
	s_st = SD_WAIT_BEGIN;
	s_retry = 0;
	s_req_tick = getTick();
	ui_marlin_send("M21");
	ui_marlin_send("M20");
}

/* 清空本地文件列表（卡拔出） */
static void sd_clear_list(void)
{
	s_st = SD_IDLE;
	s_retry = 0;
	s_count = 0;
	memset(s_path, 0, sizeof(s_path));
	memset(s_name, 0, sizeof(s_name));
	memset(s_dir, 0, sizeof(s_dir));
	s_dirty = 1;
}

/* 主板 SD 插拔消息（IRQ 内只改标志） */
static void sd_note_media(const char *line)
{
	int prev;

	if (!line)
		return;
	if (strstr(line, "SD card ok")) {
		prev = s_sd_present;
		s_sd_present = 1;
		if (prev == 0) {
			s_evt_sd_in = 1;	/* 拔→插：提示并刷列表 */
		} else if (prev < 0) {
			s_evt_sd_refresh = 1; /* 首次有卡：只刷列表不弹窗 */
		}
		return;
	}
	if (strstr(line, "SD card released") || strstr(line, "No SD card")) {
		prev = s_sd_present;
		if (prev != 0) {
			s_sd_present = 0;
			sd_clear_list();
			if (prev == 1)
				s_evt_sd_out = 1;
		} else {
			s_sd_present = 0;
		}
	}
}

void ui_marlin_sd_poll(void)
{
	unsigned now;

	/* 处理插拔事件（主循环） */
	if (s_evt_sd_in) {
		s_evt_sd_in = 0;
		ui_notify_push(UISTR_NTF_SD_IN, 1);
		ui_marlin_sd_request();
	}
	if (s_evt_sd_out) {
		s_evt_sd_out = 0;
		ui_notify_push(UISTR_NTF_SD_OUT, 2);
	}
	if (s_evt_sd_refresh) {
		s_evt_sd_refresh = 0;
		if (s_st == SD_IDLE)
			ui_marlin_sd_request();
	}

	if (s_st != SD_IDLE) {
		if (getTickDiff(getTick(), s_req_tick) < UI_SD_RETRY_MS)
			return;
		if (s_retry >= UI_SD_MAX_RETRY) {
			s_st = SD_IDLE;
			s_dirty = 1;
			return;
		}
		s_retry++;
		s_st = SD_WAIT_BEGIN;
		s_req_tick = getTick();
		ui_marlin_send("M21");
		ui_marlin_send("M20");
		return;
	}

	/* 空闲时周期发 M21：无检测脚也能发现插拔 */
	if (!s_link_online || s_job.active || ui_notify_blocking() || !uart_can_poll())
		return;
	now = getTick();
	if (s_sd_probe_t && getTickDiff(now, s_sd_probe_t) < UI_SD_PROBE_MS)
		return;
	s_sd_probe_t = now;
	ui_marlin_send("M21");
}

int ui_marlin_sd_busy(void) { return s_st != SD_IDLE; }
int ui_marlin_sd_count(void) { return s_count; }
int ui_marlin_sd_take_dirty(void)
{
	int d = s_dirty;
	s_dirty = 0;
	return d;
}

const char *ui_marlin_sd_name(int i)
{
	return (i >= 0 && i < s_count) ? s_name[i] : 0;
}
const char *ui_marlin_sd_path(int i)
{
	return (i >= 0 && i < s_count) ? s_path[i] : 0;
}
int ui_marlin_sd_is_dir(int i)
{
	return (i >= 0 && i < s_count) ? s_dir[i] : 0;
}

int ui_marlin_sd_on_rx(const char *line)
{
	char buf[FIFO_SIZE];
	char *sp;
	int len, is_dir;

	if (s_st == SD_IDLE || !line)
		return 0;
	strncpy(buf, line, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	len = (int)strlen(buf);
	while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		buf[--len] = 0;

	if (s_st == SD_WAIT_BEGIN) {
		if (strstr(buf, "Begin file list")) {
			s_st = SD_LISTING;
			s_count = 0;
			memset(s_path, 0, sizeof(s_path));
			memset(s_name, 0, sizeof(s_name));
			memset(s_dir, 0, sizeof(s_dir));
			s_req_tick = getTick();
			s_retry = 0;
			return 1;
		}
		return 0;
	}

	if (strstr(buf, "End file list")) {
		s_st = SD_IDLE;
		s_retry = 0;
		s_dirty = 1;
		return 1;
	}
	if ((buf[0] == 'o' && buf[1] == 'k') || strncmp(buf, "echo:", 5) == 0 || strncmp(buf, "T:", 2) == 0)
		return (buf[0] == 'o') ? 0 : 1;
	if (s_count >= UI_SD_MAX)
		return 1;

	sp = strchr(buf, ' ');
	if (sp) *sp = 0;
	len = (int)strlen(buf);
	if (len <= 0)
		return 1;

	is_dir = 0;
	if (buf[len - 1] == '/') {
		is_dir = 1;
		buf[len - 1] = 0;
	}
	strncpy(s_path[s_count], buf, UI_SD_NAME_LEN - 1);
	s_dir[s_count] = is_dir;
	make_name(s_path[s_count], s_name[s_count], (int)sizeof(s_name[0]), is_dir);
	s_count++;
	s_req_tick = getTick();
	return 1;
}

void ui_marlin_sd_select(int i)
{
	char cmd[FIFO_SIZE];
	const char *path;

	if (i < 0) {
		/* 取消选中：发空 M23 清主板当前文件（部分固件忽略，无害） */
		ui_marlin_send("M23");
		return;
	}
	path = ui_marlin_sd_path(i);
	if (!path || ui_marlin_sd_is_dir(i))
		return;
	sprintf(cmd, "M23 %s", path);
	ui_marlin_send(cmd);
}

static void print_mark_dirty(void)
{
	s_job.dirty = 1;
}

static void print_recalc(void)
{
	unsigned now = getTick();

	if (!s_job.active) {
		s_job.cur_ms = 0;
		s_job.eta_ms = 0;
		return;
	}
	s_job.cur_ms = getTickDiff(now, s_piece_t0);

	/* 预计剩余：单件均时 × 剩余件数 − 当前件已用 */
	if (s_job.plan > 0 && s_job.piece_ms > 0) {
		int remain = s_job.plan - s_job.done;
		unsigned long eta;

		if (remain < 0) remain = 0;
		eta = (unsigned long)s_job.piece_ms * (unsigned)remain;
		if (eta > s_job.cur_ms)
			eta -= s_job.cur_ms;
		else
			eta = 0;
		s_job.eta_ms = (unsigned)eta;
	} else if (s_job.plan > 0 && s_job.pct > 0 && s_job.pct < 100) {
		/* 尚无完整件：用当前进度粗估 */
		unsigned long full = (unsigned long)s_job.cur_ms * 100u / (unsigned)s_job.pct;
		int remain = s_job.plan - s_job.done;
		unsigned long eta = 0;

		if (remain > 0) {
			if (full > s_job.cur_ms)
				eta = (full - s_job.cur_ms) + full * (unsigned)(remain - 1);
			else
				eta = full * (unsigned)(remain - 1);
		}
		s_job.eta_ms = (unsigned)eta;
	} else {
		s_job.eta_ms = 0;
	}
}

static void print_end_job(int notify)
{
	if (!s_job.active)
		return;

	/*
	 * 排序队列还有下一项：IRQ 里禁止直接发 M23/M24（易丢指令），
	 * 只置位，由 print_poll 延时后启动。
	 */
	if (s_run_q_n > 0 && s_run_q_i + 1 < s_run_q_n) {
		s_job.active = 0;
		s_job.batch = 0;
		s_print_watch = 0;
		s_run_q_i++;
		/* 切换间隙先更新显示名，避免仍显示上一文件 */
		if (s_run_q[s_run_q_i].name[0]) {
			strncpy(s_job.name, s_run_q[s_run_q_i].name, sizeof(s_job.name) - 1);
			s_job.name[sizeof(s_job.name) - 1] = 0;
		} else {
			make_name(s_run_q[s_run_q_i].path, s_job.name,
				  (int)sizeof(s_job.name), 0);
		}
		s_job.done = 0;
		s_job.pct = -1;
		s_job.plan = s_run_q[s_run_q_i].repeat;
		s_evt_print_next = 1;
		s_print_next_due = getTick();
		print_mark_dirty();
		return;
	}

	s_job.active = 0;
	s_job.batch = 0;
	s_print_watch = 0;
	s_job_end_tick = getTick();
	if (s_job_end_tick == 0)
		s_job_end_tick = 1;
	print_clear_run_q();
	print_mark_dirty();
	if (notify)
		s_evt_print_done = 1;
}

static void print_on_piece_done(int new_done)
{
	unsigned now = getTick();
	unsigned dur = getTickDiff(now, s_piece_t0);

	if (new_done < 0)
		new_done = s_job.done + 1;
	/* 只接受 +1 递进，拒绝 M751 状态回显残留的旧 Batch count */
	if (new_done != s_job.done + 1)
		return;
	s_job.done = new_done;
	if (dur > 0)
		s_job.piece_ms = dur;
	s_piece_t0 = now;
	s_job.pct = -1;
	s_m27_armed = 0;
	print_recalc();
	print_mark_dirty();
}

static int print_rx_in_grace(void)
{
	/* 本件还没真正跑起来：才把收尾行当成上一轮残留 */
	if (s_job_live)
		return 0;
	return s_job.active &&
	       s_job_t0 &&
	       getTickDiff(getTick(), s_job_t0) < UI_PRINT_RX_GRACE_MS;
}

/*
 * 传送带批量（主板 LTY Marlin）：
 *   M752 C<n>     — 启动批量（先清零 batch_count）
 *   M751 D/F/Z/P  — 设置弹出参数（会 belt_report，须在 M752 之后）
 *   M23/M24       — 选文件并开始
 *   M753          — 停止批量
 */
static void print_launch_path(const char *path, const char *name, int repeat)
{
	char cmd[FIFO_SIZE];
	int use_batch;

	if (!path || !path[0])
		return;

	/* 上一指令若卡在等 ok，先放开发送，否则本串 M25/M23/M24 只入队不执行 */
	ui_marlin_uart_resume();

	/* 停掉上一任务 / 批量，避免传送带仍按旧 batch_filename 续打 */
	ui_marlin_send("M25");
	ui_marlin_send("M753");
	ui_marlin_send("M755"); /* 逻辑 Y=0，下一份从当前窗口打 */

	memset(&s_job, 0, sizeof(s_job));
	s_job.active = 1;
	s_job.plan = (repeat < 0) ? 0 : repeat;
	s_job.done = 0;
	s_job.pct = -1;
	s_job.piece_ms = 0;
	s_job_t0 = s_piece_t0 = getTick();
	s_m27_armed = 0;
	s_job_live = 0;
	s_evt_print_done = 0;
	s_evt_print_next = 0;
	if (name && name[0]) {
		strncpy(s_job.name, name, sizeof(s_job.name) - 1);
		s_job.name[sizeof(s_job.name) - 1] = 0;
	} else {
		make_name(path, s_job.name, (int)sizeof(s_job.name), 0);
	}

	/*
	 * 必须先 M23 选中新文件，再 M752：
	 * belt_start_batch() 会把「当前已打开文件」记为 batch_filename；
	 * 若先 M752 再 M23，队列第二项仍会按第一项文件名续打。
	 */
	sprintf(cmd, "M23 %s", path);
	ui_marlin_send(cmd);

	/*
	 * 排序队列中即使 repeat=1 也走 M752 C1：传送带弹出后靠
	 * “Batch limit reached” 可靠收尾，才能切到下一文件。
	 * 单文件且次数=1 时仍保持原逻辑（不强制批量）。
	 */
	use_batch = (repeat != 1) || (s_run_q_n > 0);
	if (use_batch) {
		int c = (repeat <= 0) ? 0 : repeat;
		if (repeat >= 1 && c < 1)
			c = 1;
		sprintf(cmd, "M752 C%d", c);
		ui_marlin_send(cmd);
		ui_marlin_send("M751 D30 F20 Z1 P1");
		s_job.batch = 1;
	}

	ui_marlin_send("M24");
	s_print_watch = 1;
	s_m27_tick = 0;
	print_recalc();
	print_mark_dirty();
}

void ui_marlin_sd_print(int i, int repeat)
{
	const char *path = ui_marlin_sd_path(i);
	const char *name = ui_marlin_sd_name(i);

	if (!path || ui_marlin_sd_is_dir(i))
		return;
	print_clear_run_q();
	print_launch_path(path, name, repeat);
}

void ui_marlin_sd_print_queue(const ui_print_q_item_t *items, int n)
{
	int i, w;

	if (!items || n <= 0)
		return;
	if (n > UI_SD_MAX)
		n = UI_SD_MAX;

	print_clear_run_q();
	w = 0;
	for (i = 0; i < n; i++) {
		if (!items[i].path[0])
			continue;
		s_run_q[w] = items[i];
		s_run_q[w].path[sizeof(s_run_q[0].path) - 1] = 0;
		s_run_q[w].name[sizeof(s_run_q[0].name) - 1] = 0;
		if (s_run_q[w].repeat < 0)
			s_run_q[w].repeat = 0;
		if (s_run_q[w].repeat > 99)
			s_run_q[w].repeat = 99;
		w++;
	}
	s_run_q_n = w;
	if (s_run_q_n <= 0)
		return;
	/* 非最后一项若带 ∞，强制改为 1，避免堵死后项；最后一项可无限 */
	for (i = 0; i < s_run_q_n - 1; i++) {
		if (s_run_q[i].repeat <= 0)
			s_run_q[i].repeat = 1;
	}
	s_run_q_i = 0;
	s_queue_running = 1;
	print_launch_path(s_run_q[0].path, s_run_q[0].name, s_run_q[0].repeat);
}

void ui_marlin_print_stop(void)
{
	ui_marlin_uart_resume();
	ui_marlin_send("M25");
	ui_marlin_send("M753");
	/* 停止时清空排序队列，禁止 end_job 自动开下一项 */
	print_clear_run_q();
	if (!s_job.active)
		return;
	s_job.active = 0;
	s_job.batch = 0;
	s_print_watch = 0;
	s_job_end_tick = getTick();
	if (s_job_end_tick == 0)
		s_job_end_tick = 1;
	print_mark_dirty();
}

void ui_marlin_print_cancel_watch(void)
{
	s_print_watch = 0;
}

void ui_marlin_print_poll(void)
{
	unsigned now;

	/* 队列切换：主循环延时后启动下一项（勿在 USART IRQ 里发 M23/M24） */
	if (s_evt_print_next) {
		now = getTick();
		if (!s_print_next_due ||
		    getTickDiff(now, s_print_next_due) >= UI_PRINT_NEXT_DELAY_MS) {
			s_evt_print_next = 0;
			s_print_next_due = 0;
			if (s_queue_running && s_run_q_i >= 0 && s_run_q_i < s_run_q_n) {
				print_launch_path(s_run_q[s_run_q_i].path,
						  s_run_q[s_run_q_i].name,
						  s_run_q[s_run_q_i].repeat);
			} else {
				print_clear_run_q();
				print_mark_dirty();
			}
		}
		return;
	}

	if (!s_job.active)
		return;
	print_recalc();
	/* 约 1s 刷一次计时显示 */
	{
		static unsigned s_ui_tick;
		now = getTick();
		if (!s_ui_tick || getTickDiff(now, s_ui_tick) >= 1000u) {
			s_ui_tick = now;
			print_mark_dirty();
		}
	}
	now = getTick();
	if (s_m27_tick && getTickDiff(now, s_m27_tick) < UI_M27_POLL_MS)
		return;
	if (s_st == SD_LISTING)
		return;
	if (!uart_can_poll())
		return;
	s_m27_tick = now;
	ui_marlin_send("M27");
}

int ui_marlin_print_active(void)
{
	/* 队列切换间隙也保持「打印中」面板，避免闪回文件列表 */
	return (s_job.active || s_queue_running || s_evt_print_next) ? 1 : 0;
}

int ui_marlin_print_take_dirty(void)
{
	int d = s_job.dirty;
	s_job.dirty = 0;
	return d;
}

const ui_print_st_t *ui_marlin_print_status(void)
{
	return &s_job;
}

int ui_marlin_link_online(void)
{
	return s_link_online;
}

/* 从 "X:12.3 Y:..." 取数值；跳过 Count 段里的二次 X: */
static int pos_extract(const char *line, char axis, char *out, int out_len)
{
	char pat[3];
	const char *p, *count;
	int i;

	if (!line || !out || out_len < 2)
		return 0;
	pat[0] = axis;
	pat[1] = ':';
	pat[2] = 0;
	count = strstr(line, "Count");
	p = strstr(line, pat);
	if (!p)
		return 0;
	if (count && p >= count)
		return 0;
	p += 2;
	while (*p == ' ')
		p++;
	i = 0;
	while (*p && *p != ' ' && *p != '\r' && *p != '\n' && i < out_len - 1) {
		if ((*p >= '0' && *p <= '9') || *p == '.' || *p == '-' || *p == '+')
			out[i++] = *p++;
		else
			break;
	}
	if (i <= 0)
		return 0;
	out[i] = 0;
	return 1;
}

static void pos_try_parse(const char *line)
{
	char tx[12], ty[12], tz[12];

	if (!line)
		return;
	/* M114: X:.. Y:.. Z:.. （温度行不会同时带齐） */
	if (!strstr(line, "X:") || !strstr(line, "Y:") || !strstr(line, "Z:"))
		return;
	if (!pos_extract(line, 'X', tx, (int)sizeof(tx)))
		return;
	if (!pos_extract(line, 'Y', ty, (int)sizeof(ty)))
		return;
	if (!pos_extract(line, 'Z', tz, (int)sizeof(tz)))
		return;
	strncpy(s_pos_x, tx, sizeof(s_pos_x) - 1);
	strncpy(s_pos_y, ty, sizeof(s_pos_y) - 1);
	strncpy(s_pos_z, tz, sizeof(s_pos_z) - 1);
	s_pos_x[sizeof(s_pos_x) - 1] = 0;
	s_pos_y[sizeof(s_pos_y) - 1] = 0;
	s_pos_z[sizeof(s_pos_z) - 1] = 0;
}

/* 解析 "21.50" / "-14.82" → 整数 ℃；IRQ 内不用 atof */
static int temp_parse_num(const char *p, int *out)
{
	int n = 0, seen = 0, neg = 0;

	if (!p || !out)
		return 0;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p == '-') {
		neg = 1;
		p++;
	} else if (*p == '+')
		p++;
	while (*p >= '0' && *p <= '9') {
		n = n * 10 + (*p - '0');
		p++;
		seen = 1;
	}
	if (!seen)
		return 0;
	if (*p == '.' && p[1] >= '5' && p[1] <= '9')
		n++;
	*out = neg ? -n : n;
	return 1;
}

/* 跳过 temp_parse_num 刚读过的那个数，停在数后面（空格或 /） */
static const char *temp_after_num(const char *p)
{
	if (!p)
		return p;
	while (*p == ' ' || *p == '\t')
		p++;
	if (*p == '-' || *p == '+')
		p++;
	while (*p >= '0' && *p <= '9')
		p++;
	if (*p == '.') {
		p++;
		while (*p >= '0' && *p <= '9')
			p++;
	}
	return p;
}

static const char *temp_find_tag(const char *line, const char *tag)
{
	const char *p;
	size_t n;

	if (!line || !tag)
		return 0;
	n = strlen(tag);
	for (p = line; (p = strstr(p, tag)) != 0; p++) {
		if (p != line && p[-1] != ' ' && p[-1] != '\t' && p[-1] != '\r')
			continue;
		/* "T:" 不能当成 "T0:" / "T1:" */
		if (n == 2 && tag[0] == 'T' && tag[1] == ':' &&
		    p[2] >= '0' && p[2] <= '9' && p[3] == ':')
			continue;
		return p;
	}
	return 0;
}

static int temp_tgt_hold(int tool)
{
	unsigned t0;

	if (tool < 0 || tool > 1)
		return 0;
	t0 = s_temp_hold_tick[tool];
	if (!t0)
		return 0;
	return getTickDiff(getTick(), t0) < UI_TEMP_HOLD_MS;
}

/* 回读设定：刚改过的以本机为准；禁止把当前温度写进设定 */
static void temp_apply_tgt(int tool, int t, int cur)
{
	int old;

	if (tool < 0 || tool > 1)
		return;
	if (temp_tgt_hold(tool))
		return;
	old = s_temp_tgt[tool];
	if (cur >= 0 && t == cur && old >= 0 && old != t)
		return;
	s_temp_tgt[tool] = t;
}

/* tag 如 "T0:" / "T1:" / "T:"。只认本加热器紧跟的 "当前 /设定"。
 * 缺 /设定时不改 *tgt（避免升温中把实际温度或 0 写进设定）。 */
static int temp_parse_pair(const char *line, const char *tag,
			  int *cur, int *tgt, int *have_tgt)
{
	const char *p, *q;
	int c, t;

	if (have_tgt)
		*have_tgt = 0;
	if (!line || !tag || !cur)
		return 0;
	p = temp_find_tag(line, tag);
	if (!p)
		return 0;
	p += strlen(tag);
	if (!temp_parse_num(p, &c))
		return 0;
	*cur = c;
	q = temp_after_num(p);
	while (*q == ' ' || *q == '\t')
		q++;
	if (*q == '/' && temp_parse_num(q + 1, &t)) {
		if (tgt)
			*tgt = t;
		if (have_tgt)
			*have_tgt = 1;
	}
	return 1;
}

static void temp_try_parse(const char *line)
{
	int c, t, got0 = 0, got1 = 0, has_tgt;

	if (!line)
		return;
	has_tgt = 0;
	if (temp_parse_pair(line, "T0:", &c, &t, &has_tgt)) {
		s_temp_cur[0] = c;
		if (has_tgt)
			temp_apply_tgt(0, t, c);
		got0 = 1;
	}
	has_tgt = 0;
	if (temp_parse_pair(line, "T1:", &c, &t, &has_tgt)) {
		s_temp_cur[1] = c;
		if (has_tgt)
			temp_apply_tgt(1, t, c);
		got1 = 1;
	}
	if (!got0) {
		has_tgt = 0;
		if (temp_parse_pair(line, "T:", &c, &t, &has_tgt)) {
			s_temp_cur[0] = c;
			if (has_tgt)
				temp_apply_tgt(0, t, c);
			got0 = 1;
		}
	}
	/* 单喷嘴固件只报 T:：T1 当前温度跟 T0 同一路；设定不要抄过去，避免误发 M104 T1 */
	if (got0 && !got1) {
		s_temp_cur[1] = s_temp_cur[0];
		if (s_temp_tgt[1] < 0)
			s_temp_tgt[1] = 0;
	}
	if (got0 || got1) {
		s_temp_dirty = 1;
		s_temp_tick = getTick();
	}
}

static void temp_reset_unknown(void)
{
	s_temp_cur[0] = s_temp_cur[1] = -1;
	s_temp_tgt[0] = s_temp_tgt[1] = -1;
	s_temp_hold_tick[0] = s_temp_hold_tick[1] = 0;
	s_temp_armed = 0;
	s_temp_kick = 0;
	s_temp_dirty = 1;
}

/* 仅在 USART IRQ 调用：禁止画屏/蜂鸣 */
void ui_marlin_note_rx(const char *line)
{
	const char *p;
	int n, a, b;

	if (!line)
		return;

	s_link_rx_tick = getTick();
	if (!s_link_online) {
		s_link_online = 1;
		s_evt_link_ok = 1; /* 先弹「已连接」，再在 poll 里 kick 坐标 */
	}

	/* ok / busy 只作心跳，IRQ 里不做重解析（连续打印时行极多） */
	if ((line[0] == 'o' && line[1] == 'k' &&
	     (line[2] == 0 || line[2] == ' ' || line[2] == '\r' || line[2] == '\n')) ||
	    (line[0] == 'b' && line[1] == 'u' && line[2] == 's' && line[3] == 'y') ||
	    (line[0] == 'e' && line[1] == 'c' && line[2] == 'h' && line[3] == 'o' &&
	     line[4] == ':' && line[5] == 'b' && line[6] == 'u' && line[7] == 's')) {
		if (s_job.active)
			s_job_live = 1;
		return;
	}

	sd_note_media(line);
	pos_try_parse(line);
	temp_try_parse(line);

	if (strstr(line, "FILAMENT_RESUME")) {
		s_filament_paused = 0;
		return;
	}
	if (strstr(line, "FILAMENT_PAUSE")) {
		s_filament_paused = 1;
		s_evt_filament_pause = 1;
		return;
	}
	if (strstr(line, "NO_FILAMENT")) {
		if (s_filament_paused) {
			s_evt_filament_pause = 1;
			print_mark_dirty();
			return;
		}
		print_clear_run_q();
		s_job.active = 0;
		s_job.batch = 0;
		s_print_watch = 0;
		s_evt_print_next = 0;
		print_mark_dirty();
		s_evt_no_filament = 1;
		return;
	}

	/* M27: SD printing byte cur/total（忽略上次打印残留的 100%） */
	if (s_job.active && (p = strstr(line, "SD printing byte ")) != 0) {
		a = b = 0;
		p += 17;
		while (*p >= '0' && *p <= '9')
			a = a * 10 + (*p++ - '0');
		if (*p == '/')
			p++;
		while (*p >= '0' && *p <= '9')
			b = b * 10 + (*p++ - '0');
		if (b > 0) {
			n = (int)((long)a * 100L / b);
			if (n < 0) n = 0;
			if (n > 100) n = 100;
			if (!s_m27_armed) {
				if (n >= 100 && (print_rx_in_grace() || s_job.done == 0))
					return; /* 新任务/新件尚未真正开始 */
				if (n < 100) {
					s_m27_armed = 1;
					s_job_live = 1;
				}
			}
			if (n != s_job.pct) {
				s_job.pct = n;
				print_mark_dirty();
			}
		}
	}

	/* 传送带弹出完成：Batch count / Belt ejected */
	if (s_job.active &&
	    (strstr(line, "Batch count:") || strstr(line, "Belt ejected"))) {
		p = strstr(line, "Batch count:");
		n = 0;
		if (p) {
			p += 12;
			while (*p == ' ' || *p == '\t') p++;
			if (isdigit((unsigned char)*p))
				n = atoi(p);
		}
		if (n > 0)
			print_on_piece_done(n);
		else if (strstr(line, "Belt ejected"))
			print_on_piece_done(-1);
		if (s_job.batch && s_job.plan > 0 && s_job.done >= s_job.plan &&
		    !print_rx_in_grace())
			print_end_job(1);
	}

	if (s_job.active &&
	    (strstr(line, "Batch stopped") ||
	     strstr(line, "Batch limit reached"))) {
		if (print_rx_in_grace())
			return; /* 忽略上一轮收尾残留 */
		print_end_job(1);
		return;
	}

	if (s_print_watch || s_job.active) {
		if (strstr(line, "Done printing") ||
		    strstr(line, "Done Printing") ||
		    strstr(line, "Print Finished") ||
		    strstr(line, "print finished")) {
			if (print_rx_in_grace())
				return;
			s_job_live = 1;
			if (s_job.batch && s_job.plan != 1) {
				/* 多件/无限：件数以 Batch count / Belt ejected 为准 */
				;
			} else {
				if (s_job.done == 0)
					print_on_piece_done(1);
				print_end_job(1);
			}
		}
	}
}

const char *ui_marlin_pos_x(void) { return s_pos_x; }
const char *ui_marlin_pos_y(void) { return s_pos_y; }
const char *ui_marlin_pos_z(void) { return s_pos_z; }

void ui_marlin_pos_kick(void)
{
	s_pos_kick = 1;
	s_pos_tick = 0;
}

void ui_marlin_pos_pause(int on)
{
	s_pos_paused = on ? 1 : 0;
}

void ui_marlin_pos_poll(void)
{
	unsigned now;

	/* 联机横幅显示完后再允许首帧 M114 */
	if (!s_pos_allow) {
		if (s_link_notified && s_link_online && !ui_notify_active()) {
			s_pos_allow = 1;
			s_pos_kick = 1;
			s_pos_tick = 0;
		} else {
			return;
		}
	}
	if (ui_notify_active())
		return;
	if (s_pos_paused)
		return;
	/* 仅在正在收文件列表时避开 M114 */
	if (s_st == SD_LISTING)
		return;
	if (!uart_can_poll())
		return;
	now = getTick();
	if (!s_pos_kick && s_pos_tick && getTickDiff(now, s_pos_tick) < UI_POS_POLL_MS)
		return;
	s_pos_kick = 0;
	s_pos_tick = now;
	ui_marlin_send("M114");
}

int ui_marlin_temp_cur(int tool)
{
	if (tool < 0 || tool > 1)
		return -1;
	return s_temp_cur[tool];
}

int ui_marlin_temp_tgt(int tool)
{
	if (tool < 0 || tool > 1)
		return -1;
	return s_temp_tgt[tool];
}

int ui_marlin_temp_take_dirty(void)
{
	int d = s_temp_dirty;
	s_temp_dirty = 0;
	return d;
}

void ui_marlin_temp_kick(void)
{
	s_temp_kick = 1;
	s_temp_tick = 0;
}

void ui_marlin_temp_set(int tool, int celsius)
{
	char buf[24];

	if (tool < 0)
		tool = 0;
	if (tool > 1)
		tool = 1;
	if (celsius < 0)
		celsius = 0;
	if (celsius > UI_TEMP_MAX)
		celsius = UI_TEMP_MAX;
	sprintf(buf, "M104 T%d S%d", tool, celsius);
	ui_marlin_send(buf);
	s_temp_tgt[tool] = celsius;
	s_temp_hold_tick[tool] = getTick();
	if (s_temp_hold_tick[tool] == 0)
		s_temp_hold_tick[tool] = 1;
	s_temp_dirty = 1;
	ui_marlin_temp_kick();
}

void ui_marlin_temp_poll(void)
{
	unsigned now;

	/* 掉线后仍补发 M105，否则再也收不到 T:，断链横幅永远不消 */
	if (s_st == SD_LISTING)
		return;
	if (!uart_can_poll())
		return;
	now = getTick();
	if (!s_temp_armed) {
		ui_marlin_send("M155 S2");
		ui_marlin_send("M105");
		s_temp_armed = 1;
		s_temp_kick = 0;
		s_temp_tick = now;
		return;
	}
	if (s_temp_kick) {
		s_temp_kick = 0;
		s_temp_tick = now;
		ui_marlin_send("M105");
		return;
	}
	if (s_temp_tick && getTickDiff(now, s_temp_tick) < UI_TEMP_STALE_MS)
		return;
	s_temp_tick = now;
	ui_marlin_send("M105");
}

int ui_marlin_take_filament_pause(void)
{
	int v = s_evt_filament_pause;
	s_evt_filament_pause = 0;
	return v;
}

int ui_marlin_take_no_filament(void)
{
	int v = s_evt_no_filament;
	s_evt_no_filament = 0;
	return v;
}

void ui_marlin_print_resume(void)
{
	ui_marlin_send("M412 R");
	ui_marlin_send("M24");
	s_filament_paused = 0;
}

void ui_marlin_link_poll(void)
{
	static unsigned boot_t;
	static int boot_init;

	if (!boot_init) {
		boot_init = 1;
		boot_t = getTick();
		s_link_boot_grace = 1;
	}
	if (s_link_boot_grace) {
		if (getTickDiff(getTick(), boot_t) >= UI_LINK_BOOT_MS) {
			s_link_boot_grace = 0;
			/* 宽限期结束仍在线且未弹过：补一条 */
			if (s_link_online && !s_link_notified)
				s_evt_link_ok = 1;
		}
		/* 宽限期内不判掉线，但仍处理联机弹窗事件 */
	} else if (s_link_online) {
		unsigned now = getTick();
		unsigned quiet = getTickDiff(now, s_link_rx_tick);

		/* 「已连接」横幅期间不判掉线，避免误报 */
		if (!ui_notify_blocking() && ui_notify_active()) {
			;
		} else if (s_job.active || s_print_watch || s_evt_print_next) {
			/*
			 * 重复打印换件/传送带弹出时主板可能数秒无串口回包，
			 * 打印中不判掉线，避免误弹「已断开」把界面锁死。
			 */
			;
		} else if (s_job_end_tick &&
			   getTickDiff(now, s_job_end_tick) < UI_LINK_POST_JOB_MS) {
			/* 刚打完：M84/弹出后常无自动上报，宽限内只探活不掉线 */
			if (s_st != SD_LISTING && uart_can_poll() &&
			    quiet >= UI_LINK_PING_MS) {
				static unsigned s_post_ping;
				if (!s_post_ping ||
				    getTickDiff(now, s_post_ping) >= UI_LINK_PING_MS) {
					s_post_ping = now;
					ui_marlin_send("M105");
				}
			}
		} else if (quiet >= UI_LINK_LOST_MS) {
			s_link_online = 0;
			s_evt_link_lost = 1;
		} else if (quiet >= UI_LINK_PING_MS && s_st != SD_LISTING &&
			   !ui_notify_blocking() && uart_can_poll()) {
			static unsigned s_ping_t;
			if (!s_ping_t || getTickDiff(now, s_ping_t) >= UI_LINK_PING_MS) {
				s_ping_t = now;
				ui_marlin_send("M114");
			}
		}
	} else if (!s_link_boot_grace && s_st != SD_LISTING) {
		/* 已判掉线：仍周期性探活，否则再也收不到行，界面会一直像死机 */
		static unsigned s_off_ping;
		unsigned now = getTick();

		if (!s_off_ping || getTickDiff(now, s_off_ping) >= UI_LINK_OFFLINE_PING_MS) {
			s_off_ping = now;
			ui_marlin_uart_resume();
			ui_marlin_send("M105");
		}
	}

	if (s_evt_link_ok) {
		s_evt_link_ok = 0;
		if (ui_notify_blocking()) {
			/* 重连成功：关掉阻塞窗，再短暂提示已连接 */
			ui_notify_unblock();
			s_link_notified = 1;
			ui_notify_push(UISTR_NTF_LINK_OK, 1);
			s_pos_allow = 0;
			s_pos_kick = 0;
			s_pos_tick = 0;
			ui_marlin_temp_kick();
		} else if (!s_link_notified) {
			s_link_notified = 1;
			ui_notify_push(UISTR_NTF_LINK_OK, 1);
			/* 等横幅结束后再开 M114，避免坐标回包刷顶栏盖住弹窗 */
			s_pos_allow = 0;
			s_pos_kick = 0;
			s_pos_tick = 0;
			ui_marlin_temp_kick();
		}
	}
	if (s_evt_link_lost) {
		s_evt_link_lost = 0;
		s_link_notified = 0;
		s_pos_allow = 0;
		temp_reset_unknown();
		if (ui_notify_blocking())
			ui_notify_unblock();
		/* 横幅可消失，不锁触摸；探活仍继续 */
		ui_notify_push(UISTR_NTF_LINK_LOST, 2);
	}
	if (s_evt_print_done) {
		s_evt_print_done = 0;
		ui_marlin_uart_resume();
		s_temp_armed = 0; /* 打完后主板可能停了 M155，重新订阅 */
		ui_marlin_temp_kick();
		ui_notify_push(UISTR_NTF_PRINT_OK, 1);
	}
}
