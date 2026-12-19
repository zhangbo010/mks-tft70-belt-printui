#include "ui_marlin_sd.h"

#if UI_MASK_HOME

#include "mks_tft_com.h"
#include "mks_tft_fifo.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>

typedef enum {
	SD_IDLE = 0,
	SD_WAIT_BEGIN,
	SD_LISTING
} sd_state_t;

static sd_state_t s_state;
static int s_count;
static int s_dirty;
static int s_is_dir[UI_MARLIN_SD_MAX];
static char s_path[UI_MARLIN_SD_MAX][UI_MARLIN_SD_NAME_LEN];
static char s_disp[UI_MARLIN_SD_MAX][16];

static void ui_sd_make_disp(const char *path, char *out, int out_len)
{
	const char *base = path;
	const char *p;
	int n, i, maxc;

	for (p = path; *p; p++) {
		if (*p == '/' || *p == '\\')
			base = p + 1;
	}
	if (!base[0])
		base = path;

	/* 竖屏宫格约可放 10 个 8px 字 */
	maxc = out_len - 1;
	if (maxc > 10)
		maxc = 10;
	n = (int)strlen(base);
	if (n > maxc) {
		/* 保留扩展名感：前缀 + .. */
		int keep = maxc - 2;
		if (keep < 1)
			keep = 1;
		memcpy(out, base, keep);
		out[keep] = '.';
		out[keep + 1] = '.';
		out[keep + 2] = 0;
	} else {
		for (i = 0; i < n; i++)
			out[i] = (char)toupper((unsigned char)base[i]);
		out[n] = 0;
	}
}

void UI_MarlinSd_RequestList(void)
{
	s_state = SD_WAIT_BEGIN;
	s_count = 0;
	s_dirty = 0;
	memset(s_path, 0, sizeof(s_path));
	memset(s_disp, 0, sizeof(s_disp));
	memset(s_is_dir, 0, sizeof(s_is_dir));
	pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)"M21\n");
	pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)"M20\n");
}

int UI_MarlinSd_IsBusy(void)
{
	return s_state != SD_IDLE;
}

int UI_MarlinSd_Count(void)
{
	return s_count;
}

const char *UI_MarlinSd_Name(int idx)
{
	if (idx < 0 || idx >= s_count)
		return 0;
	return s_disp[idx];
}

const char *UI_MarlinSd_Path(int idx)
{
	if (idx < 0 || idx >= s_count)
		return 0;
	return s_path[idx];
}

int UI_MarlinSd_IsDir(int idx)
{
	if (idx < 0 || idx >= s_count)
		return 0;
	return s_is_dir[idx];
}

int UI_MarlinSd_TakeDirty(void)
{
	int d = s_dirty;
	s_dirty = 0;
	return d;
}

static int ui_sd_is_meta(const char *line)
{
	if (!line || !line[0])
		return 1;
	if (line[0] == 'o' && line[1] == 'k')
		return 1;
	if (strncmp(line, "echo:", 5) == 0)
		return 1;
	if (strncmp(line, "T:", 2) == 0)
		return 1;
	return 0;
}

int UI_MarlinSd_OnRxLine(const char *line)
{
	char buf[FIFO_SIZE];
	char *p;
	int len, is_dir;

	if (s_state == SD_IDLE || !line)
		return 0;

	/* 拷贝去掉 \r\n */
	strncpy(buf, line, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	len = (int)strlen(buf);
	while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r'))
		buf[--len] = 0;

	if (s_state == SD_WAIT_BEGIN) {
		if (strstr(buf, "Begin file list")) {
			s_state = SD_LISTING;
			s_count = 0;
			return 1;
		}
		/* 尚未开始列表的其它行不消费 */
		if (ui_sd_is_meta(buf))
			return 0;
		return 0;
	}

	/* SD_LISTING */
	if (strstr(buf, "End file list")) {
		s_state = SD_IDLE;
		s_dirty = 1;
		return 1;
	}
	if (buf[0] == 'o' && buf[1] == 'k') {
		/* 有的固件 End 后才 ok；若已 End 则 state 已 IDLE */
		return 0;
	}
	if (ui_sd_is_meta(buf))
		return 1;

	if (s_count >= UI_MARLIN_SD_MAX)
		return 1;

	/* Marlin: "name.gcode" 或 "name.gcode 12345" 或 "DIR/" */
	p = strchr(buf, ' ');
	if (p)
		*p = 0;
	len = (int)strlen(buf);
	if (len <= 0)
		return 1;

	is_dir = 0;
	if (buf[len - 1] == '/') {
		is_dir = 1;
		buf[len - 1] = 0;
	}

	strncpy(s_path[s_count], buf, UI_MARLIN_SD_NAME_LEN - 1);
	s_path[s_count][UI_MARLIN_SD_NAME_LEN - 1] = 0;
	s_is_dir[s_count] = is_dir;
	ui_sd_make_disp(s_path[s_count], s_disp[s_count], (int)sizeof(s_disp[0]));
	s_count++;
	return 1;
}

void UI_MarlinSd_Print(int idx)
{
	char cmd[FIFO_SIZE];
	const char *path;

	if (idx < 0 || idx >= s_count)
		return;
	if (s_is_dir[idx])
		return;
	path = s_path[idx];
	if (!path || !path[0])
		return;

	sprintf(cmd, "M23 %s\n", path);
	pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)cmd);
	pushFIFO(&gcodeCmdTxFIFO, (unsigned char *)"M24\n");
}

#endif /* UI_MASK_HOME */
