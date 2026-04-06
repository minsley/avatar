#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include "config.h"

// Defined in main.cpp
extern void setFingerPct(uint8_t idx, uint8_t pct);
extern void setServo(uint8_t idx, uint16_t us);
extern void allToSlack();
extern uint16_t getServoUs(uint8_t idx);
extern bool isWatchdogTripped();
extern uint32_t getUptime();
extern ServoConfig cfg[NUM_SERVOS];

// Defined in wifi_udp.h
extern bool isWifiConnected();
extern String getLocalIP();
extern uint16_t getUdpHz();
extern uint8_t getConnectedClients();

static WebServer webServer(WEB_PORT);

// ── Embedded HTML page ──────────────────────────────────────────────────────

static const char PAGE_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Avatar Hand</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:monospace;background:#1a1a2e;color:#e0e0e0;padding:12px;max-width:480px;margin:0 auto}
h1{font-size:1.2em;margin-bottom:8px;color:#0ff}
.status{background:#16213e;padding:8px;border-radius:4px;margin-bottom:12px;font-size:0.85em}
.status span{display:inline-block;margin-right:12px}
.servo{margin-bottom:6px}
.servo label{display:inline-block;width:50px;font-weight:bold}
.servo input[type=range]{width:calc(100% - 160px);vertical-align:middle}
.servo .val{display:inline-block;width:90px;text-align:right;font-size:0.85em;color:#888}
button{background:#0a3d62;color:#fff;border:none;padding:8px 16px;border-radius:4px;cursor:pointer;margin:4px}
button:active{background:#3c6382}
.bar{height:6px;background:#333;border-radius:3px;margin-top:2px}
.bar div{height:100%;background:#0ff;border-radius:3px;transition:width .15s}
</style>
</head><body>
<h1>Avatar Hand</h1>
<div class="status" id="st">loading...</div>
<div id="servos"></div>
<div style="margin-top:10px">
<button onclick="post('/slack')">Slack All</button>
<button onclick="post('/grasp?pct=0')">Open</button>
<button onclick="post('/grasp?pct=100')">Close</button>
</div>
<script>
const names=["thumb","index","middle","ring","pinky","wrist"];
const el=document.getElementById("servos");
names.forEach((n,i)=>{
  el.innerHTML+=`<div class="servo"><label>${n}</label>`+
    `<input type="range" min="0" max="100" value="50" id="s${i}" `+
    `oninput="sv(${i},this.value)">`+
    `<span class="val" id="v${i}">--</span>`+
    `<div class="bar"><div id="b${i}" style="width:50%"></div></div></div>`;
});
function sv(id,pct){fetch("/servo?id="+id+"&pct="+pct,{method:"POST"})}
function post(url){fetch(url,{method:"POST"})}
function poll(){
  fetch("/status").then(r=>r.json()).then(d=>{
    let s=document.getElementById("st");
    s.innerHTML=`<span>IP: ${d.ip}</span>`+
      `<span>Clients: ${d.clients}</span>`+
      `<span>UDP: ${d.udp_hz} Hz</span>`+
      `<span>WD: ${d.watchdog?"TRIP":"OK"}</span>`+
      `<span>Up: ${Math.floor(d.uptime/1000)}s</span>`;
    d.servos.forEach((sv,i)=>{
      document.getElementById("v"+i).textContent=sv.us+"us "+sv.pct+"%";
      document.getElementById("b"+i).style.width=sv.pct+"%";
    });
  }).catch(()=>{});
}
setInterval(poll,500);
poll();
</script>
</body></html>)rawliteral";

// ── Handlers ────────────────────────────────────────────────────────────────

void handleRoot() {
    webServer.send_P(200, "text/html", PAGE_HTML);
}

void handleStatus() {
    String json = "{\"wifi\":\"";
#ifdef WIFI_AP_MODE
    json += "ap";
#else
    json += isWifiConnected() ? "connected" : "disconnected";
#endif
    json += "\",\"ip\":\"";
    json += getLocalIP();
    json += "\",\"clients\":";
    json += String(getConnectedClients());
    json += ",\"udp_hz\":";
    json += String(getUdpHz());
    json += ",\"uptime\":";
    json += String(getUptime());
    json += ",\"watchdog\":";
    json += isWatchdogTripped() ? "true" : "false";
    json += ",\"servos\":[";
    for (uint8_t i = 0; i < NUM_SERVOS; i++) {
        if (i > 0) json += ",";
        uint16_t us = getServoUs(i);
        uint16_t lo = min(cfg[i].minUs, cfg[i].maxUs);
        uint16_t hi = max(cfg[i].minUs, cfg[i].maxUs);
        int pct = (hi == lo) ? 0 : (int)((us - lo) * 100L / (hi - lo));
        json += "{\"name\":\"";
        json += cfg[i].name;
        json += "\",\"us\":";
        json += String(us);
        json += ",\"pct\":";
        json += String(constrain(pct, 0, 100));
        json += "}";
    }
    json += "]}";
    webServer.send(200, "application/json", json);
}

void handleServo() {
    if (!webServer.hasArg("id") || !webServer.hasArg("pct")) {
        webServer.send(400, "application/json", "{\"error\":\"need id and pct\"}");
        return;
    }
    int id = webServer.arg("id").toInt();
    int pct = webServer.arg("pct").toInt();
    if (id < 0 || id >= NUM_SERVOS) {
        webServer.send(400, "application/json", "{\"error\":\"id 0-5\"}");
        return;
    }
    setFingerPct(id, constrain(pct, 0, 100));
    webServer.send(200, "application/json", "{\"ok\":true}");
}

void handleGrasp() {
    int pct = webServer.hasArg("pct") ? webServer.arg("pct").toInt() : 0;
    pct = constrain(pct, 0, 100);
    for (uint8_t i = THUMB; i <= PINKY; i++)
        setFingerPct(i, pct);
    webServer.send(200, "application/json", "{\"ok\":true}");
}

void handleSlack() {
    allToSlack();
    webServer.send(200, "application/json", "{\"ok\":true}");
}

void handleCal() {
    if (!webServer.hasArg("id") || !webServer.hasArg("min") || !webServer.hasArg("max")) {
        webServer.send(400, "application/json", "{\"error\":\"need id, min, max\"}");
        return;
    }
    int id = webServer.arg("id").toInt();
    int minUs = webServer.arg("min").toInt();
    int maxUs = webServer.arg("max").toInt();
    if (id < 0 || id >= NUM_SERVOS || minUs < 500 || maxUs > 2500) {
        webServer.send(400, "application/json", "{\"error\":\"range\"}");
        return;
    }
    cfg[id].minUs = minUs;
    cfg[id].maxUs = maxUs;
    webServer.send(200, "application/json", "{\"ok\":true}");
}

// ── Setup & loop ────────────────────────────────────────────────────────────

void webServerSetup() {
    webServer.on("/", HTTP_GET, handleRoot);
    webServer.on("/status", HTTP_GET, handleStatus);
    webServer.on("/servo", HTTP_POST, handleServo);
    webServer.on("/grasp", HTTP_POST, handleGrasp);
    webServer.on("/slack", HTTP_POST, handleSlack);
    webServer.on("/cal", HTTP_POST, handleCal);
    webServer.begin();
    Serial.printf("[web] Server started on port %d\n", WEB_PORT);
}

void webServerLoop() {
    webServer.handleClient();
}
