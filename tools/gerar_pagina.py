#!/usr/bin/env python3
"""Gera src/esp32/esp32_server/pagina.h a partir de src/client/index.html + app.js
e de src/client/localizacao.html (página "Definir localização", rota /local).

A página é guardada na flash do ESP32 (PROGMEM) e servida na rota "/".
Rode este script sempre que mudar o index.html ou o app.js:

    python3 tools/gerar_pagina.py
"""
import pathlib

raiz = pathlib.Path(__file__).resolve().parent.parent
html = (raiz / "src/client/index.html").read_text(encoding="utf-8")
js = (raiz / "src/client/app.js").read_text(encoding="utf-8")

marca = '<script src="app.js"></script>'
if marca not in html:
    raise SystemExit("index.html precisa conter: " + marca)
html = html.replace(marca, "<script>\n" + js + "\n</script>")

if ")rawliteral" in html:
    raise SystemExit("O texto ')rawliteral' não pode aparecer na página")

local = (raiz / "src/client/localizacao.html").read_text(encoding="utf-8")
if ")rawliteral" in local:
    raise SystemExit("O texto ')rawliteral' não pode aparecer em localizacao.html")

saida = ("// ARQUIVO GERADO por tools/gerar_pagina.py - não edite à mão.\n"
         "#pragma once\n#include <pgmspace.h>\n\n"
         'const char PAGINA_HTML[] PROGMEM = R"rawliteral(' + html + ')rawliteral";\n\n'
         'const char PAGINA_LOCAL[] PROGMEM = R"rawliteral(' + local + ')rawliteral";\n')
destino = raiz / "src/esp32/esp32_server/pagina.h"
destino.write_text(saida, encoding="utf-8")
print(f"pagina.h gerado: {len(saida.encode('utf-8'))} bytes")
