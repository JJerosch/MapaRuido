// Cliente do Mapa de Ruído: roda no NAVEGADOR e conversa com o ESP32 por HTTP.
// Todas as chamadas são para o mesmo endereço que serviu esta página (o próprio ESP32).

const $ = id => document.getElementById(id);
let ultimoOk = 0;             // instante da última resposta do ESP32
let serie = [];               // últimos valores de dB para o gráfico
const MAX_SERIE = 120;
let limiarAtual = 75;
let mapa = null, camada = null;

// ---------- comunicação ----------
async function api(caminho) {
  const r = await fetch(caminho, { cache: 'no-store' });
  if (!r.ok) throw new Error('HTTP ' + r.status);
  return r.json();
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

function textoQuando(epoch, uptime) {
  if (epoch > 0) return new Date(epoch * 1000).toLocaleTimeString('pt-BR');
  return 'há ' + uptime + ' s (uptime)';
}

function definirPilula(id, texto, ok) {
  const el = $(id);
  el.textContent = texto;
  el.className = 'pill ' + (ok ? 'ok' : 'ruim');
}

// ---------- leitura do sensor (1 vez por segundo) ----------
async function atualizarSensor() {
  try {
    const s = await api('/sensor');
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
  } catch (e) { /* a pílula de conexão trata a falha */ }
  // Indicador de conexão com o ESP32: respondeu nos últimos 4 s?
  const vivo = Date.now() - ultimoOk < 4000;
  definirPilula('pillEsp', vivo ? 'ESP32: conectado' : 'ESP32: sem resposta', vivo);
}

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
    const r = await api('/historico');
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
atualizarStatus(); atualizarSensor(); atualizarEventos();
setInterval(atualizarSensor, 1000);
setInterval(atualizarStatus, 5000);
setInterval(atualizarEventos, 5000);
setInterval(atualizarMapa, 10000);
