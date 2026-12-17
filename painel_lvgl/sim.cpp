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
  p = &nova("c_normal", 'C', 62);  set(*p,0,"CPU  64~C",1,0); set(*p,1,"GPU  58~C",1,0); set(*p,2,"RAM  41%",0,0); set(*p,3,"VRAM 38%",0,0);
  p = &nova("c_alerta", 'C', 93);  set(*p,0,"CPU  71~C",1,0); set(*p,1,"GPU  92~C",1,1); set(*p,2,"RAM  88%",0,1); set(*p,3,"VRAM 97%",0,1);
  p = &nova("c_semdado", 'C', 0);  set(*p,0,"CPU  --",1,0);  set(*p,1,"GPU  --",1,0);  set(*p,2,"RAM  --",0,0);  set(*p,3,"",0,0);
  p = &nova("b_normal", 'B', 64);  set(*p,0,"CPU  64~C",1,0); set(*p,1,"GPU  58~C",0,0); set(*p,2,"RAM  41%",0,0);
  p = &nova("b_aviso", 'B', 80);   set(*p,0,"CPU  80~C",1,0); set(*p,1,"GPU  74~C",0,0); set(*p,2,"RAM  63%",0,0);
  p = &nova("b_cheio", 'B', 100);  set(*p,0,"CPU 100~C",1,1); set(*p,1,"GPU  96~C",0,1); set(*p,2,"RAM  91%",0,1);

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
