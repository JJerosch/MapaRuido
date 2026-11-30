/*
 * Mapa de Ruído de Curitiba - firmware v2 (ESP32 como SERVIDOR HTTP)
 * Disciplina: Conectividade em Sistemas Ciberfísicos (PUCPR)
 *
 * O que este firmware faz:
 *   - Sensor:  microfone MAX4466 (analógico, GPIO34) -> nível sonoro em dB
 *   - Local:   coordenada fixa (latitude/longitude), definida pela página (/local) ou por comando
 *   - Atuador: display OLED SSD1306 (I2C) -> mostra conexão, nível e local; muda de
 *              estado por COMANDOS RECEBIDOS PELA REDE (tela, limiar de alerta)
 *   - Rede:    Wi-Fi no hotspot do celular (reconecta sozinho) + rede própria (AP) de reserva
 *   - Servidor HTTP na porta 80 (rotas abaixo) que também entrega a página do mapa
 *   - Memória: histórico e eventos gravados na flash (LittleFS), em CSV
 *
 * Rotas HTTP:
 *   GET /                    página do mapa (cliente)
 *   GET /status              estado do sistema (JSON)
 *   GET /sensor              leitura atual do som (JSON)
 *   GET /atuador?...         comandos: tela=0|1|2|prox, limiar=NN, zerar=1,
 *                            calibrar=NN, lat=..&lon=.., limpar=1
 *   GET /historico           últimas medições gravadas na flash (JSON)
 *   GET /historico.csv       arquivo CSV completo para download
 *   GET /eventos             últimos eventos de som alto (JSON)
 *   GET /hora?t=EPOCH        acerta o relógio (usado pela página se não houver NTP)
 *
 * Bibliotecas (Gerenciador de Bibliotecas do Arduino IDE):
 *   Adafruit SSD1306 e Adafruit GFX Library
 * Placa: "DOIT ESP32 DEVKIT V1" (pacote esp32 da Espressif)
 */

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include <vector>
#include "pagina.h"   // página HTML (gerada por tools/gerar_pagina.py a partir de src/client)

// ===================== CONFIGURAÇÃO (edite aqui) =====================
const char* WIFI_SSID = "SEU_HOTSPOT";     // nome do hotspot do celular (2,4 GHz, sem acentos)
const char* WIFI_PASS = "SUA_SENHA";       // senha do hotspot
const char* AP_SSID   = "MapaRuido";       // rede própria do ESP32 (reserva)
const char* AP_PASS   = "mapa12345";       // mínimo 8 caracteres

#define PIN_MIC     34      // MAX4466 OUT (ADC1, só entrada)
#define PIN_SDA     21
#define PIN_SCL     22
#define OLED_ADDR   0x3C

const uint16_t N_AMOSTRAS       = 256;          // amostras por medição (~10 ms)
const unsigned long PERIODO_MEDIDA_MS = 50;     // uma medição a cada 50 ms
const unsigned long PERIODO_HIST_MS   = 10000;  // grava uma linha de histórico a cada 10 s
const unsigned long PERIODO_OLED_MS   = 250;
const unsigned long INTERVALO_EVENTO_MS = 3000; // mínimo entre dois eventos de som alto
const size_t MAX_ARQUIVO_BYTES  = 100 * 1024;   // ao passar disso, o arquivo é "rodado"

const char* ARQ_HIST    = "/hist2.csv";
const char* ARQ_HIST_OLD = "/hist2_old.csv";
const char* ARQ_EVT     = "/eventos2.csv";
const char* ARQ_EVT_OLD = "/eventos2_old.csv";
const char* CAB_HIST = "epoch,uptime_s,lat,lon,leq_db,max_db";
const char* CAB_EVT  = "epoch,uptime_s,lat,lon,db";

// ===================== OBJETOS =====================
WebServer server(80);
Adafruit_SSD1306 display(128, 64, &Wire, -1);
Preferences prefs;

void desenharOLED(bool conectando);   // declarada aqui porque iniciarWifi() a usa antes da definição

// ===================== ESTADO =====================
// Sensor de som
float dbAtual = 0, dbLeq = 0, dbPico = 0;
double energiaLeq = 0;                 // média móvel (~1 s) da energia, para o Leq
double somaEnergiaHist = 0; uint32_t nHist = 0; float maxHist = 0;  // acumuladores de 10 s
float calOffset = 20.0;                // dB = 20*log10(rms em contagens do ADC) + calOffset
bool calibrado = false;

// Atuador (OLED) - estas variáveis mudam por comando de rede
uint8_t tela = 0;                      // 0 = status, 1 = nível, 2 = local
float limiar = 75.0;                   // acima disso: evento + OLED em ALERTA
unsigned long alertaAte = 0;

// Localização
double latFixa = -25.4515693, lonFixa = -49.2527472;

// Rede e tempo
bool apAtivo = false;
bool ntpIniciado = false;
unsigned long ultimaConexao = 0, ultimoCheckWifi = 0;

// Eventos recentes em RAM (os dados completos ficam na flash)
unsigned long ultimoEvento = 0;
uint32_t totalEventos = 0;

// ===================== UTILIDADES =====================
bool conectado() { return WiFi.status() == WL_CONNECTED; }
bool horaOk()    { return time(nullptr) > (time_t)1700000000; }   // relógio já foi acertado?
time_t agora()   { return horaOk() ? time(nullptr) : 0; }


String ipAtual() {
  if (conectado()) return WiFi.localIP().toString();
  if (apAtivo) return WiFi.softAPIP().toString();
  return "-";
}

// ===================== FLASH (LittleFS) =====================
// Anexa uma linha ao CSV. Se o arquivo passar do limite, vira "_old" (o antigo é descartado).
void anexarLinha(const char* arq, const char* arqOld, const char* cab, const String& linha) {
  if (LittleFS.exists(arq)) {
    File f = LittleFS.open(arq, "r");
    size_t tam = f.size();
    f.close();
    if (tam > MAX_ARQUIVO_BYTES) {
      LittleFS.remove(arqOld);
      LittleFS.rename(arq, arqOld);
    }
  }
  bool novo = !LittleFS.exists(arq);
  File f = LittleFS.open(arq, "a");
  if (!f) { Serial.println("Erro ao abrir arquivo na flash"); return; }
  if (novo) f.println(cab);
  f.println(linha);
  f.close();
}

// Lê só o final do arquivo (evita carregar tudo na RAM) e devolve as últimas n linhas em JSON.
String ultimasLinhasJson(const char* arq, int n) {
  String saida = "{\"linhas\":[";
  File f = LittleFS.open(arq, "r");
  if (f) {
    size_t tam = f.size();
    size_t ini = tam > 9000 ? tam - 9000 : 0;
    f.seek(ini);
    String conteudo = f.readString();
    f.close();
    std::vector<String> linhas;
    int pos = 0;
    if (ini > 0) {                      // a primeira linha pode estar cortada: descarta
      pos = conteudo.indexOf('\n');
      pos = (pos < 0) ? conteudo.length() : pos + 1;
    }
    while (pos < (int)conteudo.length()) {
      int fim = conteudo.indexOf('\n', pos);
      if (fim < 0) fim = conteudo.length();
      String l = conteudo.substring(pos, fim);
      l.trim();
      if (l.length() > 0 && !l.startsWith("epoch")) linhas.push_back(l);
      pos = fim + 1;
    }
    int de = (int)linhas.size() > n ? (int)linhas.size() - n : 0;
    for (int i = de; i < (int)linhas.size(); i++) {
      if (i > de) saida += ",";
      saida += "\"" + linhas[i] + "\"";
    }
  }
  saida += "]}";
  return saida;
}

String linhaRegistro(float valorA, float valorB, bool temDois) {
  // epoch,uptime_s,lat,lon,valor[,valor2]
  String l = String((unsigned long)agora()) + "," + String(millis() / 1000) + "," +
             String(latFixa, 6) + "," + String(lonFixa, 6) + "," +
             String(valorA, 1);
  if (temDois) l += "," + String(valorB, 1);
  return l;
}

// ===================== SENSOR DE SOM =====================
// Lê N amostras, tira a média (nível DC do MAX4466, ~VCC/2) e calcula o RMS do que sobra
// (o sinal de áudio). O dB é relativo: 20*log10(rms) + calOffset.
void medirSom() {
  static uint16_t amostras[N_AMOSTRAS];
  uint32_t soma = 0;
  for (uint16_t i = 0; i < N_AMOSTRAS; i++) {
    amostras[i] = analogRead(PIN_MIC);
    soma += amostras[i];
  }
  float media = (float)soma / N_AMOSTRAS;
  double somaQuad = 0;
  for (uint16_t i = 0; i < N_AMOSTRAS; i++) {
    float d = amostras[i] - media;
    somaQuad += d * d;
  }
  float rms = sqrt(somaQuad / N_AMOSTRAS);
  if (rms < 1.0) rms = 1.0;                       // evita log de zero

  dbAtual = 20.0 * log10(rms) + calOffset;
  if (dbAtual > dbPico) dbPico = dbAtual;

  // Leq de ~1 s: média móvel exponencial da ENERGIA (não dos dB)
  double energia = pow(10.0, dbAtual / 10.0);
  energiaLeq = (energiaLeq == 0) ? energia : energiaLeq * 0.95 + energia * 0.05;
  dbLeq = 10.0 * log10(energiaLeq);

  // acumuladores para a linha de histórico de 10 s
  somaEnergiaHist += energia; nHist++;
  if (dbAtual > maxHist) maxHist = dbAtual;

  // evento de som alto
  if (dbAtual >= limiar) {
    alertaAte = millis() + 1500;
    if (millis() - ultimoEvento > INTERVALO_EVENTO_MS) {
      ultimoEvento = millis();
      totalEventos++;
      anexarLinha(ARQ_EVT, ARQ_EVT_OLD, CAB_EVT, linhaRegistro(dbAtual, 0, false));
    }
  }
}

void gravarHistorico() {
  if (nHist == 0) return;
  float leq10 = 10.0 * log10(somaEnergiaHist / nHist);
  anexarLinha(ARQ_HIST, ARQ_HIST_OLD, CAB_HIST, linhaRegistro(leq10, maxHist, true));
  somaEnergiaHist = 0; nHist = 0; maxHist = 0;
}

// ===================== WI-FI =====================
void iniciarNtp() {
  configTime(-3 * 3600, 0, "pool.ntp.org", "time.google.com");   // Brasília (UTC-3)
  ntpIniciado = true;
}

void iniciarAP() {
  WiFi.mode(WIFI_AP_STA);                 // mantém a tentativa no hotspot e abre a rede própria
  WiFi.softAP(AP_SSID, AP_PASS);
  apAtivo = true;
  Serial.print("AP ativo: "); Serial.print(AP_SSID);
  Serial.print("  IP: "); Serial.println(WiFi.softAPIP());
}

void iniciarWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (!conectado() && millis() - t0 < 15000) {
    desenharOLED(true);
    delay(250);
  }
  if (conectado()) {
    ultimaConexao = millis();
    Serial.print("Conectado! IP: "); Serial.println(WiFi.localIP());
    iniciarNtp();
  } else {
    Serial.println("Hotspot nao encontrado: abrindo rede propria");
    iniciarAP();
  }
}

// Chamado no loop: reconecta ao hotspot se cair e abre o AP se ficar muito tempo fora.
void verificarWifi() {
  if (millis() - ultimoCheckWifi < 5000) return;
  ultimoCheckWifi = millis();
  if (conectado()) {
    ultimaConexao = millis();
    if (!ntpIniciado) iniciarNtp();
  } else {
    WiFi.reconnect();
    if (!apAtivo && millis() - ultimaConexao > 20000) iniciarAP();
  }
}

// ===================== OLED (ATUADOR) =====================
// Todas as telas começam com o estado da conexão: "Conectado" ou "Desconectado".
void desenharOLED(bool conectando) {
  static bool invertido = false;
  bool alerta = millis() < alertaAte;
  if (alerta != invertido) { display.invertDisplay(alerta); invertido = alerta; }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(conectando ? "Conectando..." : (conectado() ? "Conectado" : "Desconectado"));
  display.setCursor(104, 0);
  display.print(tela + 1); display.print("/3");
  display.drawFastHLine(0, 9, 128, SSD1306_WHITE);

  if (conectando) { display.display(); return; }

  if (tela == 0) {                                   // ---- STATUS ----
    display.setCursor(0, 13); display.print("IP: "); display.print(ipAtual());
    display.setCursor(0, 24);
    if (conectado()) { display.print("Sinal: "); display.print(WiFi.RSSI()); display.print(" dBm"); }
    else if (apAtivo) { display.print("Rede: "); display.print(AP_SSID); }
    else display.print("Sem rede");
    display.setCursor(0, 35);
    if (horaOk()) {
      struct tm t; getLocalTime(&t, 0);
      char b[24]; strftime(b, sizeof(b), "Hora: %H:%M:%S", &t);
      display.print(b);
    } else display.print("Hora: nao acertada");
    display.setCursor(0, 46);
    display.print("Eventos: "); display.print(totalEventos);
    display.setCursor(0, 56);
    display.print("Flash: "); display.print(LittleFS.usedBytes() / 1024); display.print(" KB");
  } else if (tela == 1) {                            // ---- NÍVEL DE SOM ----
    display.setCursor(0, 13); display.print(calibrado ? "Nivel (calibrado)" : "Nivel (relativo)");
    display.setTextSize(3);
    display.setCursor(0, 24);
    display.print(dbAtual, 0);
    display.setTextSize(1);
    display.setCursor(80, 38); display.print("dB");
    display.setCursor(0, 50);
    display.print("Pico "); display.print(dbPico, 0);
    display.print(" Lim "); display.print(limiar, 0);
    int larg = (int)constrain((dbAtual - 30.0) / 70.0 * 128.0, 0, 128);   // barra de 30 a 100 dB
    display.fillRect(0, 59, larg, 5, SSD1306_WHITE);
    int xl = (int)constrain((limiar - 30.0) / 70.0 * 128.0, 0, 127);
    display.drawFastVLine(xl, 57, 7, SSD1306_WHITE);
  } else {                                           // ---- LOCAL ----
    display.setCursor(0, 13); display.print("Localizacao");
    display.setCursor(0, 28); display.print("Lat "); display.print(latFixa, 5);
    display.setCursor(0, 40); display.print("Lon "); display.print(lonFixa, 5);
  }
  if (alerta) {
    display.setTextSize(1);
    display.setCursor(86, 13); display.print("ALERTA");
  }
  display.display();
}

// ===================== ROTAS HTTP =====================
void enviarJson(const String& corpo) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", corpo);
}

String jsonBool(bool b) { return b ? "true" : "false"; }

String estadoAtuadorJson() {
  return String("{\"tela\":") + tela + ",\"limiar\":" + String(limiar, 1) +
         ",\"alerta\":" + jsonBool(millis() < alertaAte) +
         ",\"calibrado\":" + jsonBool(calibrado) +
         ",\"lat\":" + String(latFixa, 6) +
         ",\"lon\":" + String(lonFixa, 6) + "}";
}

void hRaiz() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", PAGINA_HTML);
}

void hLocal() {                                       // página "Definir localização" (mapa clicável)
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html; charset=utf-8", PAGINA_LOCAL);
}

void hStatus() {
  String s = String("{\"conectado\":") + jsonBool(conectado()) +
             ",\"ap\":" + jsonBool(apAtivo) +
             ",\"ip\":\"" + ipAtual() + "\"" +
             ",\"rssi\":" + (conectado() ? WiFi.RSSI() : 0) +
             ",\"uptime_s\":" + (millis() / 1000) +
             ",\"hora_ok\":" + jsonBool(horaOk()) +
             ",\"epoch\":" + (unsigned long)agora() +
             ",\"tela\":" + tela + ",\"limiar\":" + String(limiar, 1) +
             ",\"alerta\":" + jsonBool(millis() < alertaAte) +
             ",\"calibrado\":" + jsonBool(calibrado) +
             ",\"lat\":" + String(latFixa, 6) + ",\"lon\":" + String(lonFixa, 6) +
             ",\"eventos\":" + totalEventos +
             ",\"flash_usada\":" + LittleFS.usedBytes() + ",\"flash_total\":" + LittleFS.totalBytes() +
             ",\"heap\":" + ESP.getFreeHeap() + "}";
  enviarJson(s);
}

void hSensor() {
  String s = String("{\"db\":") + String(dbAtual, 1) + ",\"leq\":" + String(dbLeq, 1) +
             ",\"pico\":" + String(dbPico, 1) + ",\"limiar\":" + String(limiar, 1) +
             ",\"alerta\":" + jsonBool(millis() < alertaAte) +
             ",\"calibrado\":" + jsonBool(calibrado) +
             ",\"epoch\":" + (unsigned long)agora() + "}";
  enviarJson(s);
}

// Comandos para o atuador (OLED) e ajustes. Todos os parâmetros são opcionais.
void hAtuador() {
  if (server.hasArg("tela")) {
    String t = server.arg("tela");
    if (t == "prox") tela = (tela + 1) % 3;
    else { int v = t.toInt(); if (v >= 0 && v <= 2) tela = v; }
  }
  if (server.hasArg("limiar")) {
    float v = server.arg("limiar").toFloat();
    if (v >= 20 && v <= 120) { limiar = v; prefs.putFloat("limiar", limiar); }
  }
  if (server.hasArg("zerar")) dbPico = 0;
  if (server.hasArg("calibrar")) {                    // calibração de 1 ponto
    float ref = server.arg("calibrar").toFloat();     // dB lido no aparelho de referência
    if (ref >= 30 && ref <= 130) {
      calOffset += ref - dbLeq;
      energiaLeq = pow(10.0, ref / 10.0);
      calibrado = true;
      prefs.putFloat("off", calOffset); prefs.putBool("cal", true);
    }
  }
  if (server.hasArg("lat") && server.hasArg("lon")) {
    double la = server.arg("lat").toDouble(), lo = server.arg("lon").toDouble();
    if (la >= -90 && la <= 90 && lo >= -180 && lo <= 180) {
      latFixa = la; lonFixa = lo;
      prefs.putDouble("lat", la); prefs.putDouble("lon", lo);
    }
  }
  if (server.hasArg("limpar")) {
    LittleFS.remove(ARQ_HIST); LittleFS.remove(ARQ_HIST_OLD);
    LittleFS.remove(ARQ_EVT);  LittleFS.remove(ARQ_EVT_OLD);
    totalEventos = 0;
  }
  desenharOLED(false);                                // reflete o comando na hora
  enviarJson(estadoAtuadorJson());
}

void hHistorico() { enviarJson(ultimasLinhasJson(ARQ_HIST, 120)); }
void hEventos()   { enviarJson(ultimasLinhasJson(ARQ_EVT, 50)); }

// Envia o CSV inteiro (arquivo antigo + atual) em pedaços, sem carregar tudo na RAM.
void enviarArquivo(const char* arq, bool pularCabecalho) {
  File f = LittleFS.open(arq, "r");
  if (!f) return;
  if (pularCabecalho) f.readStringUntil('\n');
  uint8_t buf[512];
  while (f.available()) {
    size_t n = f.read(buf, sizeof(buf));
    server.sendContent((const char*)buf, n);
  }
  f.close();
}

void hHistoricoCsv() {
  server.sendHeader("Content-Disposition", "attachment; filename=historico_ruido.csv");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "text/csv", "");
  server.sendContent(String(CAB_HIST) + "\n");
  if (LittleFS.exists(ARQ_HIST_OLD)) enviarArquivo(ARQ_HIST_OLD, true);
  if (LittleFS.exists(ARQ_HIST)) enviarArquivo(ARQ_HIST, true);
  server.sendContent("");
}

void hHora() {
  if (server.hasArg("t") && !horaOk()) {
    struct timeval tv = { (time_t)server.arg("t").toInt(), 0 };
    settimeofday(&tv, nullptr);
    setenv("TZ", "<-03>3", 1); tzset();               // fuso de Brasília
  }
  enviarJson(String("{\"hora_ok\":") + jsonBool(horaOk()) + "}");
}

void hNaoEncontrado() { server.send(404, "application/json", "{\"erro\":\"rota inexistente\"}"); }

// ===================== SETUP / LOOP =====================
void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n== Mapa de Ruido - servidor ESP32 ==");

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);                              // I2C rápido: o OLED atualiza sem atrapalhar a medição
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) Serial.println("OLED nao encontrado (0x3C)");

  analogReadResolution(12);
  analogSetPinAttenuation(PIN_MIC, ADC_11db);

  if (!LittleFS.begin(true)) Serial.println("Falha ao montar LittleFS");   // true = formata se preciso

  LittleFS.remove("/hist.csv"); LittleFS.remove("/hist_old.csv");            // arquivos de versões anteriores
  LittleFS.remove("/eventos.csv"); LittleFS.remove("/eventos_old.csv");

  prefs.begin("mapa", false);
  limiar    = prefs.getFloat("limiar", limiar);
  calOffset = prefs.getFloat("off", calOffset);
  calibrado = prefs.getBool("cal", false);
  latFixa   = prefs.getDouble("lat", latFixa);
  lonFixa   = prefs.getDouble("lon", lonFixa);
  setenv("TZ", "<-03>3", 1); tzset();

  iniciarWifi();
  if (MDNS.begin("mapa-ruido")) Serial.println("Tambem em http://mapa-ruido.local");

  server.on("/", HTTP_GET, hRaiz);
  server.on("/local", HTTP_GET, hLocal);
  server.on("/status", HTTP_GET, hStatus);
  server.on("/sensor", HTTP_GET, hSensor);
  server.on("/atuador", HTTP_GET, hAtuador);
  server.on("/historico", HTTP_GET, hHistorico);
  server.on("/historico.csv", HTTP_GET, hHistoricoCsv);
  server.on("/eventos", HTTP_GET, hEventos);
  server.on("/hora", HTTP_GET, hHora);
  server.onNotFound(hNaoEncontrado);
  server.begin();

  Serial.print("Abra no navegador: http://"); Serial.println(ipAtual());
}

void loop() {
  static unsigned long tMedida = 0, tHist = 0, tOled = 0;

  server.handleClient();                                    // atende as requisições HTTP

  unsigned long t = millis();
  if (t - tMedida >= PERIODO_MEDIDA_MS) { tMedida = t; medirSom(); }
  if (t - tHist >= PERIODO_HIST_MS)      { tHist = t;   gravarHistorico(); }
  if (t - tOled >= PERIODO_OLED_MS)      { tOled = t;   desenharOLED(false); }
  verificarWifi();
}
