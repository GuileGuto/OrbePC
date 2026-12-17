// ui.cpp -- telas LVGL do OrbePC: layout C (arco + duas colunas) e B (um arco, um valor).
#include "ui.h"
#include <lvgl.h>
#include <string.h>
#include <stdio.h>

extern "C" {
LV_FONT_DECLARE(fnt_num80)
LV_FONT_DECLARE(fnt_num64)
LV_FONT_DECLARE(fnt_num48)
LV_FONT_DECLARE(fnt_num40)
LV_FONT_DECLARE(fnt_lbl20)
LV_FONT_DECLARE(fnt_lbl16)
LV_FONT_DECLARE(fnt_lbl32)
extern const lv_img_dsc_t ico_termometro;
}

// ---- paleta (cor so' com significado) ----
#define COR_TEXTO   lv_color_hex(0xEDEDED)
#define COR_ROTULO  lv_color_hex(0x7C7C7C)
#define COR_TRILHO  lv_color_hex(0x1C1C1C)
#define COR_OK      lv_color_hex(0x2EC27E)
#define COR_AVISO   lv_color_hex(0xF5A524)
#define COR_CRIT    lv_color_hex(0xE5484D)

#define ARCO_LADO   232
#define ARCO_LARG   16

// ---- campos de uma linha: "CPU  64~C" -> rotulo "CPU", numero "64", unidade "°C" ----
typedef struct { char rot[14]; char num[12]; char uni[12]; } Campos;

static void separar(const char *t, Campos &c) {
  c.rot[0] = c.num[0] = c.uni[0] = 0;
  const char *p = t;
  while (*p && !((*p >= '0' && *p <= '9') || (*p == '-' && p[1] >= '0' && p[1] <= '9'))) p++;
  if (!*p) {                                   // sem numero (ex.: "CPU  --")
    strncpy(c.num, "--", sizeof c.num - 1);
    int n = 0; const char *q = t;
    while (*q && n < (int)sizeof c.rot - 1) {
      if (*q == '-' ) break;
      c.rot[n++] = *q++;
    }
    while (n > 0 && (c.rot[n-1] == ' ' || c.rot[n-1] == ':')) n--;
    c.rot[n] = 0;
    return;
  }
  int n = 0;
  for (const char *q = t; q < p && n < (int)sizeof c.rot - 1; q++) c.rot[n++] = *q;
  while (n > 0 && (c.rot[n-1] == ' ' || c.rot[n-1] == ':')) n--;
  c.rot[n] = 0;
  int m = 0;
  while ((*p >= '0' && *p <= '9') || *p == '.' || (*p == '-' && m == 0)) {
    if (m < (int)sizeof c.num - 1) c.num[m++] = *p;
    p++;
  }
  c.num[m] = 0;
  while (*p == ' ') p++;
  int u = 0;
  for (; *p && u < (int)sizeof c.uni - 3; p++) {
    if (*p == '~') { c.uni[u++] = (char)0xC2; c.uni[u++] = (char)0xB0; }
    else c.uni[u++] = *p;
  }
  c.uni[u] = 0;
}

// copia a unidade trocando '~' pelo simbolo de grau (UTF-8)
static void copiar_unidade(const char *src, char *dst, size_t cap) {
  size_t u = 0;
  for (; *src && u + 3 < cap; src++) {
    if (*src == '~') { dst[u++] = (char)0xC2; dst[u++] = (char)0xB0; }
    else dst[u++] = *src;
  }
  dst[u] = 0;
}

// rotulo/valor/unidade de uma linha: campos enviados pelo app (3.1+) ou,
// sem eles (app antigo), separados a partir do texto da linha
static void campos_da_linha(const UiLinha &l, Campos &c) {
  if (!l.estruturada) { separar(l.texto, c); return; }
  strncpy(c.rot, l.rot, sizeof c.rot - 1); c.rot[sizeof c.rot - 1] = 0;
  strncpy(c.num, l.num[0] ? l.num : "--", sizeof c.num - 1); c.num[sizeof c.num - 1] = 0;
  copiar_unidade(l.uni, c.uni, sizeof c.uni);
}

// ---- escolha de fonte: a maior da lista em que o texto cabe na largura ----
static bool eh_numerico(const char *s) {
  if (!*s) return false;
  for (; *s; s++)
    if (!((*s >= '0' && *s <= '9') || *s == '.' || *s == '-' || *s == ':')) return false;
  return true;
}
static const lv_font_t *fonte_que_cabe(const char *t, const lv_font_t *const *lista, int n, int largura) {
  for (int i = 0; i < n; i++) {
    lv_point_t sz;
    lv_txt_get_size(&sz, t, lista[i], 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
    if (sz.x <= largura) return lista[i];
  }
  return lista[n - 1];
}
static void set_fonte(lv_obj_t *l, const lv_font_t *f) {
  if (lv_obj_get_style_text_font(l, LV_PART_MAIN) != f) lv_obj_set_style_text_font(l, f, LV_PART_MAIN);
}
// numeros (digitos . - :) usam as fontes numericas; texto (ex.: "SOL") as de rotulo
static const lv_font_t *const NUM_C[] = {&fnt_num64, &fnt_num48, &fnt_num40};
static const lv_font_t *const NUM_B[] = {&fnt_num80, &fnt_num64, &fnt_num48, &fnt_num40};
static const lv_font_t *const TXT_GRANDE[] = {&fnt_lbl32, &fnt_lbl20, &fnt_lbl16};
#define COL_C_LARG 84   // largura maxima de cada coluna do layout C
#define VAL_B_LARG 196  // largura maxima do valor grande do layout B

// texto compacto para rodape: "RAM 41%" (sem espacos duplicados, ~ vira grau)
static void compacto(const char *t, char *out, size_t cap) {
  size_t n = 0; bool esp = true;
  for (; *t && n + 3 < cap; t++) {
    if (*t == ' ') { if (!esp) out[n++] = ' '; esp = true; continue; }
    esp = false;
    if (*t == '~') { out[n++] = (char)0xC2; out[n++] = (char)0xB0; }
    else out[n++] = *t;
  }
  while (n > 0 && out[n-1] == ' ') n--;
  out[n] = 0;
}

// ---- utilidades que so' mexem no LVGL quando algo muda ----
static void set_texto(lv_obj_t *l, const char *t) {
  if (strcmp(lv_label_get_text(l), t) != 0) lv_label_set_text(l, t);
}
static void set_cor_texto(lv_obj_t *l, lv_color_t c) {
  if (lv_obj_get_style_text_color(l, LV_PART_MAIN).full != c.full)
    lv_obj_set_style_text_color(l, c, LV_PART_MAIN);
}
static void set_visivel(lv_obj_t *o, bool v) {
  if (v == !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
  if (v) lv_obj_clear_flag(o, LV_OBJ_FLAG_HIDDEN); else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static lv_obj_t *novo_label(lv_obj_t *pai, const lv_font_t *f, lv_color_t cor) {
  lv_obj_t *l = lv_label_create(pai);
  lv_obj_set_style_text_font(l, f, 0);
  lv_obj_set_style_text_color(l, cor, 0);
  lv_label_set_text(l, "");
  return l;
}

static lv_obj_t *nova_linha_flex(lv_obj_t *pai, int gap) {
  lv_obj_t *r = lv_obj_create(pai);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, gap, 0);
  lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

// ---- arco de 270 graus (rotation 135, bg 0-270) ----
typedef struct { lv_obj_t *arco; int valor; uint32_t cor; bool varrendo; int alvo_pend; } Arco;

static void arco_criar(Arco &a, lv_obj_t *pai) {
  a.arco = lv_arc_create(pai);
  lv_obj_remove_style_all(a.arco);
  lv_obj_set_size(a.arco, ARCO_LADO, ARCO_LADO);
  lv_obj_align(a.arco, LV_ALIGN_CENTER, 0, 0);
  lv_obj_clear_flag(a.arco, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_rotation(a.arco, 135);
  lv_arc_set_bg_angles(a.arco, 0, 270);
  lv_arc_set_range(a.arco, 0, 1000);
  lv_arc_set_value(a.arco, 0);
  lv_obj_set_style_arc_width(a.arco, ARCO_LARG, LV_PART_MAIN);
  lv_obj_set_style_arc_width(a.arco, ARCO_LARG, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(a.arco, COR_TRILHO, LV_PART_MAIN);
  lv_obj_set_style_arc_color(a.arco, COR_OK, LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(a.arco, true, LV_PART_MAIN);
  lv_obj_set_style_arc_rounded(a.arco, true, LV_PART_INDICATOR);
  a.valor = 0; a.cor = COR_OK.full; a.varrendo = false; a.alvo_pend = 0;
}

static void arco_anim_cb(void *o, int32_t v) { lv_arc_set_value((lv_obj_t *)o, (int16_t)v); }

// anima o arco ate 'alvo' (0..1000), so' se mudou >= 2/1000
static void arco_ir(Arco &a, int alvo) {
  int d = alvo - a.valor; if (d < 0) d = -d;
  if (d < 2) return;
  lv_anim_t an; lv_anim_init(&an);
  lv_anim_set_var(&an, a.arco);
  lv_anim_set_exec_cb(&an, arco_anim_cb);
  lv_anim_set_values(&an, a.valor, alvo);
  lv_anim_set_time(&an, 320);
  lv_anim_set_path_cb(&an, lv_anim_path_overshoot);
  lv_anim_start(&an);
  a.valor = alvo;
}

static void arco_atualizar(Arco &a, int pct) {
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  int alvo = pct * 10;
  lv_color_t cor = pct >= 90 ? COR_CRIT : (pct >= 75 ? COR_AVISO : COR_OK);
  if (cor.full != a.cor) { a.cor = cor.full; lv_obj_set_style_arc_color(a.arco, cor, LV_PART_INDICATOR); }
  if (a.varrendo) { a.alvo_pend = alvo; return; }   // durante a varredura de boot so' guarda o alvo
  arco_ir(a, alvo);
}

// "teste dos mostradores": sobe ate o maximo, volta a zero e assenta no valor real
static void arco_varredura_cb(void *o, int32_t x) { lv_arc_set_value((lv_obj_t *)o, (int16_t)(x < 1000 ? x : 2000 - x)); }
static struct { Arco *c, *b; } arcos_ref = {NULL, NULL};
static void arco_varredura_fim(lv_anim_t *an) {
  Arco *a = (an->var == arcos_ref.c->arco) ? arcos_ref.c : arcos_ref.b;
  a->varrendo = false;
  a->valor = 0;
  arco_ir(*a, a->alvo_pend);
}
static void arco_varrer(Arco &a) {
  lv_anim_del(a.arco, arco_anim_cb);
  a.varrendo = true; a.valor = 0;
  lv_arc_set_value(a.arco, 0);
  lv_anim_t an; lv_anim_init(&an);
  lv_anim_set_var(&an, a.arco);
  lv_anim_set_exec_cb(&an, arco_varredura_cb);
  lv_anim_set_values(&an, 0, 2000);
  lv_anim_set_time(&an, 2400);
  lv_anim_set_path_cb(&an, lv_anim_path_ease_in_out);
  lv_anim_set_ready_cb(&an, arco_varredura_fim);
  lv_anim_start(&an);
}

static lv_obj_t *nova_tela(void) {
  lv_obj_t *s = lv_obj_create(NULL);
  lv_obj_remove_style_all(s);
  lv_obj_set_size(s, 240, 240);
  lv_obj_set_style_bg_color(s, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  lv_obj_clear_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

static void aplicar_icone(lv_obj_t *img, bool tem, lv_color_t cor) {
  set_visivel(img, tem);
  if (tem) lv_obj_set_style_img_recolor(img, cor, 0);
}
static lv_obj_t *novo_icone(lv_obj_t *pai) {
  lv_obj_t *i = lv_img_create(pai);
  lv_img_set_src(i, &ico_termometro);
  lv_obj_set_style_img_recolor_opa(i, LV_OPA_COVER, 0);
  lv_obj_set_style_img_recolor(i, COR_ROTULO, 0);
  lv_obj_add_flag(i, LV_OBJ_FLAG_HIDDEN);
  return i;
}

// ================= layout C =================
typedef struct {
  lv_obj_t *scr; Arco arco;
  lv_obj_t *pct, *div;
  lv_obj_t *num[2], *sub_row[2], *ico[2], *sub[2];
  lv_obj_t *rod_row, *rod[2];
} TelaC;
static TelaC tc;

static void criar_C(void) {
  tc.scr = nova_tela();
  arco_criar(tc.arco, tc.scr);
  tc.pct = novo_label(tc.scr, &fnt_lbl20, COR_ROTULO);
  lv_obj_align(tc.pct, LV_ALIGN_CENTER, 0, -66);
  tc.div = lv_obj_create(tc.scr);
  lv_obj_remove_style_all(tc.div);
  lv_obj_set_size(tc.div, 1, 70);
  lv_obj_set_style_bg_color(tc.div, lv_color_hex(0x2A2A2A), 0);
  lv_obj_set_style_bg_opa(tc.div, LV_OPA_COVER, 0);
  lv_obj_align(tc.div, LV_ALIGN_CENTER, 0, 2);
  for (int i = 0; i < 2; i++) {
    int dx = i == 0 ? -46 : 46;
    tc.num[i] = novo_label(tc.scr, &fnt_num64, COR_TEXTO);
    lv_obj_align(tc.num[i], LV_ALIGN_CENTER, dx, -6);
    tc.sub_row[i] = nova_linha_flex(tc.scr, 3);
    tc.ico[i] = novo_icone(tc.sub_row[i]);
    tc.sub[i] = novo_label(tc.sub_row[i], &fnt_lbl16, COR_ROTULO);
    lv_obj_align(tc.sub_row[i], LV_ALIGN_CENTER, dx, 32);
  }
  tc.rod_row = nova_linha_flex(tc.scr, 12);
  for (int i = 0; i < 2; i++) tc.rod[i] = novo_label(tc.rod_row, &fnt_lbl16, COR_ROTULO);
  lv_obj_align(tc.rod_row, LV_ALIGN_CENTER, 0, 82);
}

static void aplicar_C(const UiPagina *p) {
  char b[16]; snprintf(b, sizeof b, "%d%%", p->pct1 < 0 ? 0 : (p->pct1 > 100 ? 100 : p->pct1));
  set_texto(tc.pct, b);
  arco_atualizar(tc.arco, p->pct1);
  for (int i = 0; i < 2; i++) {
    const UiLinha &l = p->l[i];
    Campos c; campos_da_linha(l, c);
    if (eh_numerico(c.num)) set_fonte(tc.num[i], fonte_que_cabe(c.num, NUM_C, 3, COL_C_LARG));
    else set_fonte(tc.num[i], fonte_que_cabe(c.num, TXT_GRANDE, 3, COL_C_LARG));
    set_texto(tc.num[i], c.num);
    set_cor_texto(tc.num[i], l.alerta ? COR_CRIT : COR_TEXTO);
    char s[28]; snprintf(s, sizeof s, c.uni[0] ? "%s %s" : "%s", c.rot, c.uni);
    set_texto(tc.sub[i], s);
    aplicar_icone(tc.ico[i], l.icone, l.alerta ? COR_CRIT : COR_ROTULO);
  }
  for (int i = 0; i < 2; i++) {
    const UiLinha &l = p->l[2 + i];
    char t[28]; compacto(l.texto, t, sizeof t);
    set_texto(tc.rod[i], t);
    set_cor_texto(tc.rod[i], l.alerta ? COR_CRIT : COR_ROTULO);
    set_visivel(tc.rod[i], t[0] != 0);
  }
}

// ================= layout B =================
typedef struct {
  lv_obj_t *scr; Arco arco;
  lv_obj_t *num, *sub_row, *ico, *sub;
  lv_obj_t *rod_row, *rod[2];
} TelaB;
static TelaB tb;

static void criar_B(void) {
  tb.scr = nova_tela();
  arco_criar(tb.arco, tb.scr);
  tb.num = novo_label(tb.scr, &fnt_num80, COR_TEXTO);
  lv_obj_align(tb.num, LV_ALIGN_CENTER, 0, -8);
  tb.sub_row = nova_linha_flex(tb.scr, 4);
  tb.ico = novo_icone(tb.sub_row);
  tb.sub = novo_label(tb.sub_row, &fnt_lbl20, COR_ROTULO);
  lv_obj_align(tb.sub_row, LV_ALIGN_CENTER, 0, 46);
  tb.rod_row = nova_linha_flex(tb.scr, 12);
  for (int i = 0; i < 2; i++) tb.rod[i] = novo_label(tb.rod_row, &fnt_lbl16, COR_ROTULO);
  lv_obj_align(tb.rod_row, LV_ALIGN_CENTER, 0, 84);
}

static void aplicar_B(const UiPagina *p) {
  arco_atualizar(tb.arco, p->pct1);
  const UiLinha &l = p->l[0];
  Campos c; campos_da_linha(l, c);
  if (eh_numerico(c.num)) set_fonte(tb.num, fonte_que_cabe(c.num, NUM_B, 4, VAL_B_LARG));
  else set_fonte(tb.num, fonte_que_cabe(c.num, TXT_GRANDE, 3, VAL_B_LARG));
  set_texto(tb.num, c.num);
  set_cor_texto(tb.num, l.alerta ? COR_CRIT : COR_TEXTO);
  char s[28]; snprintf(s, sizeof s, c.uni[0] ? "%s %s" : "%s", c.rot, c.uni);
  set_texto(tb.sub, s);
  aplicar_icone(tb.ico, l.icone, l.alerta ? COR_CRIT : COR_ROTULO);
  for (int i = 0; i < 2; i++) {
    const UiLinha &r = p->l[1 + i];
    char t[28]; compacto(r.texto, t, sizeof t);
    set_texto(tb.rod[i], t);
    set_cor_texto(tb.rod[i], r.alerta ? COR_CRIT : COR_ROTULO);
    set_visivel(tb.rod[i], t[0] != 0);
  }
}

// ================= splash =================
static lv_obj_t *scr_splash, *arco_splash;
static void splash_rot_cb(void *o, int32_t v) { lv_arc_set_rotation((lv_obj_t *)o, (uint16_t)v); }

static void criar_splash(void) {
  scr_splash = nova_tela();
  lv_obj_t *logo = novo_label(scr_splash, &fnt_lbl32, lv_color_hex(0xFF7A1A));
  lv_label_set_text(logo, "OrbePC");
  lv_obj_align(logo, LV_ALIGN_CENTER, 0, 0);
  arco_splash = lv_arc_create(scr_splash);
  lv_obj_remove_style_all(arco_splash);
  lv_obj_set_size(arco_splash, 208, 208);
  lv_obj_align(arco_splash, LV_ALIGN_CENTER, 0, 0);
  lv_obj_clear_flag(arco_splash, LV_OBJ_FLAG_CLICKABLE);
  lv_arc_set_bg_angles(arco_splash, 0, 0);
  lv_arc_set_angles(arco_splash, 0, 50);
  lv_obj_set_style_arc_width(arco_splash, 6, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(arco_splash, lv_color_hex(0xFF7A1A), LV_PART_INDICATOR);
  lv_obj_set_style_arc_rounded(arco_splash, true, LV_PART_INDICATOR);
  lv_obj_set_style_arc_opa(arco_splash, LV_OPA_TRANSP, LV_PART_MAIN);
}

// ================= API =================
static lv_obj_t *tela_atual = NULL;

extern "C" void ui_init(void) {
  criar_C();
  criar_B();
  criar_splash();
  arcos_ref.c = &tc.arco; arcos_ref.b = &tb.arco;
  tela_atual = NULL;
}

extern "C" void ui_splash(void) {
  if (tela_atual == scr_splash) return;
  lv_anim_t an; lv_anim_init(&an);
  lv_anim_set_var(&an, arco_splash);
  lv_anim_set_exec_cb(&an, splash_rot_cb);
  lv_anim_set_values(&an, 0, 359);
  lv_anim_set_time(&an, 1100);
  lv_anim_set_repeat_count(&an, LV_ANIM_REPEAT_INFINITE);
  lv_anim_set_path_cb(&an, lv_anim_path_linear);
  lv_anim_start(&an);
  if (tela_atual == NULL) lv_scr_load(scr_splash);
  else lv_scr_load_anim(scr_splash, LV_SCR_LOAD_ANIM_FADE_ON, 160, 0, false);
  tela_atual = scr_splash;
}

extern "C" void ui_aplicar(const UiPagina *p) {
  lv_obj_t *alvo = (p->layout == 'B') ? tb.scr : tc.scr;
  bool veio_do_splash = (tela_atual == scr_splash || tela_atual == NULL);
  if (p->layout == 'B') aplicar_B(p); else aplicar_C(p);
  if (alvo != tela_atual) {
    if (tela_atual == scr_splash) lv_anim_del(arco_splash, splash_rot_cb);
    if (tela_atual == NULL) lv_scr_load(alvo);
    else lv_scr_load_anim(alvo, LV_SCR_LOAD_ANIM_FADE_ON, 160, 0, false);
    tela_atual = alvo;
  }
  if (veio_do_splash) arco_varrer(p->layout == 'B' ? tb.arco : tc.arco);
}
