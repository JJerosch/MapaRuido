#!/usr/bin/env bash
# Testa todas as rotas do ESP32 com cURL (validação da Etapa 2 do TDE).
# Uso: ./tools/testar_api.sh 192.168.43.50      (IP que aparece no OLED / Monitor Serial)
IP="${1:?informe o IP do ESP32}"
B="http://$IP"
t() { echo; echo "== $1"; curl -s --max-time 5 "$B$1"; echo; }
t /status
t /sensor
t "/atuador?tela=1"          # OLED muda para a tela de nível
t "/atuador?tela=prox"       # próxima tela
t "/atuador?limiar=70"       # muda o limiar de alerta
t "/atuador?zerar=1"         # zera o pico
t /historico
t /eventos
echo; echo "== /historico.csv (primeiras linhas)"; curl -s --max-time 10 "$B/historico.csv" | head -5
echo; echo "== rota inexistente (deve dar 404)"; curl -s -o /dev/null -w "%{http_code}\n" "$B/xyz"
t "/log?n=10"                # últimas requisições atendidas (deve listar as chamadas acima)
t /conexao                   # quedas e retornos do Wi-Fi registrados na flash
echo; echo "== /conexao.csv"; curl -s --max-time 10 "$B/conexao.csv" | tail -5
