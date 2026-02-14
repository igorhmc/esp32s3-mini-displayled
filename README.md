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
  - `STA` (conecta no seu Wi-Fi)
  - fallback automatico para `AP` se nao houver credenciais ou se falhar conexao
- AP fallback: `SSID: femdisplay`
- mDNS: `http://femdisplay.local`
- Suporte a caracteres PT no display (ex.: `á à â ã é ê í ó ô õ ú ç`, maiusculas e `@`)
- Pagina web para:
  - alterar frases (separadas por `;`)
  - ajustar brilho
  - ajustar velocidade
  - ativar/desativar `Now Playing` da radio
- Persistencia em NVS (`Preferences`)
- Endpoint de estado: `GET /api/state`

## Wi-Fi (modo STA com fallback AP)
1. Copie `include/wifi_secrets.example.h` para `include/wifi_secrets.h`
2. Preencha `WIFI_SSID` e `WIFI_PASSWORD`
3. Regrave o firmware

Comportamento:
- Se conectar no Wi-Fi configurado: roda em `STA` e usa o IP da sua rede
- Se nao conectar: ativa automaticamente `AP` (`femdisplay`)

## Now Playing da radio.forroemmilao.com
- Na pagina web, marque: `Ativar now playing da radio.forroemmilao.com (quando em STA)`
- Endpoint usado no firmware: `https://radio.forroemmilao.com/api/nowplaying/radiofem`
- Polling: a cada ~20s (primeira leitura ocorre logo apos conectar em STA)
- Em `AP`, o display continua com as frases manuais salvas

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
