# ESP32-S3 Mini DisplayLED (MAX7219)

Projeto dedicado para `ESP32-S3FH4R2` (4MB Flash + 2MB PSRAM) com painel LED `MAX7219` (MD_Parola).

## Hardware alvo
- Board: ESP32-S3 Mini Dev Board (ESP32-S3FH4R2)
- Display: matriz MAX7219 (FC16) em cadeia
- Configuracao padrao: 4 modulos (`MAX_DEVICES = 4`)

## Pinagem padrao
- `DIN` do display -> `GPIO11`
- `CLK` do display -> `GPIO12`
- `CS` do display -> `GPIO13`
- `VCC` -> `5V`
- `GND` -> `GND`

Se sua placa usar outra pinagem, ajuste no arquivo `src/main.cpp`.

## Recursos
- Modo dual de rede:
  - `AP` primeiro uso (configuracao via interface web)
  - `STA` com credenciais salvas no dispositivo
  - fallback automatico para `AP` se falhar conexao
- AP fallback: `SSID: femdisplay`
- mDNS: `http://femdisplay.local`
- Suporte a caracteres PT no display (ex.: `á à â ã é ê í ó ô õ ú ç`, maiusculas e `@`)
- Pagina web para:
  - configurar Wi-Fi (`SSID` e senha) sem recompilar
  - ajustar fuso horario UTC do relogio (ex.: `-3`, `0`, `+1`)
  - alterar frases (separadas por `;`)
  - ajustar brilho
  - ajustar velocidade
  - ativar/desativar `Now Playing` da radio
  - ativar/desativar modo relogio (`HH:MM` centralizado)
- Persistencia em NVS (`Preferences`)
- Endpoint de estado: `GET /api/state`

## Wi-Fi (AP first + STA salvo no NVS)
1. Grave o firmware no ESP
2. No primeiro boot, conecte no AP `femdisplay`
3. Abra `http://femdisplay.local` (ou IP mostrado no serial)
4. Preencha `Wi-Fi SSID` e `Wi-Fi senha`
5. Clique em `Salvar Wi-Fi e conectar`

Comportamento:
- Sem Wi-Fi salvo: inicia em `AP` para configuracao
- Com Wi-Fi salvo: tenta conectar em `STA`
- Se nao conectar: volta automaticamente para `AP` (`femdisplay`)

Observacao:
- `wifi_secrets.h` continua suportado como fallback legado, mas o fluxo recomendado e configurar pelo painel web.

## Now Playing da radio.forroemmilao.com
- Na pagina web, marque: `Ativar now playing da radio.forroemmilao.com (quando em STA)`
- Endpoint usado no firmware: `https://radio.forroemmilao.com/api/nowplaying/radiofem`
- Polling: a cada ~20s (primeira leitura ocorre logo apos conectar em STA)
- Em `AP`, o display continua com as frases manuais salvas

## Modo relogio
- Na pagina web, marque: `Ativar relogio`
- Quando ativo, o display para de rolar frases e ignora `Now Playing`
- Exibicao centralizada no formato `HH:MM`
- Os dois pontos (`:`) piscam a cada segundo
- O horario e sincronizado via NTP quando o ESP esta em `STA`
- O fuso horario pode ser ajustado no campo `Fuso horario UTC (horas)`

## Build e upload
Dentro da pasta do projeto:

```bash
cd /mnt/d/Esp_Programs/esp32s3-mini-displayled
pio run
pio run -t upload --upload-port COMx
pio device monitor --port COMx --baud 115200
```

No Windows (fora do WSL), pode usar:

```bat
C:\Users\igorh\AppData\Local\Programs\Python\Python313\python.exe -m platformio run -d D:\Esp_Programs\esp32s3-mini-displayled -t upload --upload-port COMx
```

## Acesso
1. Conecte no Wi-Fi criado pelo ESP (`femdisplay`)
2. Abra `http://femdisplay.local` (ou IP mostrado no serial)

## Observacao de boot/upload
Se nao entrar em modo grava automaticamente:
1. Segure `BOOT`
2. Pressione e solte `RST/EN`
3. Solte `BOOT`
4. Rode upload novamente
