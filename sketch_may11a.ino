#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include <HardwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// =========================
// OLED
// =========================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// =========================
// Buzzer
// =========================
#define BUZZER_PIN 18
#define BUZZER_ACTIVE_HIGH true   // 如果你的蜂鸣器低电平触发，改成 false

// =========================
// DFPlayer
// =========================
// 如果你板子的 RX2/TX2 不是 16/17，请改这里
#define DFPLAYER_RX 16   // ESP32 RX <- DFPlayer TX
#define DFPLAYER_TX 17   // ESP32 TX -> DFPlayer RX

HardwareSerial dfSerial(2);
DFRobotDFPlayerMini dfPlayer;
bool dfPlayerReady = false;

// =========================
// BLE UUID
// =========================
#define SERVICE_UUID      "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"

// =========================
// Global State
// =========================
String currentState = "IDLE";
String currentMedicineName = "";
String currentMedicineCode = "";

bool isConnected = false;
bool buzzerToggle = false;
unsigned long lastBeepTime = 0;

// OLED scrolling
String currentDisplayLine = "";
int scrollIndex = 0;
unsigned long lastScrollTime = 0;
const unsigned long scrollInterval = 250;  // 越小滚动越快

// =========================
// Helper: Buzzer
// =========================
void buzzerOn() {
  digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_HIGH ? HIGH : LOW);
}

void buzzerOff() {
  digitalWrite(BUZZER_PIN, BUZZER_ACTIVE_HIGH ? LOW : HIGH);
}

// =========================
// Helper: DFPlayer
// =========================
void playTrack(int trackNum) {
  if (!dfPlayerReady) {
    Serial.println("DFPlayer not ready");
    return;
  }

  dfPlayer.stop();
  delay(200);
  dfPlayer.volume(20);   // 0~30
  delay(100);
  dfPlayer.play(trackNum);

  Serial.print("Play track: ");
  Serial.println(trackNum);
}

void stopTrack() {
  if (!dfPlayerReady) return;
  dfPlayer.stop();
  Serial.println("DFPlayer stopped");
}

// =========================
// Helper: OLED text
// =========================
String trimForOLED(String s, int maxLen) {
  s.trim();
  if (s.length() <= maxLen) return s;
  return s.substring(0, maxLen);
}

void showMessage(const String &stateLine, const String &medicineLine) {
  currentDisplayLine = medicineLine;
  scrollIndex = 0;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Smart Medicine Box");

  display.setTextSize(2);
  display.setCursor(0, 16);
  display.println(trimForOLED(stateLine, 10));

  display.setTextSize(1);
  display.setCursor(0, 48);

  if (currentDisplayLine.length() <= 20) {
    display.println(currentDisplayLine);
  } else {
    display.println(currentDisplayLine.substring(0, 20));
  }

  display.display();
}

void updateScrollingText() {
  if (currentDisplayLine.length() <= 20) return;

  unsigned long now = millis();
  if (now - lastScrollTime < scrollInterval) return;

  lastScrollTime = now;
  scrollIndex++;

  String padded = currentDisplayLine + "   " + currentDisplayLine;

  if (scrollIndex > currentDisplayLine.length() + 2) {
    scrollIndex = 0;
  }

  String visibleText = padded.substring(scrollIndex, scrollIndex + 20);

  display.fillRect(0, 48, 128, 16, SSD1306_BLACK);
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 48);
  display.println(visibleText);
  display.display();
}

// =========================
// Parse helpers
// =========================
String getPart(String data, int index) {
  int start = 0;
  int count = 0;

  for (int i = 0; i <= data.length(); i++) {
    if (i == data.length() || data.charAt(i) == '|') {
      if (count == index) {
        return data.substring(start, i);
      }
      count++;
      start = i + 1;
    }
  }
  return "";
}

// =========================
// Command handler
// 协议示例：
// ADD|MED1|Ibuprofen
// ADD|MED2|VitaminC
// DELETE|MED1|Ibuprofen
// REMIND|MED1|Ibuprofen
// EXPIRED|MED1|Ibuprofen
// STOP||
// =========================
void handleCommand(String raw) {
  raw.trim();

  String cmd = getPart(raw, 0);
  String medCode = getPart(raw, 1);
  String medName = getPart(raw, 2);

  cmd.trim();
  medCode.trim();
  medName.trim();

  cmd.toUpperCase();
  medCode.toUpperCase();

  currentMedicineCode = medCode;
  currentMedicineName = medName;

  Serial.print("Received raw: ");
  Serial.println(raw);
  Serial.print("CMD: ");
  Serial.println(cmd);
  Serial.print("CODE: ");
  Serial.println(medCode);
  Serial.print("NAME: ");
  Serial.println(medName);

  if (cmd == "ADD") {
    currentState = "ADD";
    buzzerOff();
    showMessage("ADDED", medName.length() ? medName : "Medicine added");

    // 先播通用录入成功
    playTrack(1);   // 0001.mp3
    delay(1800);

    // 再播具体药品
    if (medCode == "MED1") {
      playTrack(2); // 0002.mp3
    } else if (medCode == "MED2") {
      playTrack(3); // 0003.mp3
    }
  }
  else if (cmd == "DELETE") {
    currentState = "DELETE";
    buzzerOff();
    showMessage("DELETED", medName.length() ? medName : "Medicine deleted");
    playTrack(4);   // 0004.mp3
  }
  else if (cmd == "REMIND") {
    currentState = "REMIND";
    buzzerOff();
    showMessage("TAKE MED", medName.length() ? medName : "Time to take");
    playTrack(7);   // 0007.mp3
  }
  else if (cmd == "EXPIRED") {
    currentState = "EXPIRED";
    showMessage("EXPIRED", medName.length() ? medName : "Medicine expired");
    playTrack(6);   // 0006.mp3
  }
  else if (cmd == "STOP") {
    currentState = "STOP";
    buzzerOff();
    showMessage("STOPPED", medName.length() ? medName : "Alert stopped");
    stopTrack();
  }
  else {
    currentState = "UNKNOWN";
    buzzerOff();
    showMessage("UNKNOWN", cmd);
  }
}

// =========================
// BLE Callbacks
// =========================
class MyServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* pServer) override {
    isConnected = true;
    Serial.println("BLE connected");
    showMessage("CONNECTED", "Mini program linked");
  }

  void onDisconnect(BLEServer* pServer) override {
    isConnected = false;
    Serial.println("BLE disconnected");

    currentState = "IDLE";
    currentMedicineCode = "";
    currentMedicineName = "";

    buzzerOff();
    stopTrack();
    showMessage("WAITING", "BLE disconnected");

    BLEDevice::startAdvertising();
  }
};

class MyCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    String cmd = pCharacteristic->getValue();
    if (cmd.length() == 0) return;
    handleCommand(cmd);
  }
};

// =========================
// Setup
// =========================
void setup() {
  Serial.begin(115200);
  delay(1000);

  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  buzzerOff();

  // OLED
  Wire.begin(21, 22);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED init failed");
    while (true) delay(1000);
  }
  showMessage("BOOTING", "Please wait");

  // DFPlayer
  dfSerial.begin(9600, SERIAL_8N1, DFPLAYER_RX, DFPLAYER_TX);
  Serial.println("DFPlayer test start");

  if (dfPlayer.begin(dfSerial)) {
    dfPlayerReady = true;
    Serial.println("DFPlayer online");
    dfPlayer.volume(20);
  } else {
    dfPlayerReady = false;
    Serial.println("DFPlayer not found");
  }

  // BLE
  BLEDevice::init("MedicineBox");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_RX,
    BLECharacteristic::PROPERTY_WRITE
  );
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->start();

  Serial.println("BLE advertising started");
  Serial.println("Device name: MedicineBox");

  showMessage("WAITING", "Scan MedicineBox");
}

// =========================
// Loop
// =========================
void loop() {
  // EXPIRED 状态下持续蜂鸣
  if (currentState == "EXPIRED") {
    unsigned long now = millis();
    if (now - lastBeepTime >= 500) {
      lastBeepTime = now;
      buzzerToggle = !buzzerToggle;
      if (buzzerToggle) buzzerOn();
      else buzzerOff();
    }
  } else {
    buzzerOff();
  }

  // 药品名滚动显示
  updateScrollingText();
}