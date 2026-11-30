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
