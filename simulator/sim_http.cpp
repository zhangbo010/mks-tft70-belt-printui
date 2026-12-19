#include "ui_pages.h"
#include <arpa/inet.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <cstdint>
#include <string>
#include <vector>

extern "C" uint16_t sim_fb[800*480];
extern "C" int sim_log_count(void);
extern "C" int sim_printing;
extern "C" const char *sim_log_line(int i);
extern "C" void sim_log_clear(void);
void sim_reset_state(void);
void sim_set_printing(int on);

static std::vector<unsigned char> make_bmp() {
    const int W = 480, H = 800, SIZE = 54 + W * H * 3;
    std::vector<unsigned char> b(SIZE, 0);
    b[0] = 'B'; b[1] = 'M';
    *(uint32_t*)&b[2] = SIZE; *(uint32_t*)&b[10] = 54; *(uint32_t*)&b[14] = 40;
    *(uint32_t*)&b[18] = W; *(int32_t*)&b[22] = H;
    *(uint16_t*)&b[26] = 1; *(uint16_t*)&b[28] = 24;
    *(uint32_t*)&b[34] = W * H * 3;
    for (int yy = 0; yy < H; yy++) {
        int ly = H - 1 - yy;
        for (int lx = 0; lx < W; lx++) {
            uint16_t c = sim_fb[((479 - lx) * 800) + ly];
            unsigned char *p = &b[54 + yy * W * 3 + lx * 3];
            p[0] = (unsigned char)((c & 31) * 255 / 31);
            p[1] = (unsigned char)(((c >> 5) & 63) * 255 / 63);
            p[2] = (unsigned char)(((c >> 11) & 31) * 255 / 31);
        }
    }
    return b;
}

static void send_all(int fd, const void *buf, size_t n) {
    const unsigned char *p = (const unsigned char*)buf;
    while (n) { ssize_t w = send(fd, p, n, 0); if (w <= 0) return; p += w; n -= w; }
}
static void send_resp(int fd, const char *ctype, const char *body, size_t blen) {
    char hdr[256]; int n = snprintf(hdr, sizeof(hdr), "HTTP/1.1 200 OK\r\nContent-Type: %s\r\nContent-Length: %zu\r\nCache-Control: no-store\r\nConnection: close\r\n\r\n", ctype, blen);
    send_all(fd, hdr, n); send_all(fd, body, blen);
}
static void send_bmp(int fd) {
    std::vector<unsigned char> b = make_bmp();
    send_resp(fd, "image/bmp", (const char*)b.data(), b.size());
}
static void send_html(int fd, const char *html) { send_resp(fd, "text/html; charset=utf-8", html, strlen(html)); }
static void send_json(int fd, const std::string &j) { send_resp(fd, "application/json", j.c_str(), j.size()); }
static std::string jesc(const char *s) {
    std::string o;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == 92) { o.push_back(92); o.push_back(92); }
        else if (c == 34) { o.push_back(92); o.push_back(34); }
        else if (c == 10) { o.push_back(92); o.push_back('n'); }
        else if (c == 13) { o.push_back(92); o.push_back('r'); }
        else if (c == 9) { o.push_back(92); o.push_back('t'); }
        else o.push_back((char)c);
    }
    return o;
}
static std::string log_json(int from) {
    int n = sim_log_count(); if (from < 0) from = 0; if (from > n) from = n;
    std::string j = "{\"total\":" + std::to_string(n) + ",\"lines\":[";
    for (int i = from; i < n; i++) { if (i > from) j += ','; j += '"'; j += jesc(sim_log_line(i)); j += '"'; }
    j += "]}"; return j;
}

static const char *PAGE = R"HTML(<!doctype html>
<html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>TFT70 新 UI · 交互模拟 + G-code 控制台</title>
<style>
*{box-sizing:border-box}body{margin:0;background:#0a0f16;color:#d9e5f0;font-family:-apple-system,"PingFang SC",sans-serif}
main{max-width:1120px;margin:0 auto;padding:18px}
h1{font-size:22px;margin:4px 0 4px}p.sub{font-size:12px;color:#8ea6ba;line-height:1.6;margin:0 0 12px}
.layout{display:flex;gap:20px;align-items:flex-start;flex-wrap:wrap}
.left{flex:0 0 480px;max-width:100%} .left canvas{width:480px;max-width:100%;height:auto;display:block;border:1px solid #2a4055;border-radius:10px;cursor:pointer;background:#000}
.tools{margin:8px 0 0;display:flex;gap:8px;align-items:center;font-size:13px;color:#9db4c8}
button{background:#1c3a52;color:#cfe9ff;border:1px solid #2d5c7b;border-radius:8px;padding:7px 12px;cursor:pointer}
button:hover{background:#244f6e}
aside{flex:1;min-width:320px;min-height:500px;background:#0d1721;border:1px solid #243545;border-radius:12px;padding:12px}
aside h2{font-size:15px;margin:2px 0 8px;color:#cfe5f5}
#log{height:760px;overflow:auto;font:12px/1.55 ui-monospace,Menlo,monospace;white-space:pre-wrap;background:#070c12;border:1px solid #1c2c3c;border-radius:8px;padding:8px}
.hit{color:#ffca75;margin-top:8px;border-top:1px dashed #2b4358;padding-top:6px}
.cmd{color:#8fe0ff}.cmd:before{content:'  ▸ ';color:#55798f}
.empty{color:#607a8f}
</style></head>
<body><main>
<h1>TFT70 新 UI · 交互模拟 + G-code 控制台</h1>
<p class="sub">点左边画布 = 触摸（调用真实 ui_app 的 on_press / on_release / on_tap）；右边实时显示这一下按钮发出的 G-code / 命令。状态数据是假的（205/34℃、4 个示例 .gcode）。</p>
<div class="layout">
<div class="left"><canvas id="c" width="480" height="800"></canvas>
<div class="tools"><button onclick="doReset()">回首页</button><button onclick="clearLog()">清空控制台</button><span id="page">页面：首页</span></div></div>
<aside><h2>G-code / 命令控制台</h2><div id="log"><div class="empty">等待点击…</div></div></aside>
</div></main>
<script>
const PN=['首页','操作 TOOL','移动 MOVE','回零轴 HOME_AXES','预热 PREHEAT','挤出 EXTRUDE','设置 SET','更多 MORE'];
const c=document.getElementById('c'), ctx=c.getContext('2d'), logEl=document.getElementById('log'), pageEl=document.getElementById('page');
let last=0, hasLog=false;
function addHit(t){ if(!hasLog){logEl.innerHTML='';hasLog=true;} const d=document.createElement('div'); d.className='hit'; d.textContent=t; logEl.appendChild(d); logEl.scrollTop=logEl.scrollHeight; }
function addCmd(s){ if(!hasLog){logEl.innerHTML='';hasLog=true;} const d=document.createElement('div'); d.className='cmd'; d.textContent=s; logEl.appendChild(d); logEl.scrollTop=logEl.scrollHeight; }
async function drawBlob(blob){ try { const bmp=await createImageBitmap(blob); ctx.drawImage(bmp,0,0); } catch(e){} }
async function refreshImage(){ const r=await fetch('/img?t='+Date.now()); drawBlob(await r.blob()); }
async function pullLog(){ const r=await fetch('/log?from='+last); const j=await r.json(); for(const s of j.lines) addCmd(s); last=j.total; }
async function doTap(e){ const r=c.getBoundingClientRect(); const x=Math.floor((e.clientX-r.left)*480/r.width); const y=Math.floor((e.clientY-r.top)*800/r.height); const res=await fetch('/tap?x='+x+'&y='+y); const j=await res.json(); pageEl.textContent='页面：'+(PN[j.page]||j.page); addHit('─ 点击 ('+x+','+y+') → '+(PN[j.page]||j.page)+' ─'); await refreshImage(); await pullLog(); }
c.addEventListener('click', doTap);
async function doReset(){ await fetch('/home'); last=0; hasLog=false; logEl.innerHTML='<div class="empty">等待点击…</div>'; pageEl.textContent='页面：首页'; await refreshImage(); await pullLog(); }
async function clearLog(){ await fetch('/log/clear'); last=0; hasLog=false; logEl.innerHTML='<div class="empty">等待点击…</div>'; }
(async()=>{try{const sr=await fetch('/state');const sj=await sr.json();pageEl.textContent='页面：'+(PN[sj.page]||sj.page);}catch(e){}})();
refreshImage(); pullLog();
</script></body></html>)HTML";

static int do_tap(int x, int y) {
    const ui_page_vtbl_t *v = ui_page_vtbl();
    if (v && v->on_press) v->on_press(x, y);
    if (v && v->on_release) v->on_release(x, y);
    v = ui_page_vtbl();
    if (v && v->on_tap) v->on_tap(x, y);
    v = ui_page_vtbl();
    if (v && v->on_poll) v->on_poll();
    fprintf(stderr, "tap %d,%d -> page %d\n", x, y, (int)ui_page_current());
    return (int)ui_page_current();
}

int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : 8765;
    sim_reset_state();
    ui_page_goto(UI_PAGE_HOME);
    int s = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1; setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));
    sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(port); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (bind(s, (sockaddr*)&a, sizeof(a)) < 0) { perror("bind"); return 1; }
    listen(s, 8);
    fprintf(stderr, "TFT70 interactive sim: http://127.0.0.1:%d\n", port);
    for (;;) {
        int fd = accept(s, 0, 0); if (fd < 0) continue;
        char req[8192]; ssize_t n = recv(fd, req, sizeof(req)-1, 0);
        if (n <= 0) { close(fd); continue; }
        req[n] = 0;
        char method[16], path[2048], ver[16];
        if (sscanf(req, "%15s %2047s %15s", method, path, ver) != 3) { close(fd); continue; }
        if (strncmp(path, "/img", 4) == 0) send_bmp(fd);
        else if (strncmp(path, "/tap", 4) == 0) {
            int x = 0, y = 0; char *px = strstr(path, "x="), *py = strstr(path, "y=");
            if (px) x = atoi(px + 2); if (py) y = atoi(py + 2);
            int pg = do_tap(x, y);
            send_json(fd, std::string("{\"page\":") + std::to_string(pg) + "}");
        } else if (strncmp(path, "/log/clear", 10) == 0) { sim_log_clear(); send_json(fd, "{\"ok\":1}"); }
        else if (strncmp(path, "/log", 4) == 0) {
            char *pf = strstr(path, "from="); int from = pf ? atoi(pf + 5) : 0;
            send_json(fd, log_json(from));
        } else if (strncmp(path, "/printing", 9) == 0) {
            char *po = strstr(path, "on="); int on = po ? atoi(po + 3) : 0; sim_printing = on ? 1 : 0; send_json(fd, std::string("{\"printing\":") + (on ? "1" : "0") + "}");
        } else if (strncmp(path, "/home", 5) == 0) { sim_reset_state(); ui_page_goto(UI_PAGE_HOME); send_json(fd, "{\"page\":0}"); }
        else if (strncmp(path, "/state", 6) == 0) { send_json(fd, std::string("{\"page\":") + std::to_string((int)ui_page_current()) + "}"); }
        else send_html(fd, PAGE);
        close(fd);
    }
    return 0;
}