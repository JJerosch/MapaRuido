// ARQUIVO GERADO por tools/gerar_pagina.py - não edite à mão.
#pragma once
#include <pgmspace.h>

const char PAGINA_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Mapa de Ruído - Curitiba</title>
<style>
  :root { --verde:#2e9e44; --amarelo:#e0a800; --laranja:#e07b00; --vermelho:#d62828; --azul:#123a40; }
  * { box-sizing: border-box; }
  body { margin:0; font-family: Arial, Helvetica, sans-serif; background:#eef3f2; color:#1e2428; }
  header { background:var(--azul); color:#fff; padding:10px 14px; display:flex; flex-wrap:wrap; gap:10px; align-items:center; justify-content:space-between; }
  header h1 { font-size:18px; margin:0; }
  .pill { padding:4px 10px; border-radius:12px; font-size:13px; font-weight:bold; background:#5c6b73; }
  .pill.ok { background:var(--verde); } .pill.ruim { background:var(--vermelho); }
  main { padding:12px; display:grid; gap:12px; grid-template-columns:1fr; max-width:1100px; margin:auto; }
  @media (min-width:900px){ main { grid-template-columns:1fr 1fr; } .largo { grid-column:1 / -1; } }
  .card { background:#fff; border-radius:10px; padding:12px; box-shadow:0 1px 3px rgba(0,0,0,.12); }
  .card h2 { margin:0 0 8px; font-size:15px; color:var(--azul); }
  .db { font-size:56px; font-weight:bold; line-height:1; }
  .db small { font-size:20px; font-weight:normal; color:#5c6b73; }
  .grade { display:grid; grid-template-columns:repeat(3,1fr); gap:8px; margin-top:8px; font-size:13px; }
  .grade div b { display:block; font-size:18px; }
  #mapa { height:320px; border-radius:8px; background:#dfe7e5; display:flex; align-items:center; justify-content:center; text-align:center; padding:10px; color:#5c6b73; }
  canvas { width:100%; height:140px; display:block; }
  button { padding:8px 12px; border:0; border-radius:6px; background:var(--azul); color:#fff; font-size:14px; cursor:pointer; margin:2px 4px 2px 0; }
  button.sec { background:#5c6b73; } button.sel { outline:3px solid var(--amarelo); }
  input[type=number], input[type=text] { padding:7px; border:1px solid #b8c4c2; border-radius:6px; width:90px; font-size:14px; }
  label { font-size:13px; display:block; margin-top:8px; }
  table { width:100%; border-collapse:collapse; font-size:13px; }
  th, td { text-align:left; padding:4px 6px; border-bottom:1px solid #e1e8e6; }
  .aviso { font-size:12px; color:#5c6b73; margin-top:6px; }
  .faixa { display:none; padding:8px 14px; font-size:14px; color:#fff; }
  .faixa.ruim { display:block; background:var(--vermelho); }
  .faixa.ok { display:block; background:var(--verde); }
  .tok { color:var(--verde); font-weight:bold; } .truim { color:var(--vermelho); font-weight:bold; }
  code { font-size:12px; word-break:break-all; }
  .alerta { background:var(--vermelho); color:#fff; padding:6px 10px; border-radius:6px; font-weight:bold; display:none; margin-bottom:8px; }
</style>
</head>
<body>
<header>
  <h1>Mapa de Ruído de Curitiba</h1>
  <div>
    <span id="pillEsp" class="pill">ESP32: aguardando</span>
    <span id="pillWifi" class="pill">Wi-Fi: -</span>
  </div>
</header>
<div id="faixaConexao" class="faixa"></div>
<main>
  <section class="card">
    <h2>Nível de som</h2>
    <div id="alerta" class="alerta">ALERTA: som acima do limiar</div>
    <div class="db"><span id="db">--</span> <small>dB</small></div>
    <div class="grade">
      <div>Leq (1 s)<b id="leq">--</b></div>
      <div>Pico<b id="pico">--</b></div>
      <div>Limiar<b id="limiarTxt">--</b></div>
    </div>
    <div class="aviso" id="avisoCal">Valores relativos (sem calibração).</div>
    <canvas id="grafico" width="600" height="140"></canvas>
  </section>

  <section class="card">
    <h2>Estado do sistema</h2>
    <table>
      <tr><td>Wi-Fi do ESP32</td><td id="sWifi">-</td></tr>
      <tr><td>Endereço (IP)</td><td id="sIp">-</td></tr>
      <tr><td>Sinal</td><td id="sRssi">-</td></tr>
      <tr><td>Localização</td><td id="sLoc">-</td></tr>
      <tr><td>Hora do ESP32</td><td id="sHora">-</td></tr>
      <tr><td>Atuador (tela do OLED)</td><td id="sTela">-</td></tr>
      <tr><td>Flash usada</td><td id="sFlash">-</td></tr>
      <tr><td>Eventos gravados</td><td id="sEventos">-</td></tr>
      <tr><td>Quedas do Wi-Fi</td><td id="sQuedas">-</td></tr>
      <tr><td>Requisições atendidas</td><td id="sReq">-</td></tr>
    </table>
  </section>

  <section class="card">
    <h2>Comandos para o atuador (OLED)</h2>
    <div>
      <button id="t0" onclick="cmd('tela=0')">Tela: status</button>
      <button id="t1" onclick="cmd('tela=1')">Tela: nível</button>
      <button id="t2" onclick="cmd('tela=2')">Tela: local</button>
      <button class="sec" onclick="cmd('tela=prox')">Próxima</button>
    </div>
    <label>Limiar de alerta (dB):
      <input type="number" id="inLimiar" min="20" max="120" step="1" value="75">
      <button onclick="cmd('limiar='+$('inLimiar').value)">Aplicar</button>
    </label>
    <div style="margin-top:8px">
      <button class="sec" onclick="cmd('zerar=1')">Zerar pico</button>
    </div>
    <label>Calibrar (dB lido no aparelho de referência agora):
      <input type="number" id="inCal" min="30" max="130" step="1" value="60">
      <button onclick="cmd('calibrar='+$('inCal').value)">Calibrar</button>
    </label>
    <label>Localização do sensor:<br>
      <input type="text" id="inLat" placeholder="latitude" style="width:120px">
      <input type="text" id="inLon" placeholder="longitude" style="width:120px">
      <button onclick="cmd('lat='+$('inLat').value+'&lon='+$('inLon').value)">Salvar</button>
      <button class="sec" type="button" onclick="location.href='local'">Escolher no mapa</button>
    </label>
    <div class="aviso">Cada botão envia um comando HTTP ao ESP32 e o OLED reage na hora.</div>
  </section>

  <section class="card">
    <h2>Eventos de som alto</h2>
    <table>
      <thead><tr><th>Quando</th><th>dB</th><th>Local</th></tr></thead>
      <tbody id="listaEventos"><tr><td colspan="3">Nenhum evento ainda.</td></tr></tbody>
    </table>
    <div style="margin-top:8px">
      <a href="/historico.csv"><button class="sec">Baixar histórico (CSV)</button></a>
      <button class="sec" onclick="limpar()">Limpar dados</button>
    </div>
  </section>

  <section class="card">
    <h2>Conexão</h2>
    <div id="resumoConexao" class="aviso" style="margin:0 0 8px">-</div>
    <b style="font-size:13px">Registro do ESP32 (gravado na flash)</b>
    <table>
      <thead><tr><th>Quando</th><th>O que aconteceu</th><th>Detalhe</th></tr></thead>
      <tbody id="listaConexao"><tr><td colspan="3">Carregando...</td></tr></tbody>
    </table>
    <b style="font-size:13px;display:block;margin-top:10px">Visto por este aparelho</b>
    <table><tbody id="listaLocal"></tbody></table>
    <div style="margin-top:8px">
      <a href="/conexao.csv"><button class="sec">Baixar registro (CSV)</button></a>
      <button class="sec" onclick="limparLogs()">Limpar logs</button>
    </div>
    <div class="aviso">O ESP32 não consegue avisar a página enquanto está sem rede: quando a conexão volta, a queda aparece aqui com o motivo e o tempo fora.</div>
  </section>

  <section class="card">
    <h2>Log de requisições</h2>
    <div id="resumoLog" class="aviso" style="margin:0 0 6px">-</div>
    <label style="margin:0 0 6px"><input type="checkbox" id="verAuto" onchange="atualizarLog()"> Mostrar também as consultas automáticas da página (/sensor, /status...)</label>
    <table>
      <thead><tr><th>Hora</th><th>Cliente</th><th>Requisição</th><th>Código</th><th>Tempo</th></tr></thead>
      <tbody id="listaLog"><tr><td colspan="5">Carregando...</td></tr></tbody>
    </table>
    <div style="margin-top:8px">
      <a href="/log.csv"><button class="sec">Baixar log (CSV)</button></a>
    </div>
    <div class="aviso">As últimas 60 requisições ficam na memória do ESP32 e são apagadas ao reiniciar.</div>
  </section>

  <section class="card largo">
    <h2>Mapa</h2>
    <div id="mapa">Carregando mapa...</div>
    <div class="aviso">Pontos do histórico: quanto mais antigo, mais transparente. Verde = baixo, vermelho = alto. O fundo do mapa precisa de internet no celular.</div>
  </section>
</main>

<script>
// Cliente do Mapa de Ruído: roda no NAVEGADOR e conversa com o ESP32 por HTTP.
// Todas as chamadas são para o mesmo endereço que serviu esta página (o próprio ESP32).

const $ = id => document.getElementById(id);
let ultimoOk = 0;             // instante da última resposta do ESP32
const inicioPagina = Date.now();
const LIMITE_SEM_RESPOSTA = 4000;   // sem resposta por mais que isso = conexão perdida
let serie = [];               // últimos valores de dB para o gráfico
const MAX_SERIE = 120;
let limiarAtual = 75;
let mapa = null, camada = null;

// ---------- comunicação ----------
// Toda chamada tem tempo limite: se o ESP32 sumir, a página percebe em segundos em vez de ficar esperando.
async function api(caminho, limiteMs = 3000) {
  const ctl = new AbortController();
  const t = setTimeout(() => ctl.abort(), limiteMs);
  try {
    const r = await fetch(caminho, { cache: 'no-store', signal: ctl.signal });
    if (!r.ok) throw new Error('HTTP ' + r.status);
    return await r.json();
  } finally { clearTimeout(t); }
}

// Envia um comando ao atuador e mostra a resposta
async function cmd(parametros) {
  try {
    const e = await api('/atuador?' + parametros);
    mostrarAtuador(e);
  } catch (err) {
    alert('Falha ao enviar o comando: ' + err.message);
  }
}

async function limpar() {
  if (!confirm('Apagar histórico e eventos gravados na flash do ESP32?')) return;
  await cmd('limpar=1');
  atualizarEventos(); atualizarMapa();
}

// ---------- utilidades ----------
function corDb(db) {
  if (db < 50) return '#2e9e44';
  if (db < 65) return '#e0a800';
  if (db < 80) return '#e07b00';
  return '#d62828';
}

// Registros gravados antes de o relógio ser acertado têm epoch 0: mostra o tempo desde que o ESP32 ligou.
function textoQuando(epoch, uptime) {
  if (epoch > 0) return new Date(epoch * 1000).toLocaleTimeString('pt-BR');
  return '+' + uptime + ' s após ligar';
}

function hora(ms) { return new Date(ms).toLocaleTimeString('pt-BR'); }

function duracao(s) {
  s = Math.round(s);
  if (s < 60) return s + ' s';
  if (s < 3600) return Math.floor(s / 60) + ' min ' + (s % 60) + ' s';
  return Math.floor(s / 3600) + ' h ' + Math.floor((s % 3600) / 60) + ' min';
}

function esc(t) {
  return String(t).replace(/[&<>"']/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' }[c]));
}

function definirPilula(id, texto, ok) {
  const el = $(id);
  el.textContent = texto;
  el.className = 'pill ' + (ok ? 'ok' : 'ruim');
}

// ---------- leitura do sensor (1 vez por segundo) ----------
let lendoSensor = false;
async function atualizarSensor() {
  if (lendoSensor) return;            // não empilha pedidos se o ESP32 estiver lento
  lendoSensor = true;
  try {
    const s = await api('/sensor', 2000);
    ultimoOk = Date.now();
    $('db').textContent = s.db.toFixed(0);
    $('leq').textContent = s.leq.toFixed(1);
    $('pico').textContent = s.pico.toFixed(1);
    $('limiarTxt').textContent = s.limiar.toFixed(0);
    limiarAtual = s.limiar;
    $('alerta').style.display = s.alerta ? 'block' : 'none';
    $('avisoCal').textContent = s.calibrado
      ? 'Calibrado por 1 ponto com aparelho de referência (estimativa).'
      : 'Valores relativos (sem calibração).';
    serie.push(s.db);
    if (serie.length > MAX_SERIE) serie.shift();
    desenharGrafico();
  } catch (e) { /* verificarContato() trata a falha */ }
  lendoSensor = false;
}

// ---------- detecção de queda (a cada 1 s) ----------
// Se o ESP32 parar de responder por mais de 4 s, a página avisa e anota a queda;
// quando ele volta, anota quanto tempo ficou fora e busca o registro de conexão do ESP32.
let contatoOk = null, perdeuEm = 0, faixaVoltouAte = 0;

function verificarContato() {
  const ref = ultimoOk || inicioPagina;
  const vivo = Date.now() - ref < LIMITE_SEM_RESPOSTA;
  const faixa = $('faixaConexao');

  if (!vivo && contatoOk !== false) {                     // acabou de cair
    contatoOk = false;
    perdeuEm = ref;
    anotarLocal('caiu', ultimoOk ? 'Parou de responder (última resposta às ' + hora(ultimoOk) + ')'
                                 : 'Não respondeu desde que a página abriu');
  } else if (vivo && ultimoOk && contatoOk === false) {    // acabou de voltar
    contatoOk = true;
    const fora = (ultimoOk - perdeuEm) / 1000;
    anotarLocal('voltou', 'Voltou a responder após ' + duracao(fora));
    faixaVoltouAte = Date.now() + 8000;
    faixa.className = 'faixa ok';
    faixa.textContent = 'Conexão com o ESP32 voltou após ' + duracao(fora) + '.';
    atualizarStatus(); atualizarConexao(); atualizarLog();
  } else if (vivo && ultimoOk && contatoOk === null) {
    contatoOk = true;
  }

  if (contatoOk === false) {
    faixa.className = 'faixa ruim';
    faixa.innerHTML = '<b>Sem resposta do ESP32 há ' + duracao((Date.now() - perdeuEm) / 1000) +
      '</b> (desde ' + hora(perdeuEm) + '). Os valores na tela estão parados. ' +
      'Se o hotspot caiu, conecte este aparelho na rede <b>MapaRuido</b> e abra <b>192.168.4.1</b>.';
  } else if (Date.now() > faixaVoltouAte) {
    faixa.className = 'faixa';
  }
  definirPilula('pillEsp', vivo ? 'ESP32: conectado' : 'ESP32: sem resposta', vivo);
}

// Registro de conexão visto por ESTE navegador (fica guardado no aparelho, mesmo se recarregar a página).
let registroLocal = [];
try { registroLocal = JSON.parse(localStorage.getItem('mapaRuidoConexao') || '[]'); } catch (e) {}

function anotarLocal(tipo, texto) {
  registroLocal.push({ t: Date.now(), tipo, texto });
  if (registroLocal.length > 30) registroLocal.shift();
  try { localStorage.setItem('mapaRuidoConexao', JSON.stringify(registroLocal)); } catch (e) {}
  mostrarRegistroLocal();
}

function mostrarRegistroLocal() {
  const el = $('listaLocal');
  if (registroLocal.length === 0) { el.innerHTML = '<tr><td colspan="2">Nenhuma queda vista por este aparelho.</td></tr>'; return; }
  el.innerHTML = registroLocal.slice(-8).reverse().map(r =>
    '<tr><td>' + new Date(r.t).toLocaleString('pt-BR') + '</td><td class="' + (r.tipo === 'voltou' ? 'tok' : 'truim') + '">' +
    esc(r.texto) + '</td></tr>').join('');
}

window.addEventListener('offline', () => anotarLocal('caiu', 'Este aparelho ficou sem rede'));
window.addEventListener('online', () => anotarLocal('voltou', 'Este aparelho voltou a ter rede'));

function desenharGrafico() {
  const c = $('grafico'), g = c.getContext('2d');
  const w = c.width, h = c.height;
  g.clearRect(0, 0, w, h);
  const min = 20, max = 110;
  const y = v => h - ((Math.min(max, Math.max(min, v)) - min) / (max - min)) * h;
  // linha do limiar
  g.strokeStyle = '#d62828'; g.setLineDash([6, 4]); g.beginPath();
  g.moveTo(0, y(limiarAtual)); g.lineTo(w, y(limiarAtual)); g.stroke(); g.setLineDash([]);
  // série
  g.strokeStyle = '#123a40'; g.lineWidth = 2; g.beginPath();
  serie.forEach((v, i) => {
    const x = (i / (MAX_SERIE - 1)) * w;
    if (i === 0) g.moveTo(x, y(v)); else g.lineTo(x, y(v));
  });
  g.stroke(); g.lineWidth = 1;
  g.fillStyle = '#5c6b73'; g.font = '11px Arial';
  g.fillText('110 dB', 2, 11); g.fillText('20 dB', 2, h - 3);
}

// ---------- estado do sistema (a cada 5 s) ----------
function mostrarAtuador(e) {
  const nomes = ['status', 'nível', 'local'];
  $('sTela').textContent = (e.tela + 1) + '/3 - ' + nomes[e.tela] + (e.alerta ? ' (ALERTA)' : '');
  [0, 1, 2].forEach(i => $('t' + i).classList.toggle('sel', i === e.tela));
}

async function atualizarStatus() {
  try {
    const s = await api('/status');
    definirPilula('pillWifi', s.conectado ? 'Wi-Fi: conectado' : (s.ap ? 'Wi-Fi: rede própria' : 'Wi-Fi: desconectado'), s.conectado || s.ap);
    $('sWifi').textContent = s.conectado ? 'Conectado ao hotspot' : (s.ap ? 'Desconectado (rede própria ativa)' : 'Desconectado');
    $('sIp').textContent = s.ip;
    $('sRssi').textContent = s.conectado ? s.rssi + ' dBm' : '-';
    $('sLoc').textContent = s.lat.toFixed(5) + ', ' + s.lon.toFixed(5);
    $('sHora').textContent = s.hora_ok ? new Date(s.epoch * 1000).toLocaleString('pt-BR') : 'não acertada';
    $('sFlash').textContent = (s.flash_usada / 1024).toFixed(0) + ' de ' + (s.flash_total / 1024).toFixed(0) + ' KB';
    $('sEventos').textContent = s.eventos;
    $('sQuedas').textContent = s.quedas === 0 ? 'nenhuma' :
      s.quedas + ' (' + duracao(s.fora_total_s) + ' fora; última: ' + s.motivo + ')';
    $('sReq').textContent = s.requisicoes + (s.req_erros ? ' (' + s.req_erros + ' com erro)' : '');
    mostrarAtuador(s);
    // Sem NTP (hotspot sem internet) o navegador acerta o relógio do ESP32
    if (!s.hora_ok) api('/hora?t=' + Math.floor(Date.now() / 1000)).catch(() => {});
  } catch (e) {
    definirPilula('pillWifi', 'Wi-Fi: -', false);
  }
}

// ---------- eventos (a cada 5 s) ----------
function dividir(linha) { return linha.split(','); }

async function atualizarEventos() {
  try {
    const r = await api('/eventos');
    const corpo = $('listaEventos');
    if (r.linhas.length === 0) { corpo.innerHTML = '<tr><td colspan="3">Nenhum evento ainda.</td></tr>'; return; }
    // campos: epoch,uptime_s,lat,lon,db
    corpo.innerHTML = r.linhas.slice(-10).reverse().map(l => {
      const c = dividir(l);
      return '<tr><td>' + textoQuando(+c[0], c[1]) + '</td><td><b style="color:' + corDb(+c[4]) + '">' +
             (+c[4]).toFixed(0) + '</b></td><td>' + (+c[2]).toFixed(4) + ', ' + (+c[3]).toFixed(4) + '</td></tr>';
    }).join('');
  } catch (e) {}
}

// ---------- registro de conexão do ESP32 (a cada 5 s) ----------
const NOMES_EVENTO = {
  boot: 'ESP32 ligou', conectou: 'Conectou ao hotspot', caiu: 'Wi-Fi caiu', voltou: 'Wi-Fi voltou',
  ap_ligado: 'Rede própria ligada', ap_entrou: 'Aparelho entrou na rede própria', ap_saiu: 'Aparelho saiu da rede própria'
};

async function atualizarConexao() {
  try {
    const r = await api('/conexao');
    $('resumoConexao').textContent = r.quedas === 0
      ? 'Nenhuma queda do Wi-Fi desde que o ESP32 ligou (há ' + duracao(r.uptime_s) + ').'
      : r.quedas + ' queda(s) do Wi-Fi desde que o ESP32 ligou, ' + duracao(r.fora_total_s) + ' fora no total.';
    const corpo = $('listaConexao');
    if (r.linhas.length === 0) { corpo.innerHTML = '<tr><td colspan="3">Sem registros.</td></tr>'; return; }
    // campos: epoch,uptime_s,evento,detalhe
    corpo.innerHTML = r.linhas.slice(-12).reverse().map(l => {
      const c = l.split(',');
      const ev = c[2], det = c.slice(3).join(',');
      const cls = ev === 'caiu' ? 'truim' : (ev === 'voltou' || ev === 'conectou' ? 'tok' : '');
      return '<tr><td>' + textoQuando(+c[0], c[1]) + '</td><td class="' + cls + '">' + esc(NOMES_EVENTO[ev] || ev) +
             '</td><td>' + esc(det) + '</td></tr>';
    }).join('');
  } catch (e) {}
}

async function limparLogs() {
  if (!confirm('Apagar o log de requisições e o registro de conexão (ESP32 e este aparelho)?')) return;
  registroLocal = [];
  try { localStorage.removeItem('mapaRuidoConexao'); } catch (e) {}
  mostrarRegistroLocal();
  await cmd('limparlog=1');
  atualizarConexao(); atualizarLog();
}

// ---------- log de requisições (a cada 5 s) ----------
const AUTOMATICAS = ['/sensor', '/status', '/eventos', '/historico', '/log', '/conexao', '/hora'];

async function atualizarLog() {
  try {
    const r = await api('/log');
    const todas = $('verAuto').checked;
    const itens = r.itens.filter(i => todas || !AUTOMATICAS.includes(i.rota.split('?')[0]));
    $('resumoLog').textContent = r.total + ' requisições atendidas desde que o ESP32 ligou' +
      (r.erros ? ', ' + r.erros + ' com erro.' : ', nenhuma com erro.');
    const corpo = $('listaLog');
    if (itens.length === 0) {
      corpo.innerHTML = '<tr><td colspan="5">Nenhuma requisição além das consultas automáticas da página. ' +
                        'Marque a opção acima para ver todas.</td></tr>';
      return;
    }
    corpo.innerHTML = itens.slice(-25).reverse().map(i =>
      '<tr><td>' + (i.epoch ? new Date(i.epoch * 1000).toLocaleTimeString('pt-BR') : '+' + i.up + ' s') + '</td>' +
      '<td>' + esc(i.ip) + '</td><td><code>' + esc(i.metodo + ' ' + i.rota) + '</code></td>' +
      '<td class="' + (i.codigo >= 400 ? 'truim' : 'tok') + '">' + i.codigo + '</td><td>' + i.ms + ' ms</td></tr>'
    ).join('');
  } catch (e) {}
}

// ---------- mapa (OpenStreetMap, a cada 10 s) ----------
function iniciarMapa() {
  if (typeof L === 'undefined') {
    $('mapa').textContent = 'Mapa indisponível: o celular está sem internet. Os dados continuam funcionando.';
    return;
  }
  $('mapa').textContent = '';
  mapa = L.map('mapa').setView([-25.4284, -49.2733], 13);   // centro de Curitiba
  L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', {
    maxZoom: 19, attribution: '&copy; OpenStreetMap'
  }).addTo(mapa);
  camada = L.layerGroup().addTo(mapa);
}

let primeiroCentro = true;
async function atualizarMapa() {
  if (!mapa) return;
  try {
    const r = await api('/historico', 6000);
    camada.clearLayers();
    // campos: epoch,uptime_s,lat,lon,leq_db,max_db
    const pts = r.linhas.map(dividir);
    const n = pts.length;
    pts.forEach((c, i) => {
      const lat = +c[2], lon = +c[3], leq = +c[4];
      const idade = (n - 1 - i) / Math.max(1, n - 1);          // 0 = mais novo, 1 = mais antigo
      L.circleMarker([lat, lon], {
        radius: 8, stroke: false, fillColor: corDb(leq), fillOpacity: 0.7 - 0.55 * idade
      }).bindTooltip(leq.toFixed(1) + ' dB (Leq 10 s)').addTo(camada);
    });
    if (n > 0 && primeiroCentro) {
      mapa.setView([+pts[n - 1][2], +pts[n - 1][3]], 16);
      primeiroCentro = false;
    }
  } catch (e) {}
}

// ---------- inicialização ----------
// O Leaflet vem da internet e é carregado SEM bloquear a página: os dados do ESP32 aparecem de qualquer jeito.
function carregarLeaflet() {
  $('mapa').textContent = 'Carregando mapa...';
  const css = document.createElement('link');
  css.rel = 'stylesheet'; css.href = 'https://unpkg.com/leaflet@1.9.4/dist/leaflet.css';
  document.head.appendChild(css);
  const js = document.createElement('script');
  js.src = 'https://unpkg.com/leaflet@1.9.4/dist/leaflet.js';
  js.onload = () => { iniciarMapa(); atualizarMapa(); };
  js.onerror = () => iniciarMapa();      // mostra a mensagem de mapa indisponível
  document.head.appendChild(js);
  setTimeout(() => { if (!mapa && typeof L === 'undefined') iniciarMapa(); }, 8000);
}
carregarLeaflet();
mostrarRegistroLocal();
atualizarStatus(); atualizarSensor(); atualizarEventos(); atualizarConexao(); atualizarLog();
setInterval(atualizarSensor, 1000);
setInterval(verificarContato, 1000);
setInterval(atualizarStatus, 5000);
setInterval(atualizarEventos, 5000);
setInterval(atualizarConexao, 5000);
setInterval(atualizarLog, 5000);
setInterval(atualizarMapa, 10000);

</script>
</body>
</html>
)rawliteral";

const char PAGINA_LOCAL[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Definir localização - Mapa de Ruído</title>
<style>
  * { box-sizing: border-box; }
  body { margin: 0; font-family: Arial, Helvetica, sans-serif; background: #eef2f1; color: #1E2428; }
  header { background: #123A40; color: #fff; padding: 12px 16px; display: flex; align-items: center; gap: 14px; flex-wrap: wrap; }
  header h1 { font-size: 18px; margin: 0; flex: 1; }
  header a { color: #fff; text-decoration: none; background: #2f6670; padding: 6px 12px; border-radius: 6px; font-size: 14px; }
  .info { padding: 10px 16px; font-size: 14px; background: #fff; border-bottom: 1px solid #d5dcdb; }
  #aviso { padding: 8px 16px; font-size: 14px; display: none; }
  #aviso.ok { display: block; background: #dff3e3; color: #1c5a2b; }
  #aviso.erro { display: block; background: #fbe0e0; color: #8a1c1c; }
  #mapa { height: calc(100vh - 150px); min-height: 360px; background: #dde5e3; display: flex; align-items: center; justify-content: center; color: #5C6B73; }
  #fundo { position: fixed; inset: 0; background: rgba(0,0,0,.45); display: none; align-items: center; justify-content: center; z-index: 2000; }
  #fundo.aberto { display: flex; }
  .caixa { background: #fff; border-radius: 10px; padding: 20px; width: min(92vw, 380px); box-shadow: 0 8px 30px rgba(0,0,0,.3); }
  .caixa h2 { margin: 0 0 8px; font-size: 18px; }
  .caixa p { margin: 6px 0; font-size: 14px; }
  .coord { font-family: monospace; background: #eef2f1; padding: 6px 8px; border-radius: 6px; display: inline-block; }
  .botoes { display: flex; gap: 10px; justify-content: flex-end; margin-top: 16px; }
  button { border: 0; border-radius: 6px; padding: 9px 16px; font-size: 14px; cursor: pointer; }
  #btnSim { background: #123A40; color: #fff; }
  #btnNao { background: #cfd8d6; color: #1E2428; }
  button:disabled { opacity: .6; cursor: default; }
</style>
</head>
<body>
<header>
  <h1>Definir localização</h1>
  <a href="/">&larr; Voltar ao painel</a>
</header>
<div class="info">
  Localização atual: <span id="atual">carregando...</span><br>
  Toque ou clique em qualquer ponto do mapa para escolher a nova localização.
</div>
<div id="aviso"></div>
<div id="mapa">Carregando mapa...</div>

<div id="fundo">
  <div class="caixa">
    <h2>Definir esta localização?</h2>
    <p>O ESP32 vai passar a registrar as medições neste ponto:</p>
    <p><span class="coord" id="novaCoord">-</span></p>
    <div class="botoes">
      <button id="btnNao" type="button">Cancelar</button>
      <button id="btnSim" type="button">Sim, definir</button>
    </div>
  </div>
</div>

<script>
// Esta página é servida pelo próprio ESP32 (rota /local) e usa o comando /atuador?lat=..&lon=..
const $ = id => document.getElementById(id);
let mapa = null, marcaAtual = null, marcaNova = null;
let escolhido = null;                         // {lat, lon} aguardando confirmação

function aviso(texto, tipo) { const a = $('aviso'); a.textContent = texto; a.className = tipo; }
function fmt(lat, lon) { return lat.toFixed(6) + ', ' + lon.toFixed(6); }

async function api(caminho) {
  const r = await fetch(caminho, { cache: 'no-store' });
  if (!r.ok) throw new Error('HTTP ' + r.status);
  return r.json();
}

function desenharAtual(e) {
  $('atual').textContent = fmt(e.lat, e.lon);
  if (!mapa) return;
  if (marcaAtual) marcaAtual.setLatLng([e.lat, e.lon]);
  else marcaAtual = L.circleMarker([e.lat, e.lon], { radius: 9, color: '#fff', weight: 2, fillColor: '#1d4ed8', fillOpacity: 1 })
                     .bindTooltip('Localização atual').addTo(mapa);
}

async function carregarAtual(centralizar) {
  try {
    const e = await api('/atuador');                 // sem parâmetros: só devolve o estado
    desenharAtual(e);
    if (centralizar && mapa) mapa.setView([e.lat, e.lon], 16);
    return e;
  } catch (x) {
    $('atual').textContent = 'ESP32 não respondeu';
    aviso('Não consegui falar com o ESP32. Confira a conexão.', 'erro');
  }
}

function aoClicar(ev) {
  escolhido = { lat: ev.latlng.lat, lon: ev.latlng.lng };
  if (marcaNova) marcaNova.setLatLng(ev.latlng);
  else marcaNova = L.circleMarker(ev.latlng, { radius: 9, color: '#fff', weight: 2, fillColor: '#D62828', fillOpacity: 1 }).addTo(mapa);
  $('novaCoord').textContent = fmt(escolhido.lat, escolhido.lon);
  $('fundo').classList.add('aberto');
}

function fecharAviso() { $('fundo').classList.remove('aberto'); }

async function confirmar() {
  if (!escolhido) return;
  $('btnSim').disabled = true;
  try {
    const e = await api('/atuador?lat=' + escolhido.lat.toFixed(6) + '&lon=' + escolhido.lon.toFixed(6));
    fecharAviso();
    desenharAtual(e);
    aviso('Localização definida: ' + fmt(e.lat, e.lon), 'ok');
    if (marcaNova) { mapa.removeLayer(marcaNova); marcaNova = null; }
  } catch (x) {
    fecharAviso();
    aviso('Falha ao enviar para o ESP32. Tente de novo.', 'erro');
  }
  $('btnSim').disabled = false;
}

function cancelar() {
  fecharAviso();
  escolhido = null;
  if (marcaNova) { mapa.removeLayer(marcaNova); marcaNova = null; }
}

function iniciarMapa() {
  if (typeof L === 'undefined') {
    $('mapa').textContent = 'Mapa indisponível: o celular está sem internet. Use os campos de localização no painel.';
    return;
  }
  $('mapa').textContent = '';
  mapa = L.map('mapa').setView([-25.4284, -49.2733], 13);
  L.tileLayer('https://tile.openstreetmap.org/{z}/{x}/{y}.png', { maxZoom: 19, attribution: '&copy; OpenStreetMap' }).addTo(mapa);
  mapa.on('click', aoClicar);
  carregarAtual(true);
}

// O Leaflet vem da internet e é carregado sem travar a página.
function carregarLeaflet() {
  const css = document.createElement('link');
  css.rel = 'stylesheet'; css.href = 'https://unpkg.com/leaflet@1.9.4/dist/leaflet.css';
  document.head.appendChild(css);
  const js = document.createElement('script');
  js.src = 'https://unpkg.com/leaflet@1.9.4/dist/leaflet.js';
  js.onload = iniciarMapa;
  js.onerror = iniciarMapa;
  document.head.appendChild(js);
  setTimeout(() => { if (!mapa && typeof L === 'undefined') iniciarMapa(); }, 8000);
}

$('btnSim').addEventListener('click', confirmar);
$('btnNao').addEventListener('click', cancelar);
carregarAtual(false);
carregarLeaflet();
</script>
</body>
</html>
)rawliteral";
