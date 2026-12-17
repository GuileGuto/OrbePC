/*
  OrbePC — ESP32-C3 + TFT redondo 1.28" (GC9A01), via USB.
  Firmware 3.x: interface em LVGL 8.3 + driver LovyanGFX (SPI com DMA).

  O app no PC (orbepc_app.py) manda por Serial/USB uma linha por pacote:

    PAGE=0;LAY=C;R1=62;L1=CPU  64~C;L2=GPU  58~C;L3=RAM  41%;L4=VRAM 38%;IC1=1;IC2=1;AL3=1

    PAGE=n      numero da tela (so' serve pra o firmware saber que trocou)
    LAY=C|B     layout da tela: C = arco + duas colunas (padrao)
                                B = um arco, um valor grande
    R1=0..100   % do arco
    L1..L4      linhas JA formatadas pelo app ("ROTULO  valor~C"; ~ vira grau)
    T1..T4      (3.1+) rotulo da linha, ex. "CPU"
    N1..N4      (3.1+) valor grande, ex. "64", "12:05" ou "SOL"
    U1..U4      (3.1+) unidade, ex. "~C", "GB", "%"
                Com N presente, o firmware usa T/N/U em vez de separar o
                texto de L (que continua indo, pro rodape e compatibilidade).
    IC1..IC4=1  mostra o icone de termometro na linha
    AL1..AL4=1  pinta a linha de vermelho (alerta)
    REQVERSAO=1 o firmware responde "DBG:versao=..."
    COLORCPU / COLORGPU / BRIGHT / R2  aceitos e ignorados (compatibilidade
    com o app antigo; o visual agora usa so' cor com significado)

  O protocolo e' o mesmo da 2.0.0 + LAY (3.0) + T/N/U (3.1), todos opcionais.

  BIBLIOTECAS (Library Manager da Arduino IDE):
    - lvgl            versao 8.3.11  (NAO a 9.x)
    - LovyanGFX       (lovyan03) 1.2.0 ou mais nova
  lv_conf.h: copie o arquivo desta pasta para  Documentos\Arduino\libraries\
  (a PASTA libraries, ao lado da pasta "lvgl", nao dentro dela).

  Placa: ESP32C3 Dev Module, "USB CDC On Boot: Enabled".
  Core Arduino-ESP32 3.x.

  Para publicar: suba FIRMWARE_VERSAO, Sketch > Exportar Binario Compilado
  e rode publicar_firmware.ps1 (ver comentarios la').
*/

#define FIRMWARE_VERSAO "3.1.0"

#define LGFX_USE_V1
#include <LovyanGFX.hpp>
#include <lvgl.h>
#include "ui.h"

// ---------------- PINOS DO DISPLAY ----------------
#define TFT_SCK  4
#define TFT_MOSI 6
#define TFT_CS   7
#define TFT_DC   2
#define TFT_RST  10
// Se o desenho sair ESPELHADO, troque 0 por 4 (offset_rotation do LovyanGFX).
#define TFT_OFFSET_ROT 0

class LGFX : public lgfx::LGFX_Device {
  lgfx::Panel_GC9A01 _panel;
  lgfx::Bus_SPI _bus;
 public:
  LGFX() {
    {
      auto cfg = _bus.config();
      cfg.spi_host = SPI2_HOST;
      cfg.spi_mode = 0;
      cfg.freq_write = 40000000;   // 40 MHz; se aparecer ruido, baixe pra 26000000
      cfg.freq_read = 16000000;
      cfg.spi_3wire = true;        // so' escrita (sem MISO)
      cfg.use_lock = true;
      cfg.dma_channel = SPI_DMA_CH_AUTO;
      cfg.pin_sclk = TFT_SCK;
      cfg.pin_mosi = TFT_MOSI;
      cfg.pin_miso = -1;
      cfg.pin_dc = TFT_DC;
      _bus.config(cfg);
      _panel.setBus(&_bus);
    }
    {
      auto cfg = _panel.config();
      cfg.pin_cs = TFT_CS;
      cfg.pin_rst = TFT_RST;
      cfg.pin_busy = -1;
      cfg.panel_width = 240;
      cfg.panel_height = 240;
      cfg.offset_x = 0;
      cfg.offset_y = 0;
      cfg.offset_rotation = TFT_OFFSET_ROT;
      cfg.readable = false;
      cfg.invert = true;           // GC9A01 precisa de inversao ligada
      cfg.rgb_order = false;
      cfg.dlen_16bit = false;
      cfg.bus_shared = false;
      _panel.config(cfg);
    }
    setPanel(&_panel);
  }
};

static LGFX tft;

// ---------------- LVGL: buffer duplo de 40 linhas ----------------
#define LV_LINHAS_BUF 40
static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[240 * LV_LINHAS_BUF];
static lv_color_t buf2[240 * LV_LINHAS_BUF];
static lv_disp_drv_t disp_drv;

static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *c) {
  uint32_t w = a->x2 - a->x1 + 1;
  uint32_t h = a->y2 - a->y1 + 1;
  tft.startWrite();
  tft.setAddrWindow(a->x1, a->y1, w, h);
  tft.writePixels((lgfx::rgb565_t *)&c->full, w * h);
  tft.endWrite();
  lv_disp_flush_ready(drv);
}

// ---------------- ESTADO ----------------
static UiPagina pagina;                       // ultimo conteudo recebido
static int paginaAtual = -1;
static bool emSplash = true;
static unsigned long ultimoDadoRecebido = 0;
static const unsigned long TIMEOUT_SEM_DADOS = 8000;  // ms
static String bufferSerial = "";

static void limparPagina() {
  pagina.pct1 = 0;
  for (int i = 0; i < UI_LINHAS; i++) {
    pagina.l[i].texto[0] = 0;
    pagina.l[i].icone = false;
    pagina.l[i].alerta = false;
    pagina.l[i].estruturada = false;
    pagina.l[i].rot[0] = pagina.l[i].num[0] = pagina.l[i].uni[0] = 0;
  }
}

static void mostrarResetAnormal() {
  esp_reset_reason_t r = esp_reset_reason();
  const char *motivo = NULL;
  if (r == ESP_RST_PANIC) motivo = "PANIC (crash)";
  else if (r == ESP_RST_INT_WDT || r == ESP_RST_TASK_WDT || r == ESP_RST_WDT) motivo = "WATCHDOG";
  else if (r == ESP_RST_BROWNOUT) motivo = "BROWNOUT";
  if (motivo) Serial.printf("DBG:reset anormal: %s\n", motivo);
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);  // sem ninguem lendo, um print nunca trava o loop
#endif

  tft.init();
  tft.fillScreen(0x0000);

  lv_init();
  lv_disp_draw_buf_init(&draw_buf, buf1, buf2, 240 * LV_LINHAS_BUF);
  lv_disp_drv_init(&disp_drv);
  disp_drv.hor_res = 240;
  disp_drv.ver_res = 240;
  disp_drv.flush_cb = flush_cb;
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register(&disp_drv);

  ui_init();
  limparPagina();
  pagina.layout = 'C';

  Serial.printf("DBG:boot reset=%d\n", (int)esp_reset_reason());
  Serial.printf("DBG:versao=%s\n", FIRMWARE_VERSAO);
  mostrarResetAnormal();

  ui_splash();
  emSplash = true;
}

void loop() {
  lerSerial();
  lv_timer_handler();

  // app fechou / parou de mandar dados: volta pro splash
  if (!emSplash && millis() - ultimoDadoRecebido > TIMEOUT_SEM_DADOS) {
    emSplash = true;
    paginaAtual = -1;
    Serial.println("DBG:splash (ficou sem dados)");
    ui_splash();
  }
  delay(5);
}

// Processa NO MAXIMO uma linha por chamada, pra o loop() voltar logo a
// chamar o lv_timer_handler().
void lerSerial() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      processarLinha(bufferSerial);
      bufferSerial = "";
      return;
    } else if (c != '\r') {
      bufferSerial += c;
      if (bufferSerial.length() > 512) {  // '\n' perdido no USB: descarta
        Serial.println("DBG:linha passou de 512 chars -- descartada");
        bufferSerial = "";
      }
    }
  }
}

// Formato: CHAVE=valor;CHAVE=valor;...
void processarLinha(String linha) {
  if (linha.length() == 0) return;

  int paginaPacote = -1;
  bool conteudoNoPacote = false;
  float r1Pacote = -1;
  char layoutPacote = 0;
  bool iconePacote[UI_LINHAS] = {false, false, false, false};
  bool alertaPacote[UI_LINHAS] = {false, false, false, false};
  char textoPacote[UI_LINHAS][24];
  bool temTexto[UI_LINHAS] = {false, false, false, false};
  char rotPacote[UI_LINHAS][14], numPacote[UI_LINHAS][12], uniPacote[UI_LINHAS][10];
  bool temRot[UI_LINHAS] = {false, false, false, false};
  bool temNum[UI_LINHAS] = {false, false, false, false};
  bool temUni[UI_LINHAS] = {false, false, false, false};

  int inicio = 0;
  while (inicio < (int)linha.length()) {
    int fimPar = linha.indexOf(';', inicio);
    if (fimPar < 0) fimPar = linha.length();
    String par = linha.substring(inicio, fimPar);
    int igual = par.indexOf('=');
    if (igual > 0) {
      String chave = par.substring(0, igual);
      String valorStr = par.substring(igual + 1);

      if (chave.length() == 2 && chave.charAt(0) == 'L'
          && chave.charAt(1) >= '1' && chave.charAt(1) <= '4') {
        int idx = chave.charAt(1) - '1';
        strncpy(textoPacote[idx], valorStr.c_str(), sizeof textoPacote[idx] - 1);
        textoPacote[idx][sizeof textoPacote[idx] - 1] = 0;
        temTexto[idx] = true;
        if (valorStr.length() > 0) conteudoNoPacote = true;
      } else if (chave.length() == 2 && (chave.charAt(0) == 'T' || chave.charAt(0) == 'N' || chave.charAt(0) == 'U')
                 && chave.charAt(1) >= '1' && chave.charAt(1) <= '4') {
        int idx = chave.charAt(1) - '1';
        valorStr.trim();
        if (chave.charAt(0) == 'T') {
          strncpy(rotPacote[idx], valorStr.c_str(), sizeof rotPacote[idx] - 1);
          rotPacote[idx][sizeof rotPacote[idx] - 1] = 0;
          temRot[idx] = true;
        } else if (chave.charAt(0) == 'N') {
          strncpy(numPacote[idx], valorStr.c_str(), sizeof numPacote[idx] - 1);
          numPacote[idx][sizeof numPacote[idx] - 1] = 0;
          temNum[idx] = true;
        } else {
          strncpy(uniPacote[idx], valorStr.c_str(), sizeof uniPacote[idx] - 1);
          uniPacote[idx][sizeof uniPacote[idx] - 1] = 0;
          temUni[idx] = true;
        }
      } else if (chave.length() == 3 && chave.charAt(0) == 'I' && chave.charAt(1) == 'C'
                 && chave.charAt(2) >= '1' && chave.charAt(2) <= '4') {
        iconePacote[chave.charAt(2) - '1'] = (valorStr.toInt() != 0);
      } else if (chave.length() == 3 && chave.charAt(0) == 'A' && chave.charAt(1) == 'L'
                 && chave.charAt(2) >= '1' && chave.charAt(2) <= '4') {
        alertaPacote[chave.charAt(2) - '1'] = (valorStr.toInt() != 0);
      } else if (chave == "PAGE") {
        paginaPacote = valorStr.toInt();
      } else if (chave == "LAY") {
        valorStr.trim();
        if (valorStr.length() > 0) layoutPacote = (valorStr.charAt(0) == 'B') ? 'B' : 'C';
      } else if (chave == "R1") {
        r1Pacote = valorStr.toFloat();
        conteudoNoPacote = true;
      } else if (chave == "R2") {
        conteudoNoPacote = true;  // ignorado nos layouts novos
      } else if (chave == "REQVERSAO") {
        Serial.printf("DBG:versao=%s\n", FIRMWARE_VERSAO);
      }
      // COLORCPU / COLORGPU / BRIGHT: aceitos e ignorados
    }
    inicio = fimPar + 1;
  }

  // PAGE != 0 sem conteudo e' tratado como pagina 0 (blindagem contra pacote vazio)
  if (paginaPacote >= 0) {
    int p = (paginaPacote != 0 && !conteudoNoPacote) ? 0 : paginaPacote;
    if (p != paginaAtual) {
      paginaAtual = p;
      limparPagina();  // pagina nova nao herda arco/linhas da anterior
    }
  }

  if (layoutPacote) pagina.layout = layoutPacote;
  if (r1Pacote >= 0) pagina.pct1 = (int)(r1Pacote + 0.5f);
  for (int i = 0; i < UI_LINHAS; i++) {
    if (temTexto[i]) {
      strncpy(pagina.l[i].texto, textoPacote[i], sizeof pagina.l[i].texto - 1);
      pagina.l[i].texto[sizeof pagina.l[i].texto - 1] = 0;
    }
    // campos separados: valem so' se o pacote trouxe N (app 1.8+); sem N,
    // o firmware volta a separar o texto de L como na 3.0
    pagina.l[i].estruturada = temNum[i];
    if (temNum[i]) {
      strncpy(pagina.l[i].num, numPacote[i], sizeof pagina.l[i].num);
      if (temRot[i]) strncpy(pagina.l[i].rot, rotPacote[i], sizeof pagina.l[i].rot);
      else pagina.l[i].rot[0] = 0;
      if (temUni[i]) strncpy(pagina.l[i].uni, uniPacote[i], sizeof pagina.l[i].uni);
      else pagina.l[i].uni[0] = 0;
    }
    pagina.l[i].icone = iconePacote[i];   // reafirmado em todo pacote
    pagina.l[i].alerta = alertaPacote[i];
  }

  ultimoDadoRecebido = millis();
  emSplash = false;
  ui_aplicar(&pagina);
}
