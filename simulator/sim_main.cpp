#include "ui_pages.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

extern "C" uint16_t sim_fb[800*480];
void sim_reset_state(void);
void sim_set_printing(int on);

static void save_ppm(const char *path) {
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(1); }
    fprintf(f, "P6\n480 800\n255\n");
    for (int ly = 0; ly < 800; ly++) {
        for (int lx = 0; lx < 480; lx++) {
            uint16_t c = sim_fb[((479 - lx) * 800) + ly];
            unsigned char rgb[3];
            rgb[0] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
            rgb[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
            rgb[2] = (unsigned char)((c & 31) * 255 / 31);
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "out";
    struct { ui_page_id_t id; const char *name; } pages[] = {
        { UI_PAGE_HOME, "01_home" },
        { UI_PAGE_TOOL, "02_tool" },
        { UI_PAGE_MOVE, "03_move" },
        { UI_PAGE_HOME_AXES, "04_home_axes" },
        { UI_PAGE_PREHEAT, "05_preheat" },
        { UI_PAGE_EXTRUDE, "06_extrude" },
        { UI_PAGE_SET, "07_set" },
        { UI_PAGE_MORE, "08_more" },
    };
    char path[512];
    for (int i = 0; i < 8; i++) {
        sim_reset_state();
        ui_page_goto(pages[i].id);
        snprintf(path, sizeof(path), "%s/%s.ppm", out, pages[i].name);
        save_ppm(path);
        fprintf(stderr, "wrote %s\n", path);
    }
    sim_reset_state();
    sim_set_printing(1);
    ui_page_goto(UI_PAGE_HOME);
    snprintf(path, sizeof(path), "%s/%s.ppm", out, "09_home_printing");
    save_ppm(path);
    fprintf(stderr, "wrote %s\n", path);
    return 0;
}
