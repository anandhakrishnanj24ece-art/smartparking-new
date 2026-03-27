```cpp
#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ---------------- WiFi ----------------
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

// ---------------- Pins ----------------
#define IR_ENTRY 14
#define IR_EXIT 27
#define SERVO_PIN 26
#define GREEN_LED 12
#define RED_LED 13

// ---------------- Objects ----------------
WebServer server(80);
LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo barrierServo;

// ---------------- Variables ----------------
int totalSlots = 4;
int availableSlots = 4;

String gateStatus = "Closed";

int flagEntry = 0;
int flagExit = 0;

// ---------------- HTML PAGE ----------------
String getHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<title>Smart Parking</title>
<meta name="viewport" content="width=device-width, initial-scale=1">
<style>
body { font-family: Arial; text-align:center; background:#111; color:white; }
.slot { padding:20px; margin:10px; display:inline-block; border-radius:10px; }
.free { background:green; }
.occupied { background:red; }
</style>
</head>
<body>

<h1>Smart Parking System</h1>
<h2 id="available">Loading...</h2>
<h3 id="gate">Gate</h3>

<div id="slots"></div>

<script>
async function updateData(){
  const res = await fetch('/data');
  const data = await res.json();

  document.getElementById("available").innerText =
    data.available + " Slots Available";

  document.getElementById("gate").innerText =
    "Gate: " + data.gate;

  let html = "";
  for(let i=1;i<=)"rawliteral";

  html += String(totalSlots);

  html += R"rawliteral(;i++){
    if(data.occupied_slots.includes(i)){
      html += "<div class='slot occupied'>Slot "+i+"</div>";
    } else {
      html += "<div class='slot free'>Slot "+i+"</div>";
    }
  }

  document.getElementById("slots").innerHTML = html;
}

setInterval(updateData,2000);
updateData();
</script>

</body>
</html>
)rawliteral";

  return html;
}

// ---------------- JSON DATA (STEP 10 FIXED) ----------------
void handleData() {

  int occupied = totalSlots - availableSlots;

  String occupiedSlots = "[";
  for (int i = 1; i <= totalSlots; i++) {
    if (i <= occupied) {
      occupiedSlots += String(i);
      if (i < occupied) occupiedSlots += ",";
    }
  }
  occupiedSlots += "]";

  String json = "{";
  json += "\"available\":" + String(availableSlots) + ",";
  json += "\"occupied\":" + String(occupied) + ",";
  json += "\"gate\":\"" + gateStatus + "\",";
  json += "\"occupied_slots\":" + occupiedSlots;
  json += "}";

  server.send(200, "application/json", json);
}

// ---------------- LCD + LED ----------------
void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Available: ");
  lcd.print(availableSlots);

  lcd.setCursor(0, 1);
  lcd.print("Gate: ");
  lcd.print(gateStatus);

  if (availableSlots > 0) {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
  } else {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
  }
}

// ---------------- FULL MESSAGE ----------------
void showFullMessage() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Parking Full!");
  delay(2000);
  updateLCD();
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);

  pinMode(IR_ENTRY, INPUT);
  pinMode(IR_EXIT, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);

  barrierServo.attach(SERVO_PIN);
  barrierServo.write(90);

  lcd.begin();
  lcd.backlight();

  lcd.print("Connecting WiFi");

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  lcd.clear();
  lcd.print("Connected!");
  Serial.println(WiFi.localIP());

  updateLCD();

  server.on("/", []() {
    server.send(200, "text/html", getHTML());
  });

  server.on("/data", handleData);

  server.begin();
}

// ---------------- LOOP ----------------
void loop() {
  server.handleClient();

  // ENTRY
  if (digitalRead(IR_ENTRY) == LOW && flagEntry == 0) {
    flagEntry = 1;

    if (availableSlots > 0) {
      gateStatus = "Open";
      updateLCD();

      barrierServo.write(0);
      delay(2000);
      barrierServo.write(90);

      availableSlots--;
      gateStatus = "Closed";
      updateLCD();
    } else {
      showFullMessage();
    }
  }

  if (digitalRead(IR_ENTRY) == HIGH) {
    flagEntry = 0;
  }

  // EXIT
  if (digitalRead(IR_EXIT) == LOW && flagExit == 0) {
    flagExit = 1;

    if (availableSlots < totalSlots) {
      gateStatus = "Open";
      updateLCD();

      barrierServo.write(0);
      delay(2000);
      barrierServo.write(90);

      availableSlots++;
      gateStatus = "Closed";
      updateLCD();
    }
  }

  if (digitalRead(IR_EXIT) == HIGH) {
    flagExit = 0;
  }
}
```
