#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <ESP32Servo.h>
#include <WiFi.h>
#include <WebServer.h>

// =====================================================
// PINES - Hugo
// =====================================================

#define RFID_SS_PIN    5
#define RFID_RST_PIN   4
#define RFID_SCK_PIN   18
#define RFID_MISO_PIN  19
#define RFID_MOSI_PIN  23

#define SERVO_PIN      25
#define IR_SENSOR_PIN  32
#define LED_GREEN      26
#define LED_RED        27
#define BUZZER_PIN     14

// =====================================================
// CONFIGURACIÓN - Hugo
// =====================================================

#define SERVO_CLOSED 0
#define SERVO_OPEN   90

#define IR_DETECTED_LEVEL LOW

const int TOTAL_SLOTS = 4;

const char* AP_SSID = "SmartParking_ESP32";
const char* AP_PASS = "12345678";

const unsigned long RFID_COOLDOWN_MS = 1600;

const int MAX_ENTRIES = 10;
const int MAX_EVENTS = 12;

// =====================================================
// OBJETOS - Hugo y Edgar
// =====================================================

MFRC522 rfid(RFID_SS_PIN, RFID_RST_PIN);
Servo barrierServo;
WebServer server(80);

SemaphoreHandle_t stateMutex;

// =====================================================
// ESTADO COMPARTIDO - Edgar
// =====================================================

String authorizedUID = "";
bool authorizedUIDLearned = false;

bool gateOpen = false;
bool waitingForCarToPass = false;

int carsInside = 0;
int deniedAccessCount = 0;

String lastUID = "-";
String lastEvent = "Sistema iniciado";
String gateStatus = "Cerrada";

unsigned long lastRFIDReadMs = 0;

bool buzzerActive = false;
unsigned long buzzerStopAt = 0;

struct EntryRecord {
  String uid;
  String time;
};

EntryRecord entries[MAX_ENTRIES];
int entryCount = 0;

String events[MAX_EVENTS];
int eventIndex = 0;

// =====================================================
// PÁGINA WEB - Edgar
// =====================================================

const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="UTF-8">
<title>Smart Parking ESP32</title>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
*{box-sizing:border-box}
body{margin:0;font-family:Arial,Helvetica,sans-serif;background:linear-gradient(135deg,#0f172a,#111827,#1e1b4b);color:#f9fafb;min-height:100vh;padding:24px}
h1{text-align:center;margin-bottom:8px;font-size:34px;color:#38bdf8}
.subtitle{text-align:center;color:#cbd5e1;margin-bottom:28px}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(220px,1fr));gap:18px;max-width:1000px;margin:0 auto}
.card{background:rgba(15,23,42,.88);border:1px solid rgba(148,163,184,.25);border-radius:20px;padding:22px;box-shadow:0 20px 45px rgba(0,0,0,.35)}
.card h2{margin-top:0;color:#e5e7eb;font-size:18px}
.value{font-size:44px;font-weight:bold;margin-top:8px}
.green{color:#22c55e}.red{color:#ef4444}.blue{color:#38bdf8}.yellow{color:#facc15}
.wide{max-width:1000px;margin:18px auto}
button{border:none;border-radius:14px;padding:14px 20px;margin:8px 8px 0 0;font-size:16px;font-weight:bold;cursor:pointer;color:white;background:#2563eb}
button:hover{background:#1d4ed8}.danger{background:#dc2626}.danger:hover{background:#b91c1c}.success{background:#16a34a}.success:hover{background:#15803d}
table{width:100%;border-collapse:collapse;margin-top:12px;border-radius:12px;overflow:hidden}
th,td{padding:10px;border-bottom:1px solid rgba(148,163,184,.2);text-align:left;font-size:14px}
th{color:#93c5fd;background:rgba(30,41,59,.9)}
.log{font-family:Consolas,monospace;background:rgba(2,6,23,.7);padding:14px;border-radius:12px;min-height:160px;line-height:1.5;font-size:14px;color:#e2e8f0}
.footer{text-align:center;margin-top:24px;color:#94a3b8;font-size:13px}
</style>
</head>
<body>
<h1>Smart Parking ESP32</h1>
<div class="subtitle">Control de acceso RFID, barrera automática y registro web</div>

<div class="grid">
  <div class="card"><h2>Coches dentro</h2><div id="carsInside" class="value blue">--</div></div>
  <div class="card"><h2>Plazas libres</h2><div id="freeSlots" class="value green">--</div></div>
  <div class="card"><h2>Accesos denegados</h2><div id="denied" class="value red">--</div></div>
  <div class="card"><h2>Estado barrera</h2><div id="gate" class="value yellow">--</div></div>
</div>

<div class="card wide">
  <h2>Último evento</h2>
  <p><b>Último UID:</b> <span id="lastUID">--</span></p>
  <p><b>Evento:</b> <span id="lastEvent">--</span></p>
  <button class="success" onclick="registerExit()">Registrar salida</button>
  <button class="danger" onclick="resetParking()">Reset parking</button>
</div>

<div class="card wide">
  <h2>Registro de entradas</h2>
  <table>
    <thead><tr><th>#</th><th>UID</th><th>Hora entrada</th></tr></thead>
    <tbody id="entriesTable"></tbody>
  </table>
</div>

<div class="card wide">
  <h2>Historial de eventos</h2>
  <div id="events" class="log">Cargando...</div>
</div>

<div class="footer">ESP32 · RFID RC522 · Servo SG90 · Sensor IR · WebServer · FreeRTOS Dual Core</div>

<script>
async function updateData(){
  try{
    const res=await fetch('/data');
    const data=await res.json();

    document.getElementById('carsInside').innerText=data.carsInside+'/'+data.totalSlots;
    document.getElementById('freeSlots').innerText=data.freeSlots;
    document.getElementById('denied').innerText=data.deniedAccess;
    document.getElementById('gate').innerText=data.gate;
    document.getElementById('lastUID').innerText=data.lastUID;
    document.getElementById('lastEvent').innerText=data.lastEvent;

    const gateEl=document.getElementById('gate');
    gateEl.className=(data.gate==='Abierta')?'value green':'value red';

    let entriesHTML='';
    data.entries.forEach((e,i)=>{
      entriesHTML+='<tr><td>'+(i+1)+'</td><td>'+e.uid+'</td><td>'+e.time+'</td></tr>';
    });
    if(entriesHTML==='') entriesHTML='<tr><td colspan="3">Todavía no hay entradas registradas</td></tr>';
    document.getElementById('entriesTable').innerHTML=entriesHTML;

    let eventsHTML='';
    data.events.forEach(e=>{if(e.length>0)eventsHTML+=e+'<br>';});
    document.getElementById('events').innerHTML=eventsHTML || 'Sin eventos todavía';
  }catch(e){console.log(e);}
}

async function registerExit(){
  await fetch('/exit');
  updateData();
}

async function resetParking(){
  await fetch('/reset');
  updateData();
}

setInterval(updateData,1000);
window.onload=updateData;
</script>
</body>
</html>
)rawliteral";

// =====================================================
// FUNCIONES DE ESTADO - Edgar
// =====================================================

void lockState() {
  xSemaphoreTake(stateMutex, portMAX_DELAY);
}

void unlockState() {
  xSemaphoreGive(stateMutex);
}

String getTimeString() {
  unsigned long totalSeconds = millis() / 1000;
  unsigned long minutes = totalSeconds / 60;
  unsigned long seconds = totalSeconds % 60;

  String t = "";
  if (minutes < 10) t += "0";
  t += String(minutes);
  t += ":";
  if (seconds < 10) t += "0";
  t += String(seconds);
  return t;
}

void addEventLocked(const String& text) {
  String eventText = getTimeString() + " - " + text;
  events[eventIndex] = eventText;
  eventIndex = (eventIndex + 1) % MAX_EVENTS;
  lastEvent = text;
}

void addEvent(const String& text) {
  lockState();
  addEventLocked(text);
  unlockState();

  Serial.print("[EVENTO] ");
  Serial.println(text);
}

void addEntryLocked(const String& uid) {
  if (entryCount < MAX_ENTRIES) {
    entries[entryCount].uid = uid;
    entries[entryCount].time = getTimeString();
    entryCount++;
    return;
  }

  for (int i = 1; i < MAX_ENTRIES; i++) {
    entries[i - 1] = entries[i];
  }

  entries[MAX_ENTRIES - 1].uid = uid;
  entries[MAX_ENTRIES - 1].time = getTimeString();
}

// =====================================================
// RFID - Hugo
// =====================================================

String getUIDString() {
  String uid = "";

  for (byte i = 0; i < rfid.uid.size; i++) {
    if (rfid.uid.uidByte[i] < 0x10) uid += "0";
    uid += String(rfid.uid.uidByte[i], HEX);
    if (i < rfid.uid.size - 1) uid += ":";
  }

  uid.toUpperCase();
  return uid;
}

void finishRFIDRead() {
  rfid.PICC_HaltA();
  rfid.PCD_StopCrypto1();
}

void resetRFIDReader() {
  rfid.PCD_Reset();
  delay(40);
  rfid.PCD_Init();
  delay(40);
  rfid.PCD_AntennaOn();
}

// =====================================================
// ACTUADORES - Hugo
// =====================================================

void setGreen() {
  digitalWrite(LED_GREEN, HIGH);
  digitalWrite(LED_RED, LOW);
}

void setRed() {
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);
}

void startBuzzer(unsigned long durationMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  buzzerActive = true;
  buzzerStopAt = millis() + durationMs;
}

void updateBuzzer() {
  if (buzzerActive && millis() >= buzzerStopAt) {
    digitalWrite(BUZZER_PIN, LOW);
    buzzerActive = false;
  }
}

void feedbackAccessGranted() {
  setGreen();
  startBuzzer(180);
}

void feedbackAccessDenied() {
  setRed();
  startBuzzer(1400);
}

// =====================================================
// BARRERA - Hugo
// =====================================================

bool isGateOpen() {
  lockState();
  bool result = gateOpen;
  unlockState();
  return result;
}

void openGate() {
  lockState();
  gateOpen = true;
  waitingForCarToPass = true;
  gateStatus = "Abierta";
  addEventLocked("Barrera abierta. Esperando paso por IR");
  unlockState();

  feedbackAccessGranted();
  barrierServo.write(SERVO_OPEN);

  Serial.println("Barrera abierta a 90 grados.");
}

void closeGateAndConfirmEntry() {
  barrierServo.write(SERVO_CLOSED);
  setRed();

  lockState();

  gateOpen = false;
  waitingForCarToPass = false;
  gateStatus = "Cerrada";

  if (carsInside < TOTAL_SLOTS) {
    carsInside++;
    addEntryLocked(lastUID);
    addEventLocked("Entrada registrada UID " + lastUID);
  } else {
    addEventLocked("Error: parking ya lleno al cerrar");
  }

  unlockState();

  Serial.println("Barrera cerrada. Entrada registrada.");
  resetRFIDReader();
}

// =====================================================
// LÓGICA PARKING - CORE 1 - Hugo
// =====================================================

void handleRFID() {
  if (isGateOpen()) return;
  if (!rfid.PICC_IsNewCardPresent()) return;
  if (!rfid.PICC_ReadCardSerial()) return;

  if (millis() - lastRFIDReadMs < RFID_COOLDOWN_MS) {
    finishRFIDRead();
    return;
  }

  lastRFIDReadMs = millis();

  String currentUID = getUIDString();

  Serial.println();
  Serial.print("UID detectado: ");
  Serial.println(currentUID);

  bool shouldOpen = false;
  bool shouldDeny = false;
  bool shouldLearn = false;

  lockState();

  lastUID = currentUID;

  if (!authorizedUIDLearned) {
    authorizedUID = currentUID;
    authorizedUIDLearned = true;
    shouldLearn = true;
    addEventLocked("UID aprendido como autorizado: " + currentUID);
  }
  else if (currentUID != authorizedUID) {
    deniedAccessCount++;
    shouldDeny = true;
    addEventLocked("Acceso denegado UID " + currentUID);
  }
  else if (carsInside >= TOTAL_SLOTS) {
    deniedAccessCount++;
    shouldDeny = true;
    addEventLocked("Acceso bloqueado: parking lleno");
  }
  else {
    shouldOpen = true;
    addEventLocked("Acceso autorizado UID " + currentUID);
  }

  unlockState();

  finishRFIDRead();
  resetRFIDReader();

  if (shouldLearn) {
    Serial.println("Este UID queda guardado como autorizado.");
    Serial.println("Retira la tarjeta y vuelve a acercarla para abrir.");
    setGreen();
    startBuzzer(250);
    return;
  }

  if (shouldDeny) {
    Serial.println("Acceso denegado. Barrera no se abre.");
    feedbackAccessDenied();
    return;
  }

  if (shouldOpen) {
    Serial.println("UID valido. Abriendo barrera.");
    openGate();
  }
}

void handleIRSensor() {
  lockState();
  bool shouldCheckIR = gateOpen && waitingForCarToPass;
  unlockState();

  if (!shouldCheckIR) return;

  if (digitalRead(IR_SENSOR_PIN) == IR_DETECTED_LEVEL) {
    delay(120);

    if (digitalRead(IR_SENSOR_PIN) == IR_DETECTED_LEVEL) {
      Serial.println("Sensor IR detecta coche. Cerrando barrera...");
      closeGateAndConfirmEntry();
    }
  }
}

// =====================================================
// WEB - CORE 0 - Edgar
// =====================================================

void handleRoot() {
  server.send(200, "text/html", HTML_PAGE);
}

void handleData() {
  lockState();

  int freeSlots = TOTAL_SLOTS - carsInside;
  if (freeSlots < 0) freeSlots = 0;

  String json = "{";
  json += "\"carsInside\":" + String(carsInside) + ",";
  json += "\"totalSlots\":" + String(TOTAL_SLOTS) + ",";
  json += "\"freeSlots\":" + String(freeSlots) + ",";
  json += "\"deniedAccess\":" + String(deniedAccessCount) + ",";
  json += "\"gate\":\"" + gateStatus + "\",";
  json += "\"lastUID\":\"" + lastUID + "\",";
  json += "\"lastEvent\":\"" + lastEvent + "\",";

  json += "\"entries\":[";
  for (int i = 0; i < entryCount; i++) {
    json += "{\"uid\":\"" + entries[i].uid + "\",\"time\":\"" + entries[i].time + "\"}";
    if (i < entryCount - 1) json += ",";
  }
  json += "],";

  json += "\"events\":[";
  for (int i = 0; i < MAX_EVENTS; i++) {
    int idx = (eventIndex + i) % MAX_EVENTS;
    json += "\"" + events[idx] + "\"";
    if (i < MAX_EVENTS - 1) json += ",";
  }
  json += "]}";

  unlockState();

  server.send(200, "application/json", json);
}

void handleExit() {
  lockState();

  if (carsInside > 0) {
    carsInside--;
    addEventLocked("Salida registrada desde web");
  } else {
    addEventLocked("Salida ignorada: parking vacio");
  }

  unlockState();

  server.send(200, "text/plain", "OK");
}

void handleReset() {
  lockState();

  carsInside = 0;
  deniedAccessCount = 0;
  entryCount = 0;
  eventIndex = 0;
  lastUID = "-";
  lastEvent = "Parking reiniciado";
  gateStatus = gateOpen ? "Abierta" : "Cerrada";

  for (int i = 0; i < MAX_ENTRIES; i++) {
    entries[i].uid = "";
    entries[i].time = "";
  }

  for (int i = 0; i < MAX_EVENTS; i++) {
    events[i] = "";
  }

  addEventLocked("Parking reiniciado desde web");

  unlockState();

  server.send(200, "text/plain", "OK");
}

void setupWeb() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASS);

  Serial.println();
  Serial.println("WiFi AP creado");
  Serial.print("SSID: ");
  Serial.println(AP_SSID);
  Serial.print("Password: ");
  Serial.println(AP_PASS);
  Serial.print("IP: ");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/exit", handleExit);
  server.on("/reset", handleReset);
  server.begin();

  Serial.println("Servidor web iniciado");
}

// =====================================================
// TAREAS FREERTOS DUAL CORE - Edgar
// =====================================================

void taskParkingCore1(void* parameter) {
  Serial.print("Task Parking ejecutandose en core ");
  Serial.println(xPortGetCoreID());

  for (;;) {
    handleRFID();
    handleIRSensor();
    updateBuzzer();

    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void taskWebCore0(void* parameter) {
  Serial.print("Task Web ejecutandose en core ");
  Serial.println(xPortGetCoreID());

  for (;;) {
    server.handleClient();

    vTaskDelay(pdMS_TO_TICKS(2));
  }
}

// =====================================================
// SETUP - Edgar y Hugo
// =====================================================

void setup() {
  Serial.begin(115200);
  delay(700);

  Serial.println();
  Serial.println("======================================");
  Serial.println(" SMART PARKING ESP32 - DUAL CORE");
  Serial.println("======================================");

  stateMutex = xSemaphoreCreateMutex();

  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(IR_SENSOR_PIN, INPUT);

  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_RED, HIGH);
  digitalWrite(BUZZER_PIN, LOW);

  barrierServo.setPeriodHertz(50);
  barrierServo.attach(SERVO_PIN, 500, 2400);
  barrierServo.write(SERVO_CLOSED);

  gateOpen = false;
  gateStatus = "Cerrada";

  SPI.begin(RFID_SCK_PIN, RFID_MISO_PIN, RFID_MOSI_PIN, RFID_SS_PIN);
  resetRFIDReader();

  for (int i = 0; i < MAX_EVENTS; i++) {
    events[i] = "";
  }

  addEvent("Sistema iniciado");

  setupWeb();

  xTaskCreatePinnedToCore(
    taskParkingCore1,
    "ParkingTask",
    8192,
    NULL,
    2,
    NULL,
    1
  );

  xTaskCreatePinnedToCore(
    taskWebCore0,
    "WebTask",
    8192,
    NULL,
    1,
    NULL,
    0
  );

  Serial.println();
  Serial.println("INSTRUCCIONES:");
  Serial.println("1) Conectate al WiFi SmartParking_ESP32");
  Serial.println("2) Password: 12345678");
  Serial.println("3) Abre http://192.168.4.1");
  Serial.println("4) La primera tarjeta RFID leida sera la autorizada.");
  Serial.println("5) Retirala y vuelve a acercarla para abrir la barrera.");
  Serial.println("6) El sensor IR cerrara la barrera y registrara la entrada.");
}

// =====================================================
// LOOP VACIO - Hugo
// =====================================================

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));
}