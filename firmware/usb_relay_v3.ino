#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <Preferences.h>

const int relayPins[4] = {2, 3, 4, 5};
const int rgbLedPin = 6;
const int buttonPin = 7;
const uint8_t BRIGHTNESS = 10;

// IDE ÍRD A SAJÁT MESTERJELSZAVADAT:
const String MASTER_PIN = "1234";

#define SERVICE_UUID     "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define RX_CHAR_UUID     "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define TX_CHAR_UUID     "beb5483e-36e1-4688-b7f5-ea07361b26a9"

BLEServer* pServer = NULL;
BLECharacteristic* pTxCharacteristic = NULL;
bool deviceConnected = false;
bool vaultUnlocked = false;

int failedAttempts = 0;
unsigned long lockoutEndTime = 0;
unsigned long ledAlertEndTime = 0;

bool relayStates[4] = {false, false, false, false};
unsigned long pulseEndTime[4] = {0, 0, 0, 0};

Preferences prefs;

void setLedColor(uint8_t r, uint8_t g, uint8_t b) {
  neopixelWrite(rgbLedPin, r, g, b);
}

void sendText(String msg) {
  if (!deviceConnected || pTxCharacteristic == NULL) return;
  pTxCharacteristic->setValue((uint8_t*)msg.c_str(), msg.length());
  pTxCharacteristic->notify();
}

void sendRelayStates() {
  String s = "S:";
  for (int i = 0; i < 4; i++) {
    s += relayStates[i] ? '1' : '0';
  }
  sendText(s);
}

void sendAllProjects() {
  if (!vaultUnlocked) return;
  prefs.begin("plc_vault_enc", true);
  String raw = prefs.getString("data", "");
  prefs.end();

  sendText("P_START");
  delay(20);
  if (raw.length() > 0) {
    int start = 0;
    while (start < raw.length()) {
      int end = raw.indexOf('\n', start);
      if (end == -1) end = raw.length();
      String line = raw.substring(start, end);
      if (line.length() > 0) {
        sendText("P:" + line);
        delay(20);
      }
      start = end + 1;
    }
  }
  sendText("P_END");
}

void addProject(String entry) {
  if (!vaultUnlocked) return;
  prefs.begin("plc_vault_enc", false);
  String raw = prefs.getString("data", "");
  if (raw.length() > 0 && !raw.endsWith("\n")) raw += "\n";
  raw += entry + "\n";
  prefs.putString("data", raw);
  prefs.end();
  sendAllProjects();
}

void deleteProject(int targetIndex) {
  if (!vaultUnlocked) return;
  prefs.begin("plc_vault_enc", false);
  String raw = prefs.getString("data", "");
  String newRaw = "";
  
  int start = 0;
  int idx = 0;
  while (start < raw.length()) {
    int end = raw.indexOf('\n', start);
    if (end == -1) end = raw.length();
    String line = raw.substring(start, end);
    if (line.length() > 0) {
      if (idx != targetIndex) {
        newRaw += line + "\n";
      }
      idx++;
    }
    start = end + 1;
  }
  prefs.putString("data", newRaw);
  prefs.end();
  sendAllProjects();
}

void setRelay(int index, bool state, unsigned long pulseMs = 0) {
  if (index < 0 || index >= 4) return;
  relayStates[index] = state;
  digitalWrite(relayPins[index], state ? HIGH : LOW);
  
  if (state && pulseMs > 0) {
    pulseEndTime[index] = millis() + pulseMs;
  } else {
    pulseEndTime[index] = 0;
  }
  sendRelayStates();
}

void allOff() {
  for (int i = 0; i < 4; i++) {
    relayStates[i] = false;
    pulseEndTime[i] = 0;
    digitalWrite(relayPins[i], LOW);
  }
  sendRelayStates();
}

class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) {
      deviceConnected = true;
      vaultUnlocked = false;
      ledAlertEndTime = 0;
      setLedColor(0, BRIGHTNESS, 0);
    };

    void onDisconnect(BLEServer* pServer) {
      deviceConnected = false;
      vaultUnlocked = false;
      ledAlertEndTime = 0;
      setLedColor(BRIGHTNESS, 0, 0);
      delay(500);
      setLedColor(0, 0, BRIGHTNESS);
      BLEDevice::startAdvertising();
    }
};

class MyCallbacks: public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic *pChar) {
      String rxValue = pChar->getValue().c_str();
      
      if (rxValue == "SYNC") {
        sendRelayStates();
        return;
      }
      if (rxValue == "OFF") {
        allOff();
        return;
      }
      if (rxValue.startsWith("AUTH:")) {
        unsigned long now = millis();
        if (lockoutEndTime > now) {
          unsigned long remSec = (lockoutEndTime - now) / 1000;
          setLedColor(BRIGHTNESS, 0, 0);
          ledAlertEndTime = now + 2000UL;
          sendText("AUTH_LOCK:" + String(remSec));
          return;
        }
        String pin = rxValue.substring(5);
        if (pin == MASTER_PIN) {
          failedAttempts = 0;
          lockoutEndTime = 0;
          ledAlertEndTime = 0;
          vaultUnlocked = true;
          setLedColor(0, BRIGHTNESS, 0);
          sendText("AUTH_OK");
          delay(20);
          sendAllProjects();
        } else {
          failedAttempts++;
          vaultUnlocked = false;
          setLedColor(BRIGHTNESS, 0, 0);
          
          if (failedAttempts >= 3) {
            lockoutEndTime = millis() + 300000UL;
            ledAlertEndTime = millis() + 5000UL;
            failedAttempts = 0;
            sendText("AUTH_LOCK:300");
          } else {
            ledAlertEndTime = millis() + 800UL;
            sendText("AUTH_FAIL:" + String(3 - failedAttempts));
          }
        }
        return;
      }
      if (rxValue.startsWith("ADD:")) {
        addProject(rxValue.substring(4));
        return;
      }
      if (rxValue.startsWith("DEL:")) {
        int idx = rxValue.substring(4).toInt();
        deleteProject(idx);
        return;
      }
      if (rxValue.length() >= 3 && rxValue[1] == ':') {
        int relayIndex = rxValue[0] - '1';
        char cmd = rxValue[2];
        if (cmd == '1') setRelay(relayIndex, true, 0);
        else if (cmd == '0') setRelay(relayIndex, false, 0);
        else if (cmd == 'P') setRelay(relayIndex, true, 500);
      }
    }
};

void setup() {
  for (int i = 0; i < 4; i++) {
    pinMode(relayPins[i], OUTPUT);
    digitalWrite(relayPins[i], LOW);
  }
  pinMode(buttonPin, INPUT);

  setLedColor(0, 0, BRIGHTNESS);

  BLEDevice::init("USB_Relay");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
                                           RX_CHAR_UUID,
                                           BLECharacteristic::PROPERTY_WRITE |
                                           BLECharacteristic::PROPERTY_WRITE_NR
                                         );
  pRxCharacteristic->setCallbacks(new MyCallbacks());

  pTxCharacteristic = pService->createCharacteristic(
                        TX_CHAR_UUID,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
  pTxCharacteristic->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();
}

void loop() {
  unsigned long now = millis();

  if (ledAlertEndTime > 0 && now >= ledAlertEndTime) {
    ledAlertEndTime = 0;
    if (deviceConnected) setLedColor(0, BRIGHTNESS, 0);
    else setLedColor(0, 0, BRIGHTNESS);
  }

  for (int i = 0; i < 4; i++) {
    if (pulseEndTime[i] > 0 && now >= pulseEndTime[i]) {
      setRelay(i, false, 0);
    }
  }

  if (digitalRead(buttonPin) == HIGH) {
    delay(40);
    if (digitalRead(buttonPin) == HIGH) {
      allOff();
      setLedColor(BRIGHTNESS, BRIGHTNESS, BRIGHTNESS);
      delay(200);
      if (deviceConnected) setLedColor(0, BRIGHTNESS, 0);
      else setLedColor(0, 0, BRIGHTNESS);
      while (digitalRead(buttonPin) == HIGH) delay(10);
    }
  }

  delay(2);
}
