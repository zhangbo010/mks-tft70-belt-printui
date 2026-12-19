#ifndef UI_STR_H
#define UI_STR_H

/*
 * 中文字符串使用 GBK 字节（与 GUI_FontHZ_fontHz18 字库编码一致）
 * 字库未收录的字用近义替换：工具→操作，刷新→更新
 */
#define UISTR_PREHEAT	"\xD4\xA4\xC8\xC8"	/* 预热 */
#define UISTR_MOVE	"\xD2\xC6\xB6\xAF"	/* 移动 */
#define UISTR_HOME	"\xBB\xD8\xC1\xE3"	/* 回零 */
#define UISTR_PRINT	"\xB4\xF2\xD3\xA1"	/* 打印 */
#define UISTR_EXTRUDE	"\xBC\xB7\xB3\xF6"	/* 挤出 */
#define UISTR_TOOL	"\xB2\xD9\xD7\xF7"	/* 操作 */
#define UISTR_SET	"\xC9\xE8\xD6\xC3"	/* 设置 */
#define UISTR_CALIB	"CAL"			/* 触屏校准（字库无「校」） */
#define UISTR_MORE	"\xB8\xFC\xB6\xE0"	/* 更多 */
#define UISTR_BACK	"\xB7\xB5\xBB\xD8"	/* 返回 */
#define UISTR_HEAT	"\xBC\xD3\xC8\xC8"	/* 加热 */
#define UISTR_BED	"\xC8\xC8\xB4\xB2"	/* 热床 */
#define UISTR_REFRESH	"\xB8\xFC\xD0\xC2"	/* 更新 */
#define UISTR_FILE	"\xCE\xC4\xBC\xFE"	/* 文件 */
#define UISTR_LEVEL	"\xB5\xF7\xC6\xBD"	/* 调平 */
#define UISTR_FAN	"\xB7\xE7\xC9\xC8"	/* 风扇 */
#define UISTR_STOP	"\xCD\xA3\xD6\xB9"	/* 停止 — 止 OK */
#define UISTR_FILAMENT	"\xBB\xBB\xC1\xCF"	/* 换料 */
#define UISTR_LOAD	"\xBD\xF8\xC1\xCF"	/* 进料 */
#define UISTR_UNLOAD	"\xCD\xCB\xC1\xCF"	/* 退料 */
#define UISTR_FLOW	"\xB1\xC8\xC0\xFD"	/* 比例 */
#define UISTR_ALL	"\xC8\xAB"		/* 全 */
#define UISTR_CLOSE	"\xB9\xD8\xB1\xD5"	/* 关闭 */
#define UISTR_OPEN	"\xBF\xAA"		/* 开 */
#define UISTR_NOSD	"\xCE\xDE\xBF\xA8"	/* 无卡 */
#define UISTR_LOADING	"\xD4\xD8\xC8\xEB"	/* 载入 */
#define UISTR_OK	"\xC8\xB7\xB6\xA8"	/* 确定 */
#define UISTR_CANCEL	"\xC8\xA1\xCF\xFB"	/* 取消 */
/* 弹窗文案只用字库已有字（缺：要/的/是/否/这/个/循/环/遍） */
#define UISTR_TIP_SEL_FILE "\xC7\xEB\xCF\xC8\xD1\xA1\xD4\xF1\xCE\xC4\xBC\xFE" /* 请先选择文件 */
#define UISTR_TIP_CFM_PRINT "\xC8\xB7\xC8\xCF\xB4\xF2\xD3\xA1\xCE\xC4\xBC\xFE\x3F" /* 确认打印文件? */
#define UISTR_TIP_LOOP	"\xD6\xD8\xB8\xB4\xB4\xF2\xD3\xA1"	/* 重复打印 */
#define UISTR_TIP_TIMES	"\xBB\xD8"		/* 回（次数单位） */

/* 打印状态面板（字库可用短标签） */
#define UISTR_PS_TITLE	"\xB4\xF2\xD3\xA1\xD6\xD0"	/* 打印中 */
#define UISTR_PS_FILE	"\xCE\xC4\xBC\xFE"		/* 文件 */
#define UISTR_PS_PLAN	"\xD6\xD8\xB8\xB4"		/* 重复 */
#define UISTR_PS_DONE	"\xD2\xD1\xB4\xF2"		/* 已打 */
#define UISTR_PS_ETA	"\xD4\xA4\xCA\xB1\xBC\xE4"	/* 预时间（预计完成） */
#define UISTR_PS_PIECE	"\xB5\xA5\xBC\xFE\xCA\xB1\xBC\xE4" /* 单件时间 */

/* 通知 / I/O 测试 */
/* 字库无「联/功」，改用已收录字 */
#define UISTR_NTF_LINK_OK	"\xD2\xD1\xC1\xAC\xBD\xD3"	/* 已连接 */
#define UISTR_NTF_LINK_LOST	"\xD2\xD1\xB6\xCF\xBF\xAA"	/* 已断开 */
#define UISTR_TIP_RELINK	"\xD6\xD8\xD0\xC2\xC1\xAC\xBD\xD3\xD6\xD0" /* 重新连接中 */
#define UISTR_NTF_PRINT_OK	"\xB4\xF2\xD3\xA1\xCD\xEA\xB3\xC9"	/* 打印完成 */
#define UISTR_NTF_STOP_AFTER	"\xCD\xEA\xB3\xC9\xBA\xF3\xCD\xA3"	/* 完成后停 */
/* 字库无「插/拔/储」，用近义：卡已载入 / 卡已断开 */
#define UISTR_NTF_SD_IN		"\xBF\xA8\xD2\xD1\xD4\xD8\xC8\xEB"	/* 卡已载入 */
#define UISTR_NTF_SD_OUT	"\xBF\xA8\xD2\xD1\xB6\xCF\xBF\xAA"	/* 卡已断开 */
#define UISTR_NTF_NO_FILAMENT	"\xCE\xDE\xC1\xCF"			/* 无料（料盘空） */
#define UISTR_TIP_LOAD		"\xC7\xEB\xC9\xCF\xC1\xCF"		/* 请上料 */
#define UISTR_BEEP	"BEEP"			/* 蜂鸣器测试 */

/* 字库确认可用的短标签 */
#define UISTR_XP	"X+"
#define UISTR_XM	"X-"
#define UISTR_YP	"Y+"
#define UISTR_YM	"Y-"
#define UISTR_ZP	"Z+"
#define UISTR_ZM	"Z-"

#endif
