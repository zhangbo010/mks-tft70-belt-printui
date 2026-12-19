#include "ui_marlin.h"
#include "ili9320.h"
#include "ui_gfx.h"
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

void ui_marlin_send(const char *gcode_line) { (void)gcode_line; }
void ui_marlin_sd_request(void) {}
void ui_marlin_sd_poll(void) {}
int  ui_marlin_sd_on_rx(const char *line) { (void)line; return 0; }
void ui_marlin_note_rx(const char *line) { (void)line; }
void ui_marlin_link_poll(void) {}
int  ui_marlin_link_online(void) { return 1; }
void ui_marlin_print_cancel_watch(void) {}
void ui_marlin_pos_poll(void) {}
void ui_marlin_pos_kick(void) {}
void ui_marlin_pos_pause(int on) { (void)on; }
const char *ui_marlin_pos_x(void) { return "0.00"; }
const char *ui_marlin_pos_y(void) { return "0.00"; }
const char *ui_marlin_pos_z(void) { return "0.00"; }
int ui_marlin_temp_cur(int tool) { return tool ? 34 : 205; }
int ui_marlin_temp_tgt(int tool) { return tool ? 0 : 210; }
int ui_marlin_temp_take_dirty(void) { return 0; }
void ui_marlin_temp_poll(void) {}
void ui_marlin_temp_kick(void) {}
void ui_marlin_temp_set(int tool, int celsius) { (void)tool; (void)celsius; }
int ui_marlin_sd_take_dirty(void) { return 0; }
int ui_marlin_sd_busy(void) { return 0; }
int ui_marlin_sd_count(void) { return 4; }
const char *ui_marlin_sd_name(int i) { return (i>=0 && i<4) ? sim_names[i] : ""; }
const char *ui_marlin_sd_path(int i) { return (i>=0 && i<4) ? sim_names[i] : ""; }
int ui_marlin_sd_is_dir(int i) { (void)i; return 0; }
void ui_marlin_sd_select(int i) { (void)i; }
void ui_marlin_sd_print(int i, int repeat) { (void)i; (void)repeat; }
void ui_marlin_sd_print_queue(const ui_print_q_item_t *items, int n) { (void)items; (void)n; }
void ui_marlin_print_stop(void) { sim_printing = 0; }
void ui_marlin_print_poll(void) {}
int ui_marlin_print_active(void) { return sim_printing; }
int ui_marlin_print_take_dirty(void) { return 0; }
const ui_print_st_t *ui_marlin_print_status(void) { return &sim_ps; }
int ui_marlin_take_filament_pause(void) { return 0; }
int ui_marlin_take_no_filament(void) { return 0; }
void ui_marlin_print_resume(void) {}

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

void sim_reset_state(void) { sim_printing = 0; sim_clock = 0; }