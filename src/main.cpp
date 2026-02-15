#include <Arduino.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <MD_MAX72xx.h>
#include <MD_Parola.h>
#include <Preferences.h>
#include <SPI.h>
#include <WebServer.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <time.h>

#if __has_include("wifi_secrets.h")
#include "wifi_secrets.h"
#endif

#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif

#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif

namespace {

constexpr char kApSsid[] = "femdisplay";
constexpr char kMdnsHost[] = "femdisplay";
constexpr unsigned long kWifiConnectTimeoutMs = 12000;
constexpr unsigned long kNowPlayingPollIntervalMs = 20000;
constexpr unsigned long kScrollCyclePauseMs = 3000;
constexpr char kNowPlayingApiUrl[] = "https://radio.forroemmilao.com/api/nowplaying/radiofem";
constexpr char kNtpServer1[] = "pool.ntp.org";
constexpr char kNtpServer2[] = "time.nist.gov";
constexpr long kDefaultGmtOffsetSeconds = -3 * 3600;
constexpr int kDaylightOffsetSeconds = 0;

constexpr MD_MAX72XX::moduleType_t kHardwareType = MD_MAX72XX::FC16_HW;
constexpr uint8_t kMaxDevices = 4;
constexpr uint8_t kPinCs = 13;
constexpr uint8_t kPinData = 11;
constexpr uint8_t kPinClk = 12;

constexpr uint8_t kBrightnessMin = 0;
constexpr uint8_t kBrightnessMax = 15;
constexpr int kSpeedMin = 10;
constexpr int kSpeedMax = 200;

constexpr size_t kMaxPhrases = 20;
constexpr uint8_t kCharAacute = 0x80;
constexpr uint8_t kCharAgrave = 0x81;
constexpr uint8_t kCharAcirc = 0x82;
constexpr uint8_t kCharAtilde = 0x83;
constexpr uint8_t kCharEacute = 0x84;
constexpr uint8_t kCharEcirc = 0x85;
constexpr uint8_t kCharIacute = 0x86;
constexpr uint8_t kCharOacute = 0x87;
constexpr uint8_t kCharOcirc = 0x88;
constexpr uint8_t kCharOtilde = 0x89;
constexpr uint8_t kCharUacute = 0x8A;
constexpr uint8_t kCharCcedil = 0x8B;
constexpr uint8_t kCharAacuteUpper = 0x8C;
constexpr uint8_t kCharAgraveUpper = 0x8D;
constexpr uint8_t kCharAcircUpper = 0x8E;
constexpr uint8_t kCharAtildeUpper = 0x8F;
constexpr uint8_t kCharEacuteUpper = 0x90;
constexpr uint8_t kCharEcircUpper = 0x91;
constexpr uint8_t kCharIacuteUpper = 0x9C;
constexpr uint8_t kCharOacuteUpper = 0x92;
constexpr uint8_t kCharOcircUpper = 0x93;
constexpr uint8_t kCharOtildeUpper = 0x94;
constexpr uint8_t kCharUacuteUpper = 0x95;
constexpr uint8_t kCharCcedilUpper = 0x96;
constexpr uint8_t kCharAt = 0x97;
constexpr uint8_t kCharHash = 0x98;
constexpr uint8_t kCharAmpersand = 0x99;
constexpr uint8_t kCharDegree = 0x9A;
constexpr uint8_t kCharPlus = 0x9B;

// Custom PT glyphs tuned from the library Latin-1 font, for better accent readability on 8x8.
const uint8_t kGlyphAgrave[] = {4, 56, 69, 70, 124};        // à
const uint8_t kGlyphAcirc[] = {4, 56, 70, 69, 126};         // â
const uint8_t kGlyphAtilde[] = {4, 58, 69, 70, 125};        // ã
const uint8_t kGlyphAacute[] = {4, 56, 68, 70, 125};        // á
const uint8_t kGlyphEacute[] = {4, 56, 84, 86, 89};         // é
const uint8_t kGlyphEcirc[] = {4, 56, 86, 85, 90};          // ê
const uint8_t kGlyphIacute[] = {2, 122, 1};                 // í
const uint8_t kGlyphOacute[] = {4, 48, 72, 74, 49};         // ó
const uint8_t kGlyphOcirc[] = {4, 48, 74, 73, 50};          // ô
const uint8_t kGlyphOtilde[] = {4, 50, 73, 74, 49};         // õ
const uint8_t kGlyphUacute[] = {4, 56, 64, 66, 121};        // ú
const uint8_t kGlyphCcedil[] = {4, 156, 162, 98, 34};       // ç
const uint8_t kGlyphAtildeUpper[] = {5, 120, 22, 21, 22, 121};  // Ã
const uint8_t kGlyphOtildeUpper[] = {5, 56, 70, 69, 70, 57};    // Õ
const uint8_t kGlyphAacuteUpper[] = {5, 120, 20, 22, 21, 120};  // Á
const uint8_t kGlyphAgraveUpper[] = {5, 120, 21, 22, 20, 120};  // À
const uint8_t kGlyphAcircUpper[] = {5, 122, 21, 20, 21, 122};   // Â
const uint8_t kGlyphEacuteUpper[] = {5, 124, 84, 86, 69, 68};   // É
const uint8_t kGlyphEcircUpper[] = {5, 126, 85, 84, 69, 70};    // Ê
const uint8_t kGlyphIacuteUpper[] = {3, 68, 126, 69};           // Í
const uint8_t kGlyphOacuteUpper[] = {5, 56, 68, 70, 69, 56};    // Ó
const uint8_t kGlyphOcircUpper[] = {5, 58, 69, 68, 69, 58};     // Ô
const uint8_t kGlyphUacuteUpper[] = {5, 60, 64, 66, 65, 60};    // Ú
const uint8_t kGlyphCcedilUpper[] = {5, 158, 161, 97, 33, 33};  // Ç
const uint8_t kGlyphAt[] = {5, 62, 65, 93, 81, 78};
const uint8_t kGlyphHash[] = {5, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A};
const uint8_t kGlyphAmpersand[] = {5, 0x06, 0x09, 0x06, 0x09, 0x16};
const uint8_t kGlyphDegree[] = {5, 0x06, 0x09, 0x06, 0x00, 0x00};
const uint8_t kGlyphPlus[] = {5, 0x04, 0x1F, 0x04, 0x00, 0x00};

MD_Parola gDisplay(kHardwareType, kPinData, kPinClk, kPinCs, kMaxDevices);
Preferences gPreferences;
WebServer gServer(80);

String gPhrases[kMaxPhrases];
int gPhraseCount = 0;
String gManualMessage;
String gFullMessage;
int gScrollSpeed = 150;
uint8_t gBrightness = 5;
bool gIsApMode = true;
bool gNowPlayingEnabled = false;
unsigned long gNowPlayingLastPollMs = 0;
String gNowPlayingMessage;
String gNowPlayingPendingMessage;
bool gNowPlayingHasPendingUpdate = false;
int gNowPlayingLastHttpCode = 0;
String gNowPlayingLastError;
unsigned long gNowPlayingLastSuccessMs = 0;
bool gInInterCyclePause = false;
bool gPauseNowPlayingChecked = false;
unsigned long gInterCyclePauseUntilMs = 0;
String gUiStatusMessage;
bool gClockEnabled = false;
unsigned long gClockLastTickMs = 0;
bool gClockColonOn = true;
String gClockLastRendered;
long gGmtOffsetSeconds = kDefaultGmtOffsetSeconds;

constexpr char kPrefKeyPhrases[] = "phrases";
constexpr char kPrefKeyBrightness[] = "bright";
constexpr char kPrefKeySpeed[] = "speed";
constexpr char kPrefKeyNowPlaying[] = "np_on";
constexpr char kPrefKeyClockEnabled[] = "clk_on";
constexpr char kPrefKeyGmtOffsetSeconds[] = "tz_utc";
constexpr char kPrefKeyWifiSsid[] = "wifi_ssid";
constexpr char kPrefKeyWifiPassword[] = "wifi_pass";

bool connectWiFiSta();
void setupWiFiAp();
void tickClockDisplay(bool force = false);
void applyTimeSyncConfig();

String toDisplayEncoding(String text) {
  const auto replaceGlyph = [&text](const char *utf8, uint8_t glyph) {
    text.replace(utf8, String(static_cast<char>(glyph)));
  };

  // UTF-8 precomposed chars.
  replaceGlyph("\xC3\xA1", kCharAacute);
  replaceGlyph("\xC3\xA0", kCharAgrave);
  replaceGlyph("\xC3\xA2", kCharAcirc);
  replaceGlyph("\xC3\xA3", kCharAtilde);
  replaceGlyph("\xC3\xA9", kCharEacute);
  replaceGlyph("\xC3\xAA", kCharEcirc);
  replaceGlyph("\xC3\xAD", kCharIacute);
  replaceGlyph("\xC3\xB3", kCharOacute);
  replaceGlyph("\xC3\xB4", kCharOcirc);
  replaceGlyph("\xC3\xB5", kCharOtilde);
  replaceGlyph("\xC3\xBA", kCharUacute);
  replaceGlyph("\xC3\xA7", kCharCcedil);
  replaceGlyph("\xC3\x81", kCharAacuteUpper);
  replaceGlyph("\xC3\x80", kCharAgraveUpper);
  replaceGlyph("\xC3\x82", kCharAcircUpper);
  replaceGlyph("\xC3\x83", kCharAtildeUpper);
  replaceGlyph("\xC3\x89", kCharEacuteUpper);
  replaceGlyph("\xC3\x8A", kCharEcircUpper);
  replaceGlyph("\xC3\x8D", kCharIacuteUpper);
  replaceGlyph("\xC3\x93", kCharOacuteUpper);
  replaceGlyph("\xC3\x94", kCharOcircUpper);
  replaceGlyph("\xC3\x95", kCharOtildeUpper);
  replaceGlyph("\xC3\x9A", kCharUacuteUpper);
  replaceGlyph("\xC3\x87", kCharCcedilUpper);

  // UTF-8 combining marks (NFD), common in some inputs/APIs.
  replaceGlyph("a\xCC\x81", kCharAacute);
  replaceGlyph("a\xCC\x80", kCharAgrave);
  replaceGlyph("a\xCC\x82", kCharAcirc);
  replaceGlyph("a\xCC\x83", kCharAtilde);
  replaceGlyph("e\xCC\x81", kCharEacute);
  replaceGlyph("e\xCC\x82", kCharEcirc);
  replaceGlyph("i\xCC\x81", kCharIacute);
  replaceGlyph("o\xCC\x81", kCharOacute);
  replaceGlyph("o\xCC\x82", kCharOcirc);
  replaceGlyph("o\xCC\x83", kCharOtilde);
  replaceGlyph("u\xCC\x81", kCharUacute);
  replaceGlyph("c\xCC\xA7", kCharCcedil);
  replaceGlyph("A\xCC\x81", kCharAacuteUpper);
  replaceGlyph("A\xCC\x80", kCharAgraveUpper);
  replaceGlyph("A\xCC\x82", kCharAcircUpper);
  replaceGlyph("A\xCC\x83", kCharAtildeUpper);
  replaceGlyph("E\xCC\x81", kCharEacuteUpper);
  replaceGlyph("E\xCC\x82", kCharEcircUpper);
  replaceGlyph("I\xCC\x81", kCharIacuteUpper);
  replaceGlyph("O\xCC\x81", kCharOacuteUpper);
  replaceGlyph("O\xCC\x82", kCharOcircUpper);
  replaceGlyph("O\xCC\x83", kCharOtildeUpper);
  replaceGlyph("U\xCC\x81", kCharUacuteUpper);
  replaceGlyph("C\xCC\xA7", kCharCcedilUpper);

  text.replace("@", String(static_cast<char>(kCharAt)));
  text.replace("#", String(static_cast<char>(kCharHash)));
  text.replace("&", String(static_cast<char>(kCharAmpersand)));
  text.replace("\xC2\xB0", String(static_cast<char>(kCharDegree)));
  text.replace("+", String(static_cast<char>(kCharPlus)));
  return text;
}

void registerCustomChars() {
  gDisplay.addChar(kCharAacute, kGlyphAacute);
  gDisplay.addChar(kCharAgrave, kGlyphAgrave);
  gDisplay.addChar(kCharAcirc, kGlyphAcirc);
  gDisplay.addChar(kCharAtilde, kGlyphAtilde);
  gDisplay.addChar(kCharEacute, kGlyphEacute);
  gDisplay.addChar(kCharEcirc, kGlyphEcirc);
  gDisplay.addChar(kCharIacute, kGlyphIacute);
  gDisplay.addChar(kCharOacute, kGlyphOacute);
  gDisplay.addChar(kCharOcirc, kGlyphOcirc);
  gDisplay.addChar(kCharOtilde, kGlyphOtilde);
  gDisplay.addChar(kCharUacute, kGlyphUacute);
  gDisplay.addChar(kCharCcedil, kGlyphCcedil);
  gDisplay.addChar(kCharAacuteUpper, kGlyphAacuteUpper);
  gDisplay.addChar(kCharAgraveUpper, kGlyphAgraveUpper);
  gDisplay.addChar(kCharAcircUpper, kGlyphAcircUpper);
  gDisplay.addChar(kCharAtildeUpper, kGlyphAtildeUpper);
  gDisplay.addChar(kCharEacuteUpper, kGlyphEacuteUpper);
  gDisplay.addChar(kCharEcircUpper, kGlyphEcircUpper);
  gDisplay.addChar(kCharIacuteUpper, kGlyphIacuteUpper);
  gDisplay.addChar(kCharOacuteUpper, kGlyphOacuteUpper);
  gDisplay.addChar(kCharOcircUpper, kGlyphOcircUpper);
  gDisplay.addChar(kCharOtildeUpper, kGlyphOtildeUpper);
  gDisplay.addChar(kCharUacuteUpper, kGlyphUacuteUpper);
  gDisplay.addChar(kCharCcedilUpper, kGlyphCcedilUpper);
  gDisplay.addChar(kCharAt, kGlyphAt);
  gDisplay.addChar(kCharHash, kGlyphHash);
  gDisplay.addChar(kCharAmpersand, kGlyphAmpersand);
  gDisplay.addChar(kCharDegree, kGlyphDegree);
  gDisplay.addChar(kCharPlus, kGlyphPlus);
}

void startScrollMessage() {
  gInInterCyclePause = false;
  gPauseNowPlayingChecked = false;
  gDisplay.displayClear();
  gDisplay.displayScroll(gFullMessage.c_str(), PA_LEFT, PA_SCROLL_LEFT, gScrollSpeed);
}

void setDisplayMessage(const String &message, bool force = false) {
  String normalized = message;
  if (normalized.length() == 0) {
    normalized = "FEM DISPLAY";
  }

  if (!force && gFullMessage == normalized) {
    return;
  }

  gFullMessage = normalized;
  startScrollMessage();
}

void refreshDisplayMessage() {
  if (gClockEnabled) {
    tickClockDisplay(true);
    return;
  }

  if (gNowPlayingEnabled && !gIsApMode) {
    if (gNowPlayingMessage.length() > 0) {
      String combined = gManualMessage;
      if (combined.length() > 0) {
        combined += " - ";
      }
      combined += "NOW PLAYING: ";
      combined += gNowPlayingMessage;
      setDisplayMessage(combined);
    } else {
      setDisplayMessage(gManualMessage);
    }
    return;
  }

  setDisplayMessage(gManualMessage);
}

bool applyPendingNowPlayingOnScrollBoundary() {
  if (!gNowPlayingHasPendingUpdate) {
    return false;
  }

  if (!gNowPlayingEnabled || gIsApMode) {
    gNowPlayingPendingMessage = "";
    gNowPlayingHasPendingUpdate = false;
    return false;
  }

  gNowPlayingMessage = gNowPlayingPendingMessage;
  gNowPlayingPendingMessage = "";
  gNowPlayingHasPendingUpdate = false;
  refreshDisplayMessage();
  return true;
}

void beginInterCyclePause() {
  gInInterCyclePause = true;
  gPauseNowPlayingChecked = false;
  gInterCyclePauseUntilMs = millis() + kScrollCyclePauseMs;
  gDisplay.displayClear();
}

void loadPhrases(const String &rawText) {
  gPhraseCount = 0;
  int idx = 0;
  bool hasPhrase = false;

  while (idx >= 0 && gPhraseCount < static_cast<int>(kMaxPhrases)) {
    const int next = rawText.indexOf(';', idx);
    String part = (next >= 0) ? rawText.substring(idx, next) : rawText.substring(idx);
    part.trim();

    if (part.length() > 0) {
      if (hasPhrase && gPhraseCount < static_cast<int>(kMaxPhrases)) {
        gPhrases[gPhraseCount++] = " - ";
      }
      gPhrases[gPhraseCount++] = toDisplayEncoding(part);
      hasPhrase = true;
    }

    if (next < 0) {
      break;
    }
    idx = next + 1;
  }

  gManualMessage = "";
  for (int i = 0; i < gPhraseCount; ++i) {
    gManualMessage += gPhrases[i];
  }

  if (gManualMessage.length() == 0) {
    gManualMessage = "FEM DISPLAY";
  }

  refreshDisplayMessage();
}

void saveCurrentSettings(const String &phrasesRaw) {
  gPreferences.putString(kPrefKeyPhrases, phrasesRaw);
  gPreferences.putUChar(kPrefKeyBrightness, gBrightness);
  gPreferences.putInt(kPrefKeySpeed, gScrollSpeed);
  gPreferences.putBool(kPrefKeyNowPlaying, gNowPlayingEnabled);
  gPreferences.putBool(kPrefKeyClockEnabled, gClockEnabled);
  gPreferences.putLong(kPrefKeyGmtOffsetSeconds, gGmtOffsetSeconds);
}

String readSavedWifiSsid() {
  return gPreferences.getString(kPrefKeyWifiSsid, "");
}

String readSavedWifiPassword() {
  return gPreferences.getString(kPrefKeyWifiPassword, "");
}

void saveWifiCredentials(const String &ssid, const String &password) {
  gPreferences.putString(kPrefKeyWifiSsid, ssid);
  gPreferences.putString(kPrefKeyWifiPassword, password);
}

void clearWifiCredentials() {
  gPreferences.remove(kPrefKeyWifiSsid);
  gPreferences.remove(kPrefKeyWifiPassword);
}

String htmlEscape(const String &input) {
  String out;
  out.reserve(input.length() + 16);
  for (size_t i = 0; i < input.length(); ++i) {
    const char c = input.charAt(i);
    if (c == '&') {
      out += "&amp;";
    } else if (c == '<') {
      out += "&lt;";
    } else if (c == '>') {
      out += "&gt;";
    } else if (c == '"') {
      out += "&quot;";
    } else if (c == '\'') {
      out += "&#39;";
    } else {
      out += c;
    }
  }
  return out;
}

void handleRoot() {
  const String savedRaw = gPreferences.getString(kPrefKeyPhrases, "");
  const String saved = htmlEscape(savedRaw);
  const String mode = htmlEscape(gIsApMode ? "AP" : "STA");
  const String network = htmlEscape(gIsApMode ? String(kApSsid) : WiFi.SSID());
  const String ip = htmlEscape(gIsApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString());
  const String wifiSsidSaved = htmlEscape(readSavedWifiSsid());
  const String uiStatus = htmlEscape(gUiStatusMessage);
  const int utcOffsetHours = static_cast<int>(gGmtOffsetSeconds / 3600);
  String html;
  html.reserve(8192);

  html += "<!doctype html><html><head><meta charset='utf-8'>";
  html += "<meta name='viewport' content='width=device-width,initial-scale=1'>";
  html += "<meta name='color-scheme' content='dark light'>";
  html += "<title>FEM Display</title>";
  html += "<style>";
  html += ":root{--bg:#efe7c5;--card:rgba(255,253,244,.9);--line:#d8c9a4;--txt:#4a3a2f;--muted:#7e6a57;--acc:#cb7aa5;--acc2:#6ca7c0;}";
  html += "*{box-sizing:border-box}body{margin:0;padding:18px;font-family:'Trebuchet MS','Lucida Sans Unicode',sans-serif;";
  html += "background-color:var(--bg);background-image:linear-gradient(rgba(244,236,208,.62),rgba(244,236,208,.62)),";
  html += "url('https://radio.forroemmilao.com/static/uploads/radiofem/background.1757370056.webp');";
  html += "background-repeat:no-repeat,repeat;background-position:center,center;background-size:cover,520px;color:var(--txt)}";
  html += ".wrap{max-width:760px;margin:0 auto}.card{background:var(--card);";
  html += "border:1px solid var(--line);border-radius:16px;padding:16px 14px;backdrop-filter:blur(4px);}";
  html += "h1{margin:0 0 8px;font-size:1.35rem}p{margin:0}.muted{color:var(--muted);font-size:.92rem}";
  html += ".grid{display:grid;grid-template-columns:1fr;gap:10px;margin-top:12px}";
  html += ".badge{display:inline-flex;align-items:center;gap:8px;padding:7px 10px;border-radius:999px;";
  html += "border:1px solid var(--line);background:rgba(255,248,226,.95);color:var(--txt);font-size:.86rem}";
  html += ".dot{width:8px;height:8px;border-radius:999px;background:var(--acc)}";
  html += "form{margin-top:14px;display:grid;gap:12px}label{font-size:.95rem;font-weight:600}";
  html += "textarea,input[type='range'],input[type='text'],input[type='password']{width:100%}";
  html += "textarea,input[type='text'],input[type='password']{min-height:44px;padding:10px;border-radius:12px;";
  html += "border:1px solid var(--line);background:rgba(255,251,236,.98);color:var(--txt);font-size:1rem;line-height:1.35}";
  html += "textarea{min-height:128px;resize:vertical}";
  html += ".rangeRow{display:flex;align-items:center;justify-content:space-between;gap:10px;margin-bottom:6px}";
  html += ".val{font-weight:700;color:var(--acc2)}input[type='range']{accent-color:var(--acc2)}";
  html += ".toggle{display:flex;align-items:flex-start;gap:10px;padding:10px 12px;border:1px solid var(--line);";
  html += "border-radius:12px;background:rgba(255,248,226,.95)}.toggle input{margin-top:2px;transform:scale(1.2)}";
  html += ".btn{appearance:none;border:none;border-radius:12px;background:linear-gradient(90deg,var(--acc),var(--acc2));";
  html += "color:#fff;font-size:1rem;font-weight:800;padding:12px 14px;cursor:pointer}";
  html += ".btn.alt{background:linear-gradient(90deg,var(--acc2),var(--acc))}";
  html += ".hint{font-size:.85rem;color:var(--muted)}";
  html += ".ok{margin-top:10px;padding:10px 12px;border:1px solid var(--line);border-radius:12px;background:rgba(255,248,226,.95);font-size:.9rem}";
  html += "@media (min-width:680px){.grid{grid-template-columns:repeat(3,minmax(0,1fr));}.card{padding:18px}}";
  html += "</style></head><body><div class='wrap'>";
  html += "<div class='card'><h1>FEM Display · ESP32-S3</h1>";
  html += "<p class='muted'>Configure frases, brilho, velocidade, rede, now playing e relogio.</p>";
  html += "<div class='grid'>";
  html += "<div class='badge'><span class='dot'></span>Modo: " + mode + "</div>";
  html += "<div class='badge'><span class='dot'></span>Rede: " + network + "</div>";
  html += "<div class='badge'><span class='dot'></span>IP: " + ip + "</div>";
  html += "</div>";
  if (uiStatus.length() > 0) {
    html += "<div class='ok'>" + uiStatus + "</div>";
  }
  html += "<form method='POST' action='/set'>";
  html += "<div><label for='wifi_ssid'>Wi-Fi SSID</label>";
  html += "<input id='wifi_ssid' type='text' name='wifi_ssid' value='" + wifiSsidSaved + "' autocomplete='off'></div>";
  html += "<div><label for='wifi_password'>Wi-Fi senha</label>";
  html += "<input id='wifi_password' type='password' name='wifi_password' value='' placeholder='deixe vazio para manter senha salva' autocomplete='new-password'>";
  html += "<p class='hint'>Na primeira vez, o ESP inicia em AP. Salve SSID/senha e clique em conectar.</p></div>";
  html += "<div><label for='tz_offset'>Fuso horario UTC (horas)</label>";
  html += "<input id='tz_offset' type='number' name='tz_offset' min='-12' max='14' step='1' value='" + String(utcOffsetHours) + "'>";
  html += "<p class='hint'>Exemplo: Brasil (BRT) = -3, Portugal = 0, Italia = +1.</p></div>";
  html += "<div><label for='msg'>Frases (separe com ';')</label>";
  html += "<textarea id='msg' name='msg' rows='6'>" + saved + "</textarea>";
  html += "<p class='hint'>Exemplo: Forro em Milao;Siga @radio.forroemmilao</p></div>";
  html += "<div><div class='rangeRow'><label for='bright'>Brilho</label><span id='brightVal' class='val'>" + String(gBrightness) + "</span></div>";
  html += "<input id='bright' type='range' name='bright' min='0' max='15' value='" + String(gBrightness) + "'></div>";
  html += "<div><div class='rangeRow'><label for='speed'>Velocidade</label><span id='speedVal' class='val'>" + String(gScrollSpeed) + "</span></div>";
  html += "<input id='speed' type='range' name='speed' min='10' max='200' value='" + String(gScrollSpeed) + "'></div>";
  html += "<label class='toggle'><input type='checkbox' name='nowplaying' value='1' ";
  html += (gNowPlayingEnabled ? "checked" : "");
  html += "><span>Ativar now playing da radio.forroemmilao.com (somente em modo STA)</span></label>";
  html += "<label class='toggle'><input type='checkbox' name='clock_mode' value='1' ";
  html += (gClockEnabled ? "checked" : "");
  html += "><span>Ativar relogio (pausa frases e now playing; mostra HH:MM centralizado)</span></label>";
  html += "<button class='btn alt' type='submit' name='action' value='save_wifi'>Salvar Wi-Fi e conectar</button>";
  html += "<button class='btn' type='submit' name='action' value='save'>Salvar configuracao</button>";
  html += "</form><p class='hint'>Acesso mDNS: http://" + String(kMdnsHost) + ".local</p></div>";
  html += "<script>const b=document.getElementById('bright');const s=document.getElementById('speed');";
  html += "const bv=document.getElementById('brightVal');const sv=document.getElementById('speedVal');";
  html += "b.addEventListener('input',()=>bv.textContent=b.value);s.addEventListener('input',()=>sv.textContent=s.value);</script>";
  html += "</div></body></html>";

  gServer.send(200, "text/html", html);
}

void handleSet() {
  String currentPhrases = gPreferences.getString(kPrefKeyPhrases, "");

  if (gServer.hasArg("msg")) {
    currentPhrases = gServer.arg("msg");
    loadPhrases(currentPhrases);
  }

  if (gServer.hasArg("bright")) {
    const int parsed = gServer.arg("bright").toInt();
    gBrightness = static_cast<uint8_t>(constrain(parsed, kBrightnessMin, kBrightnessMax));
    gDisplay.setIntensity(gBrightness);
  }

  if (gServer.hasArg("speed")) {
    const int parsed = gServer.arg("speed").toInt();
    gScrollSpeed = constrain(parsed, kSpeedMin, kSpeedMax);
    startScrollMessage();
  }

  if (gServer.hasArg("tz_offset")) {
    const int parsedHours = gServer.arg("tz_offset").toInt();
    const int constrainedHours = constrain(parsedHours, -12, 14);
    gGmtOffsetSeconds = static_cast<long>(constrainedHours) * 3600;
  }

  gNowPlayingEnabled = gServer.hasArg("nowplaying");
  gClockEnabled = gServer.hasArg("clock_mode");
  if (gClockEnabled) {
    gNowPlayingEnabled = false;
  }
  if (gNowPlayingEnabled && !gIsApMode) {
    gNowPlayingLastPollMs = 0;
  }

  String action = gServer.arg("action");
  String savedSsid = readSavedWifiSsid();
  String savedPassword = readSavedWifiPassword();

  if (gServer.hasArg("wifi_ssid")) {
    savedSsid = gServer.arg("wifi_ssid");
    savedSsid.trim();
    if (savedSsid.length() == 0) {
      clearWifiCredentials();
      savedPassword = "";
      gUiStatusMessage = "Wi-Fi removido. Mantido em modo AP.";
    } else {
      if (gServer.hasArg("wifi_password") && gServer.arg("wifi_password").length() > 0) {
        savedPassword = gServer.arg("wifi_password");
      }
      saveWifiCredentials(savedSsid, savedPassword);
      gUiStatusMessage = "Credenciais Wi-Fi salvas.";
    }
  }

  if (action == "save_wifi") {
    if (savedSsid.length() == 0) {
      gUiStatusMessage = "Informe um SSID para conectar em modo STA.";
    } else if (connectWiFiSta()) {
      gUiStatusMessage = "Conectado em STA com sucesso.";
    } else {
      setupWiFiAp();
      gUiStatusMessage = "Falha ao conectar no Wi-Fi. Voltou para AP.";
    }
  }

  if (!gIsApMode && WiFi.status() == WL_CONNECTED) {
    applyTimeSyncConfig();
  }

  if (gClockEnabled) {
    gClockLastRendered = "";
    tickClockDisplay(true);
  }

  refreshDisplayMessage();

  saveCurrentSettings(currentPhrases);
  gServer.sendHeader("Location", "/");
  gServer.send(303, "text/plain", "Saved");
}

void handleState() {
  String json = "{";
  json += "\"mode\":\"" + String(gIsApMode ? "ap" : "sta") + "\",";
  json += "\"ssid\":\"" + String(gIsApMode ? kApSsid : WiFi.SSID()) + "\",";
  json += "\"ip\":\"" + String(gIsApMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) + "\",";
  json += "\"nowplaying\":" + String(gNowPlayingEnabled ? 1 : 0) + ",";
  json += "\"clock\":" + String(gClockEnabled ? 1 : 0) + ",";
  json += "\"brightness\":" + String(gBrightness) + ",";
  json += "\"speed\":" + String(gScrollSpeed) + ",";
  json += "\"message_length\":" + String(gFullMessage.length());
  json += "}";
  gServer.send(200, "application/json", json);
}

void handleDiag() {
  String out;
  out.reserve(1024);
  out += "mode=" + String(gIsApMode ? "ap" : "sta") + "\n";
  out += "wifi_status=" + String(static_cast<int>(WiFi.status())) + "\n";
  out += "nowplaying_enabled=" + String(gNowPlayingEnabled ? 1 : 0) + "\n";
  out += "last_http_code=" + String(gNowPlayingLastHttpCode) + "\n";
  out += "last_error=" + gNowPlayingLastError + "\n";
  out += "last_success_ms=" + String(gNowPlayingLastSuccessMs) + "\n";
  out += "manual_message=" + gManualMessage + "\n";
  out += "nowplaying_message=" + gNowPlayingMessage + "\n";
  out += "nowplaying_pending=" + gNowPlayingPendingMessage + "\n";
  out += "nowplaying_has_pending=" + String(gNowPlayingHasPendingUpdate ? 1 : 0) + "\n";
  out += "inter_cycle_pause=" + String(gInInterCyclePause ? 1 : 0) + "\n";
  out += "pause_until_ms=" + String(gInterCyclePauseUntilMs) + "\n";
  out += "pause_np_checked=" + String(gPauseNowPlayingChecked ? 1 : 0) + "\n";
  out += "full_message=" + gFullMessage + "\n";
  gServer.send(200, "text/plain", out);
}

void setupWiFiAp() {
  MDNS.end();
  WiFi.mode(WIFI_AP);
  if (!WiFi.softAP(kApSsid)) {
    Serial.println("[FAIL] Failed to start AP mode.");
    return;
  }

  gIsApMode = true;
  Serial.printf("[OK] AP started: %s\n", kApSsid);
  Serial.printf("[OK] AP IP: %s\n", WiFi.softAPIP().toString().c_str());

  if (MDNS.begin(kMdnsHost)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[OK] mDNS: http://%s.local\n", kMdnsHost);
  } else {
    Serial.println("[WARN] mDNS start failed.");
  }
}

void tickClockDisplay(bool force) {
  if (!gClockEnabled && !force) {
    return;
  }

  const unsigned long now = millis();
  if (!force && (now - gClockLastTickMs) < 1000) {
    return;
  }
  gClockLastTickMs = now;
  gClockColonOn = !gClockColonOn;

  struct tm timeInfo;
  String text;
  if (getLocalTime(&timeInfo, 100)) {
    char buffer[6];
    snprintf(buffer, sizeof(buffer), "%02d%c%02d", timeInfo.tm_hour, gClockColonOn ? ':' : ' ', timeInfo.tm_min);
    text = buffer;
  } else {
    text = gClockColonOn ? "--:--" : "-- --";
  }

  if (!force && text == gClockLastRendered) {
    return;
  }

  gClockLastRendered = text;
  gInInterCyclePause = false;
  gPauseNowPlayingChecked = false;
  gDisplay.displayClear();
  gDisplay.displayText(text.c_str(), PA_CENTER, 0, 0, PA_PRINT, PA_NO_EFFECT);
  gDisplay.displayAnimate();
}

void applyTimeSyncConfig() {
  configTime(gGmtOffsetSeconds, kDaylightOffsetSeconds, kNtpServer1, kNtpServer2);
}

void tickNowPlaying() {
  if (gClockEnabled || !gNowPlayingEnabled || gIsApMode || WiFi.status() != WL_CONNECTED) {
    return;
  }

  const unsigned long now = millis();
  if (gNowPlayingLastPollMs != 0 &&
      (now - gNowPlayingLastPollMs) < kNowPlayingPollIntervalMs) {
    return;
  }
  gNowPlayingLastPollMs = now;

  HTTPClient http;
  http.setTimeout(6000);
  http.setConnectTimeout(3000);
  if (!http.begin(kNowPlayingApiUrl)) {
    gNowPlayingLastHttpCode = -1;
    gNowPlayingLastError = "http_begin_failed";
    return;
  }
  http.addHeader("Accept-Encoding", "identity");

  const int statusCode = http.GET();
  gNowPlayingLastHttpCode = statusCode;
  if (statusCode != HTTP_CODE_OK) {
    gNowPlayingLastError = "http_status_" + String(statusCode);
    http.end();
    return;
  }

  const String payload = http.getString();
  JsonDocument doc;
  const DeserializationError err = deserializeJson(doc, payload);
  http.end();
  if (err) {
    gNowPlayingLastError = "json_" + String(err.c_str());
    return;
  }

  const String artist = doc["now_playing"]["song"]["artist"] | "";
  const String title = doc["now_playing"]["song"]["title"] | "";

  String text;
  if (title.length() > 0 && artist.length() > 0) {
    text = artist + " - " + title;
  } else if (title.length() > 0) {
    text = title;
  } else if (artist.length() > 0) {
    text = artist;
  } else {
    gNowPlayingLastError = "empty_song_fields";
    return;
  }

  const String normalized = toDisplayEncoding(text);
  if (normalized.length() == 0) {
    gNowPlayingLastError = "normalized_empty";
    return;
  }

  gNowPlayingLastError = "";
  gNowPlayingLastSuccessMs = millis();
  if (normalized != gNowPlayingMessage && normalized != gNowPlayingPendingMessage) {
    gNowPlayingPendingMessage = normalized;
    gNowPlayingHasPendingUpdate = true;
    Serial.printf("[OK] Now playing (queued): %s\n", text.c_str());
  }
}

bool connectWiFiSta() {
  String ssid = readSavedWifiSsid();
  String password = readSavedWifiPassword();

  if (ssid.length() == 0) {
    ssid = WIFI_SSID;
    password = WIFI_PASSWORD;
  }

  if (ssid.length() == 0) {
    return false;
  }

  MDNS.end();
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  WiFi.begin(ssid.c_str(), password.c_str());

  Serial.printf("[INFO] Connecting to Wi-Fi SSID: %s\n", ssid.c_str());
  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - start) < kWifiConnectTimeoutMs) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WARN] Wi-Fi connection failed. Switching to AP mode.");
    WiFi.disconnect(true, true);
    return false;
  }

  gIsApMode = false;
  Serial.println("[OK] Wi-Fi connected (STA mode).");
  Serial.printf("[OK] STA IP: %s\n", WiFi.localIP().toString().c_str());
  applyTimeSyncConfig();

  if (MDNS.begin(kMdnsHost)) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[OK] mDNS: http://%s.local\n", kMdnsHost);
  } else {
    Serial.println("[WARN] mDNS start failed.");
  }

  refreshDisplayMessage();
  return true;
}

void setupNetwork() {
  if (readSavedWifiSsid().length() == 0) {
    Serial.println("[INFO] No saved Wi-Fi in NVS. Starting AP for first-time setup.");
    setupWiFiAp();
    return;
  }

  if (!connectWiFiSta()) {
    setupWiFiAp();
  }
}

void loadPersistedSettings() {
  gBrightness = gPreferences.getUChar(kPrefKeyBrightness, 5);
  gBrightness = static_cast<uint8_t>(constrain(gBrightness, kBrightnessMin, kBrightnessMax));
  gScrollSpeed = gPreferences.getInt(kPrefKeySpeed, 150);
  gScrollSpeed = constrain(gScrollSpeed, kSpeedMin, kSpeedMax);
  gNowPlayingEnabled = gPreferences.getBool(kPrefKeyNowPlaying, false);
  gClockEnabled = gPreferences.getBool(kPrefKeyClockEnabled, false);
  gGmtOffsetSeconds = gPreferences.getLong(kPrefKeyGmtOffsetSeconds, kDefaultGmtOffsetSeconds);
  gGmtOffsetSeconds = constrain(gGmtOffsetSeconds, static_cast<long>(-12 * 3600), static_cast<long>(14 * 3600));
  if (gClockEnabled) {
    gNowPlayingEnabled = false;
  }

  gDisplay.setIntensity(gBrightness);

  const String saved = gPreferences.getString(kPrefKeyPhrases, "");
  loadPhrases(saved);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);

  gDisplay.begin();
  registerCustomChars();

  if (!gPreferences.begin("leddisplay", false)) {
    Serial.println("[FAIL] Could not open preferences namespace.");
  }

  loadPersistedSettings();
  setupNetwork();

  gServer.on("/", HTTP_GET, handleRoot);
  gServer.on("/set", HTTP_POST, handleSet);
  gServer.on("/api/state", HTTP_GET, handleState);
  gServer.on("/api/diag", HTTP_GET, handleDiag);
  gServer.begin();

  Serial.println("[OK] HTTP server started.");
}

void loop() {
  gServer.handleClient();

  if (gClockEnabled) {
    tickClockDisplay(false);
    return;
  }

  if (gInInterCyclePause) {
    if (!gPauseNowPlayingChecked) {
      tickNowPlaying();
      gPauseNowPlayingChecked = true;
    }

    if (static_cast<long>(millis() - gInterCyclePauseUntilMs) >= 0) {
      if (!applyPendingNowPlayingOnScrollBoundary()) {
        startScrollMessage();
      }
    }
    return;
  }

  if (gDisplay.displayAnimate()) {
    beginInterCyclePause();
  }
}
