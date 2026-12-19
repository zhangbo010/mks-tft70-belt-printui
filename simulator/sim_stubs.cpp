#include "ui_marlin.h"
#include "ui_gfx.h"
#include "ili9320.h"
#include "time_tick.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

extern "C" {

uint16_t sim_fb[UI_PHYS_W * UI_PHYS_H];
unsigned int sim_clock = 0;
int sim_printing = 0;
static ui_print_st_t sim_ps;
static const char *sim_names[4] = {"BATCH_LOOP.gcode", "BATCH_EXAMPLE.gcode", "BELT_LOOP_TEST.gcode", "Belt_Test.gcode"};
static int sim_temp_cur[2] = {205, 34};
static int sim_temp_tgt[2] = {210, 0};

/* ---- command console log (G-code captured when buttons call ui_marlin_*) ---- */
static char sim_log_buf[512][128];
static int sim_log_n = 0;
static void sim_log_add(const char *s) {
    if (!s) return;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    char *end = (char*)s + strlen(s);
    while (end > s && (end[-1] == '\n' || end[-1] == '\r')) end--;
    if (end == s) return;
    if (sim_log_n >= 512) { memmove(sim_log_buf[0], sim_log_buf[1], sizeof(sim_log_buf[0])*511); sim_log_n = 511; }
    size_t n = (size_t)(end - s); if (n > 125) n = 125;
    memcpy(sim_log_buf[sim_log_n], s, n); sim_log_buf[sim_log_n][n] = 0; sim_log_n++;
}
int sim_log_count(void) { return sim_log_n; }
const char *sim_log_line(int i) { return (i >= 0 && i < sim_log_n) ? sim_log_buf[i] : ""; }
void sim_log_clear(void) { sim_log_n = 0; }

unsigned int getTick(void) { sim_clock += 10; return sim_clock; }
unsigned int getTickDiff(unsigned int curTick, unsigned int lastTick) { return curTick - lastTick; }

void LCD_setWindowArea(uint16_t StartX, uint16_t StartY, uint16_t Width, uint16_t Height) { (void)StartX; (void)StartY; (void)Width; (void)Height; }

void LCD_FillRect565(u16 x, u16 y, u16 w, u16 h, u16 color) {
    int x0=x, y0=y, x1=(int)x+w, y1=(int)y+h;
    if (x0<0) x0=0; if (y0<0) y0=0;
    if (x1>UI_PHYS_W) x1=UI_PHYS_W; if (y1>UI_PHYS_H) y1=UI_PHYS_H;
    for (int yy=y0; yy<y1; yy++) {
        uint16_t *row = sim_fb + yy*UI_PHYS_W;
        for (int xx=x0; xx<x1; xx++) row[xx] = color;
    }
}

void ui_touch_calibrate(void) {}
void ui_beep_ms(int ms) { (void)ms; }

void ui_marlin_send(const char *gcode_line) { sim_log_add(gcode_line); }
void ui_marlin_sd_request(void) { sim_log_add("M21"); sim_log_add("M20"); }
void ui_marlin_sd_poll(void) {}
int  ui_marlin_sd_on_rx(const char *line) { (void)line; return 0; }
void ui_marlin_note_rx(const char *line) { (void)line; }
void ui_marlin_link_poll(void) {}
int  ui_marlin_link_online(void) { return 1; }
void ui_marlin_print_cancel_watch(void) {}
void ui_marlin_pos_poll(void) {}
void ui_marlin_pos_kick(void) { sim_log_add("M114"); }
void ui_marlin_pos_pause(int on) { (void)on; }
const char *ui_marlin_pos_x(void) { return "0.00"; }
const char *ui_marlin_pos_y(void) { return "0.00"; }
const char *ui_marlin_pos_z(void) { return "0.00"; }
int ui_marlin_temp_cur(int tool) { return (tool == 1) ? sim_temp_cur[1] : sim_temp_cur[0]; }
int ui_marlin_temp_tgt(int tool) { return (tool == 1) ? sim_temp_tgt[1] : sim_temp_tgt[0]; }
int ui_marlin_temp_take_dirty(void) { return 0; }
void ui_marlin_temp_poll(void) {}
void ui_marlin_temp_kick(void) { sim_log_add("M105"); }
void ui_marlin_temp_set(int tool, int celsius) {
    char b[32];
    if (tool < 0) tool = 0; if (tool > 1) tool = 1;
    if (celsius < 0) celsius = 0; if (celsius > UI_TEMP_MAX) celsius = UI_TEMP_MAX;
    sim_temp_tgt[tool] = celsius;
    snprintf(b, sizeof(b), "M104 T%d S%d", tool, celsius);
    sim_log_add(b);
    sim_log_add("M105");
}
int ui_marlin_sd_take_dirty(void) { return 0; }
int ui_marlin_sd_busy(void) { return 0; }
int ui_marlin_sd_count(void) { return 4; }
const char *ui_marlin_sd_name(int i) { return (i>=0 && i<4) ? sim_names[i] : ""; }
const char *ui_marlin_sd_path(int i) { return (i>=0 && i<4) ? sim_names[i] : ""; }
int ui_marlin_sd_is_dir(int i) { (void)i; return 0; }
void ui_marlin_sd_select(int i) {
    char b[64];
    if (i < 0) { sim_log_add("M23"); return; }
    snprintf(b, sizeof(b), "M23 %s", ui_marlin_sd_path(i));
    sim_log_add(b);
}
static void sim_log_print_launch(const char *path, int repeat) {
    char b[96];
    sim_log_add("M25"); sim_log_add("M753"); sim_log_add("M755");
    if (path && path[0]) { snprintf(b, sizeof(b), "M23 %s", path); sim_log_add(b); }
    if (repeat != 1) {
        int c = (repeat <= 0) ? 0 : repeat;
        snprintf(b, sizeof(b), "M752 C%d", c); sim_log_add(b);
        sim_log_add("M751 D30 F20 Z1 P1");
    }
    sim_log_add("M24");
}
void ui_marlin_sd_print(int i, int repeat) {
    if (i < 0 || i >= 4) return;
    sim_printing = 1;
    memset(&sim_ps, 0, sizeof(sim_ps));
    sim_ps.active = 1; sim_ps.batch = (repeat != 1); sim_ps.plan = repeat;
    strncpy(sim_ps.name, sim_names[i], UI_SD_DISP_LEN-1);
    sim_ps.pct = -1;
    sim_log_print_launch(sim_names[i], repeat);
}
void ui_marlin_sd_print_queue(const ui_print_q_item_t *items, int n) {
    if (!items || n <= 0) return;
    sim_printing = 1;
    memset(&sim_ps, 0, sizeof(sim_ps));
    sim_ps.active = 1; sim_ps.batch = 1; sim_ps.plan = items[0].repeat;
    strncpy(sim_ps.name, items[0].name[0] ? items[0].name : items[0].path, UI_SD_DISP_LEN-1);
    sim_ps.pct = -1;
    sim_log_print_launch(items[0].path, items[0].repeat);
}
void ui_marlin_print_stop(void) { sim_log_add("M25"); sim_log_add("M753"); sim_printing = 0; }
void ui_marlin_print_poll(void) {}
int ui_marlin_print_active(void) { return sim_printing; }
int ui_marlin_print_take_dirty(void) { return 0; }
const ui_print_st_t *ui_marlin_print_status(void) { return &sim_ps; }
int ui_marlin_take_filament_pause(void) { return 0; }
int ui_marlin_take_no_filament(void) { return 0; }
void ui_marlin_print_resume(void) { sim_log_add("M412 R"); sim_log_add("M24"); }

}  // extern "C"

void sim_set_printing(int on) {
    sim_printing = on;
    if (on) {
        memset(&sim_ps, 0, sizeof(sim_ps));
        sim_ps.active = 1; sim_ps.batch = 1;
        strncpy(sim_ps.name, "BATCH_LOOP.gcode", UI_SD_DISP_LEN-1);
        sim_ps.plan = 3; sim_ps.done = 1;
        sim_ps.piece_ms = 920000; sim_ps.cur_ms = 380000;
        sim_ps.eta_ms = 1200000; sim_ps.pct = 57;
        sim_ps.sd_cur = 1200000; sim_ps.sd_total = 2100000;
        sim_ps.dirty = 1;
    }
}
void sim_reset_state(void) { sim_printing = 0; sim_clock = 0; sim_log_clear(); }