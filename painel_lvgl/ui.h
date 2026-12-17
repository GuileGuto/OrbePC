// ui.h -- interface entre o firmware e a UI LVGL do OrbePC.
// A UI nao conhece serial nem hardware: recebe uma UiPagina pronta.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define UI_LINHAS 4

typedef struct {
  char texto[24];   // texto pre-formatado pelo app ("CPU  64~C"); '~' = grau
  bool icone;       // IC: termometro
  bool alerta;      // AL: vermelho
} UiLinha;

typedef struct {
  char layout;      // 'C' (padrao) ou 'B'
  int  pct1;        // R1 0..100 (arco)
  UiLinha l[UI_LINHAS];
} UiPagina;

#ifdef __cplusplus
extern "C" {
#endif
void ui_init(void);                    // cria as telas (chamar uma vez, depois do lv_init)
void ui_splash(void);                  // logo + arco girando (boot / sem dados do app)
void ui_aplicar(const UiPagina *p);    // seguro chamar a cada pacote: so' mexe no LVGL se algo mudou
#ifdef __cplusplus
}
#endif
