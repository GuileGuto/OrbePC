// sim.cpp -- simulador no PC: mesma ui.cpp, flush_cb grava o framebuffer em arquivo.
#include <lvgl.h>
#include <stdio.h>
#include <string.h>
#include "ui.h"
#include "sim_tick.h"

static uint32_t t_ms = 0;
extern "C" uint32_t sim_millis(void) { return t_ms; }

static uint16_t fb[240 * 240];
static lv_color_t buf1[240 * 40], buf2[240 * 40];
static lv_disp_draw_buf_t draw_buf;

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *c) {
  int w = a->x2 - a->x1 + 1;
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * 240 + x] = c[(y - a->y1) * w + (x - a->x1)].full;
  lv_disp_flush_ready(drv);
}

static void roda(int ms) { for (int i = 0; i < ms; i += 16) { t_ms += 16; lv_timer_handler(); } }

static void salva(const char *nome) {
  FILE *f = fopen(nome, "wb");
  fwrite(fb, 2, 240 * 240, f);
  fclose(f);
}

static void setc(UiPagina &p, int i, const char *t, const char *r, const char *n, const char *u, bool ic, bool al) {
  strncpy(p.l[i].texto, t, sizeof p.l[i].texto - 1);
  p.l[i].estruturada = true;
  strncpy(p.l[i].rot, r, sizeof p.l[i].rot - 1);
  strncpy(p.l[i].num, n, sizeof p.l[i].num - 1);
  strncpy(p.l[i].uni, u, sizeof p.l[i].uni - 1);
  p.l[i].icone = ic; p.l[i].alerta = al;
}
static void set(UiPagina &p, int i, const char *t, bool ic, bool al) {
  strncpy(p.l[i].texto, t, sizeof p.l[i].texto - 1);
  p.l[i].texto[sizeof p.l[i].texto - 1] = 0;
  p.l[i].icone = ic; p.l[i].alerta = al;
}

int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : ".";
  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, 240 * 40);
  static lv_disp_drv_t drv; lv_disp_drv_init(&drv);
  drv.hor_res = 240; drv.ver_res = 240; drv.flush_cb = flush_cb; drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&drv);
  ui_init();

  struct { const char *nome; UiPagina p; } cen[6];
  memset(cen, 0, sizeof cen);
  int n = 0;
  auto nova = [&](const char *nome, char lay, int pct) -> UiPagina & {
    cen[n].nome = nome; cen[n].p.layout = lay; cen[n].p.pct1 = pct; return cen[n++].p;
  };
  UiPagina *p;
  p = &nova("r_padrao", 'C', 37);  setc(*p,0,"CPU  64~C","CPU","64","~C",1,0); setc(*p,1,"GPU  58~C","GPU","58","~C",1,0); set(*p,2,"RAM 12.3 GB",0,0); set(*p,3,"VRAM10.5 GB",0,0);
  p = &nova("r_clock", 'C', 40);   setc(*p,0,"CPU 3400MHz","CPU","3400","MHz",0,0); setc(*p,1,"FAN 1200RPM","FAN","1200","RPM",0,0); set(*p,2,"FPS   144",0,0); set(*p,3,"UP   12.25MB",0,0);
  p = &nova("r_100", 'C', 99);     setc(*p,0,"CPU 100~C","CPU","100","~C",1,1); setc(*p,1,"GPU 105~C","GPU","105","~C",1,1); set(*p,2,"RAM  91 %",0,1); set(*p,3,"VRAM  97 %",0,0);
  p = &nova("r_hora", 'B', 10);    setc(*p,0,"  12:34:56","HORA","12:34","",0,0); set(*p,1,"LIGADO 12h05",0,0); set(*p,2,"T. Ext: 25~C",1,0);
  p = &nova("r_clima", 'B', 0);    setc(*p,0,"   SOL    ","CLIMA","TEMPESTADE","",0,0); set(*p,1,"UMID  80 %",0,0); set(*p,2,"",0,0);
  p = &nova("r_misto", 'C', 55);   setc(*p,0,"","CLIMA","P.NUBLADO","",0,0); setc(*p,1,"","LIGADO","123:45","h",0,0); set(*p,2,"RAM 12.3 GB",0,0); set(*p,3,"VRAM 10.5 GB",0,0);
  ui_splash();
  roda(600);
  { char nome[256]; snprintf(nome, sizeof nome, "%s/splash.rgb565", dir); salva(nome); }
  ui_aplicar(&cen[0].p);          // primeiro dado: sai do splash e faz a varredura de boot
  roda(1500);
  { char nome[256]; snprintf(nome, sizeof nome, "%s/varredura.rgb565", dir); salva(nome); }
  roda(2500);
  for (int i = 0; i < n; i++) {
    ui_aplicar(&cen[i].p);
    roda(700);
    char nome[256]; snprintf(nome, sizeof nome, "%s/%s.rgb565", dir, cen[i].nome);
    salva(nome);
    printf("ok %s\n", cen[i].nome);
  }
  return 0;
}
