# Mapa de Ruído de Curitiba

Sistema ciberfísico que mede o nível de ruído do ambiente com um ESP32 e o disponibiliza por rede em um painel web com mapa. O ESP32 roda um **servidor HTTP** próprio, guarda o histórico na memória flash e responde a comandos enviados pelo navegador.

Trabalho Discente Efetivo (TDE) da disciplina **Conectividade em Sistemas Ciberfísicos** — Engenharia de Software, PUCPR.

## Problema resolvido

O ruído urbano afeta a saúde e a qualidade de vida, mas poucas pessoas têm dados sobre onde e quando ele é mais intenso. O projeto mede o som continuamente, registra os picos acima de um limite configurável e mostra as medições em um mapa de Curitiba, com cores que vão do verde (baixo) ao vermelho (alto).

## Integrantes

| Nome completo | RA | Responsabilidade principal |
|---|---|---|
| _preencher_ | _preencher_ | _preencher_ |
| _preencher_ | _preencher_ | _preencher_ |
| _preencher_ | _preencher_ | _preencher_ |
| _preencher_ | _preencher_ | _preencher_ |
| _preencher_ | _preencher_ | _preencher_ |

## Arquitetura da solução

![Arquitetura](docs/arquitetura.png)

- **Cliente:** navegador no celular ou no notebook. Mostra o nível de som, o estado do sistema, os eventos, o mapa e os comandos.
- **Rede:** Wi-Fi 2,4 GHz do hotspot do celular. Se o hotspot não for encontrado, o ESP32 abre a própria rede (`MapaRuido`) como reserva.
- **Servidor:** o ESP32 escuta na porta 80 e entrega as páginas e a API (JSON).
- **Sensor:** microfone MAX4466 (analógico).
- **Atuador:** display OLED SSD1306, que muda conforme os comandos recebidos pela rede.
- **Memória:** histórico e eventos em CSV na flash (LittleFS); ajustes em Preferences.
- **Internet:** só o navegador a usa, para baixar o mapa do OpenStreetMap. Os dados e os comandos trafegam apenas pela rede local.

## Hardware utilizado

| Componente | Função | Observação |
|---|---|---|
| ESP32 DevKit (30 pinos) | Microcontrolador e servidor | Placa "DOIT ESP32 DEVKIT V1" |
| Microfone MAX4466 | Sensor de som | Saída analógica |
| Display OLED SSD1306 0,96" (I2C) | Atuador | Endereço 0x3C |
| Protoboard e jumpers | Montagem | Tudo alimentado em 3,3 V |

### Pinagem

| Módulo | Pino do módulo | Pino do ESP32 |
|---|---|---|
| OLED | SDA | GPIO21 |
| OLED | SCK (SCL) | GPIO22 |
| OLED | VDD | 3V3 |
| OLED | GND | GND |
| MAX4466 | OUT | GPIO34 (ADC1) |
| MAX4466 | VCC | 3V3 |
| MAX4466 | GND | GND |

Diagrama de montagem (protoboard e ESP32, vista de cima e de baixo):

![Esquemático](docs/esquematico.png)

## Como funciona a medição

1. O MAX4466 entrega uma tensão que oscila com o som, centrada em cerca de metade da alimentação.
2. A cada 50 ms o ESP32 lê 256 amostras no GPIO34 (ADC de 12 bits).
3. O firmware tira a média (nível DC) e calcula o **RMS** do que sobra.
4. O nível é `dB = 20·log10(RMS) + offset`. Sem calibração o valor é **relativo**.
5. O **Leq** (nível equivalente de cerca de 1 s) é uma média exponencial da energia, não dos dB.
6. Quando o nível passa do limiar, o OLED é invertido, aparece "ALERTA" e um **evento** é gravado na flash (no máximo um a cada 3 s).
7. A cada 10 s uma linha do histórico (Leq e máximo do período) vai para a flash.

### Calibração

A calibração é de 1 ponto. Com um aplicativo de medição de referência no celular (por exemplo o NIOSH SLM, em dB(A) e resposta Slow), encoste os dois microfones, escolha um som constante, anote o valor do aplicativo e digite-o no campo **Calibrar** do painel. O firmware ajusta o offset e o salva. O resultado é uma **estimativa** de dB(A), válida perto do nível usado na calibração.

## API (HTTP)

Base: `http://IP-DO-ESP32` (o IP aparece no OLED e no Monitor Serial). Também funciona `http://mapa-ruido.local` em sistemas que suportam mDNS. Todas as respostas de dados são JSON.

| Método e rota | Descrição | Exemplo de resposta |
|---|---|---|
| `GET /` | Página do painel (cliente) | HTML |
| `GET /local` | Página "Definir localização" (mapa clicável) | HTML |
| `GET /sensor` | Leitura atual do microfone | `{"db":52.3,"leq":50.8,"pico":71.2,"limiar":75.0,"alerta":false,"calibrado":true,"epoch":1764470000}` |
| `GET /status` | Estado do sistema | `{"conectado":true,"ap":false,"ip":"172.20.10.5","rssi":-44,"uptime_s":320,"hora_ok":true,"epoch":1764470000,"tela":0,"limiar":75.0,"alerta":false,"calibrado":true,"lat":-25.451569,"lon":-49.252747,"eventos":3,"quedas":1,"fora_s":0,"fora_total_s":31,"motivo":"sinal perdido","requisicoes":812,"req_erros":1,"flash_usada":12288,"flash_total":1507328,"heap":210000}` |
| `GET /atuador` | Estado atual do atuador, sem alterar nada | `{"tela":0,"limiar":75.0,"alerta":false,"calibrado":true,"lat":-25.451569,"lon":-49.252747}` |
| `GET /atuador?tela=N` | Muda a tela do OLED: `0` status, `1` nível, `2` local, `prox` próxima | idem |
| `GET /atuador?limiar=N` | Limiar de alerta em dB (20 a 120) | idem |
| `GET /atuador?zerar=1` | Zera o pico | idem |
| `GET /atuador?calibrar=N` | Calibra com o valor de referência em dB (30 a 130) | idem |
| `GET /atuador?lat=X&lon=Y` | Define a localização do sensor | idem |
| `GET /atuador?limpar=1` | Apaga o histórico e os eventos da flash | idem |
| `GET /atuador?limparlog=1` | Zera o log de requisições e o registro de conexão | idem |
| `GET /historico` | Últimas linhas do histórico: `epoch,uptime_s,lat,lon,leq_db,max_db` | `{"linhas":["1764470010,330,-25.451569,-49.252747,51.2,60.4"]}` |
| `GET /eventos` | Últimos eventos de som alto: `epoch,uptime_s,lat,lon,db` | `{"linhas":["1764470022,342,-25.451569,-49.252747,78.1"]}` |
| `GET /historico.csv` | Histórico completo para download (CSV) | CSV |
| `GET /hora?t=EPOCH` | Acerta o relógio (usado pela página quando não há NTP) | `{"hora_ok":true}` |
| `GET /log?n=N` | Últimas requisições atendidas (até 60, na RAM) | `{"total":812,"erros":1,"uptime_s":600,"itens":[{"epoch":1764470020,"up":590,"ip":"172.20.10.2","metodo":"GET","rota":"/atuador?tela=1","codigo":200,"ms":14}]}` |
| `GET /log.csv` | O mesmo log em CSV: `epoch,uptime_s,cliente,metodo,rota,codigo,ms` | CSV |
| `GET /conexao` | Quedas e retornos do Wi-Fi: `epoch,uptime_s,evento,detalhe` | `{"conectado":true,"ap":false,"quedas":1,"fora_s":0,"fora_total_s":31,"uptime_s":600,"linhas":["1764470000,300,caiu,motivo 200: sinal perdido","1764470031,331,voltou,IP 172.20.10.5 sinal -48 dBm apos 31 s fora"]}` |
| `GET /conexao.csv` | Registro de conexão completo (CSV) | CSV |

Rotas inexistentes respondem `404` com `{"erro":"rota inexistente"}`. Parâmetros fora da faixa são ignorados.

### Testando com cURL

```bash
./tools/testar_api.sh 172.20.10.5
# ou, rota a rota:
curl http://172.20.10.5/sensor
curl "http://172.20.10.5/atuador?tela=1"
curl "http://172.20.10.5/atuador?limiar=70"
```

## Instalação e execução

### 1. Preparar o Arduino IDE

1. Instale o suporte ao ESP32 (pacote **esp32** da Espressif, no Gerenciador de Placas).
2. No Gerenciador de Bibliotecas instale **Adafruit SSD1306** e **Adafruit GFX Library** (aceite as dependências).
3. Selecione a placa **DOIT ESP32 DEVKIT V1**.

### 2. Configurar a rede

Abra `src/esp32/esp32_server/esp32_server.ino` e troque, no topo:

```cpp
const char* WIFI_SSID = "SEU_HOTSPOT";   // nome do hotspot do celular
const char* WIFI_PASS = "SUA_SENHA";     // senha do hotspot
```

- O ESP32 só usa **Wi-Fi de 2,4 GHz**. No iPhone, ative **Maximizar Compatibilidade** em Acesso Pessoal.
- Não publique sua senha: use o arquivo só localmente.

### 3. Gravar e usar

1. Ligue o hotspot do celular e grave o sketch no ESP32.
2. Abra o Monitor Serial (115200). O IP aparece nele e no OLED.
3. No celular ou no notebook, conectado ao mesmo hotspot, abra `http://IP-DO-ESP32`.
4. Se o hotspot não for encontrado, conecte-se à rede `MapaRuido` (senha `mapa12345`) e abra `http://192.168.4.1`. Sem internet o mapa não carrega, mas os dados e os comandos funcionam.

### Alterando a página

As páginas do cliente (`src/client`) ficam embutidas no firmware. Depois de editar `index.html`, `app.js` ou `localizacao.html`, regenere o `pagina.h` e grave de novo:

```bash
python3 tools/gerar_pagina.py
```

## Estrutura do repositório

```
.
├── docs/
│   ├── arquitetura.png      # diagrama de blocos
│   ├── arquitetura.svg
│   └── esquematico.png      # montagem na protoboard
├── src/
│   ├── esp32/
│   │   └── esp32_server/
│   │       ├── esp32_server.ino   # firmware (servidor HTTP)
│   │       └── pagina.h           # páginas embutidas (gerado)
│   └── client/
│       ├── index.html             # painel
│       ├── app.js                 # lógica do painel
│       └── localizacao.html       # página "Definir localização"
├── tools/
│   ├── gerar_pagina.py            # gera o pagina.h
│   └── testar_api.sh              # testa as rotas com cURL
├── README.md
└── .gitignore
```

A pasta do sketch se chama `esp32_server` porque o Arduino IDE exige que ela tenha o mesmo nome do `.ino`.

## Monitoramento: log de requisições e quedas de conexão

**Log de requisições.** Toda rota passa por um registrador que anota cliente (IP), método, rota com parâmetros, código HTTP e tempo de resposta. As últimas 60 ficam num buffer circular na RAM (`/log`, `/log.csv`) e somem ao reiniciar. Comandos e erros também saem no Monitor Serial como `[REQ] 172.20.10.2 GET /atuador?tela=1 -> 200 (14 ms)`. As consultas automáticas da página só são impressas se `SERIAL_LEITURAS` for `true`.

**Quedas do Wi-Fi.** O ESP32 recebe os eventos do próprio Wi-Fi (`WiFi.onEvent`) e grava na flash, em `/conexao.csv`:

| Evento | Quando |
|---|---|
| `boot` | Ao ligar, com o motivo do reinício (energia, botão, travamento, queda de tensão) |
| `conectou` | Primeira conexão ao hotspot, com IP e sinal |
| `caiu` | Perdeu o hotspot, com o código e o motivo (ex.: `200` sinal perdido, `201` hotspot não encontrado, `202` senha recusada) |
| `voltou` | Reconectou, com o tempo que ficou fora |
| `ap_ligado`, `ap_entrou`, `ap_saiu` | Rede própria aberta e aparelhos entrando ou saindo dela |

O OLED (tela 1) mostra "Fora há N s" durante a queda e o total de quedas. `/status` traz `quedas`, `fora_s`, `fora_total_s` e `motivo`.

**No navegador.** Toda chamada tem tempo limite. Se o ESP32 ficar 4 s sem responder, a página mostra uma faixa vermelha com o horário da queda e o tempo decorrido; quando ele volta, mostra por quanto tempo ficou fora e busca o registro do ESP32. Essas quedas ficam guardadas no próprio aparelho (`localStorage`), mesmo recarregando a página. Como o ESP32 não consegue avisar ninguém enquanto está sem rede, a queda aparece no registro dele assim que a conexão volta.

## Tratamento de falhas

- **Queda do Wi-Fi:** reconexão automática; o OLED mostra "Desconectado" e há quanto tempo, a queda é gravada na flash com o motivo e a página avisa (veja a seção anterior).
- **Hotspot ausente na partida:** após 15 s o ESP32 abre a rede própria `MapaRuido`.
- **Hotspot sem internet:** os dados e os comandos continuam. O mapa mostra um aviso, e o relógio é acertado pela hora do navegador.
- **Flash cheia:** cada CSV tem limite de 100 KB; ao passar disso, o arquivo antigo é descartado.
- **Queda de energia:** limiar, calibração e localização ficam salvos e voltam após reiniciar.

## Limitações conhecidas

- O nível em dB é uma estimativa, não uma medição certificada: o microfone não é de precisão, a calibração tem um só ponto e não há ponderação A.
- O servidor atende um cliente por vez. Várias abas abertas ao mesmo tempo aumentam a carga, e um download longo do CSV pausa a medição por instantes.
- Os comandos não têm autenticação; use em redes confiáveis.
- O mapa depende da internet do celular.

## Demonstração

_Adicionar aqui screenshots do painel e do OLED e o link do vídeo de demonstração._

## Boas práticas de commit

Usamos mensagens descritivas, como `feat: adiciona rota HTTP /sensor`, e todos os integrantes devem ter commits no histórico.
