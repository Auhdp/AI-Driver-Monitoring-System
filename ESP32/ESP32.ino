#include <Arduino.h>
#include <ESP32Servo.h> 

// 1. CẤU HÌNH CHÂN
const int PIN_SERVO   = 12; 
const int PIN_BUZZER  = 14; 

const int PIN_GAS       = 34; 
const int PIN_GEAR_UP   = 18; 
const int PIN_GEAR_DOWN = 19; 

const int PIN_SW_LEFT   = 25; 
const int PIN_SW_RIGHT  = 26; 
const int PIN_BTN_HAZARD = 27; 

const int PIN_SW_PHA    = 5;   
const int PIN_SW_COS    = 4;   
const int PIN_BTN_FLASH = 13;  

const int PIN_LED_LEFT  = 32; 
const int PIN_LED_RIGHT = 33; 
const int PIN_LED_PHA   = 22; 
const int PIN_LED_COS   = 23; 


// 2. BIẾN TOÀN CỤC
// --- SERVO & BUZZER ---
Servo myServo;
int alertLevel = 0; // 0: Off, 1: Warn, 2: Danger

// Biến Servo
unsigned long previousServoMillis = 0;
int servoPos = 90;      
bool servoDir = true;

// Biến Còi
unsigned long previousBuzzMillis = 0;
int buzzState = LOW;

// --- BIẾN QUẢN LÝ TỐC ĐỘ ---
int displaySpeed = 0; 
int displayRpm = 0;   
unsigned long lastBrakeTime = 0; 

// --- Các biến hệ thống khác ---
bool isHazardActive = false;      
int  hmiTurnState = 0;            
int  lastSentIndState = -1;       
int  hmiLightState = 0;           
int  lastSentLightState = -1;
int  lastHazardReading = HIGH;
int  lastHazardBtnState = HIGH; 
unsigned long lastDebounceTime = 0;
const int     DEBOUNCE_DELAY = 50;
unsigned long previousBlinkMillis = 0;
const long    BLINK_INTERVAL = 500; 
int           ledState = LOW;
unsigned long previousFlashMillis = 0;
const long    FLASH_INTERVAL = 100; 
int           flashState = LOW;

// --- BIẾN SỐ (GEAR) ---
int lastUpState = HIGH;
int lastDownState = HIGH;
int currentGearIndex = 1; 
const int MAX_GEAR = 8; 

// list QML: ["R", "P", "N", "1", "2", "3", "4", "5", "6"]
const int GEAR_INDEX_R = 0;
const int GEAR_INDEX_P = 1;
const int GEAR_INDEX_N = 2;

// 3. SETUP

void setup() {
  Serial.begin(115200);

  pinMode(PIN_GEAR_UP, INPUT_PULLUP);
  pinMode(PIN_GEAR_DOWN, INPUT_PULLUP);
  pinMode(PIN_SW_LEFT, INPUT_PULLUP);
  pinMode(PIN_SW_RIGHT, INPUT_PULLUP);
  pinMode(PIN_BTN_HAZARD, INPUT_PULLUP);
  pinMode(PIN_SW_PHA, INPUT_PULLUP);
  pinMode(PIN_SW_COS, INPUT_PULLUP);
  pinMode(PIN_BTN_FLASH, INPUT_PULLUP);
  pinMode(PIN_GAS, INPUT); 

  pinMode(PIN_LED_LEFT, OUTPUT);
  pinMode(PIN_LED_RIGHT, OUTPUT);
  pinMode(PIN_LED_PHA, OUTPUT);
  pinMode(PIN_LED_COS, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  myServo.setPeriodHertz(50); 
  myServo.attach(PIN_SERVO, 500, 2400);
  myServo.write(90); 

  Serial.println("SYSTEM READY");
}

void loop() {
  unsigned long currentMillis = millis();


  // A. LOGIC TỐC ĐỘ & CẢNH BÁO

  // Đọc giá trị chân ga
  int rawPot = analogRead(PIN_GAS);
  
  int targetSpeed = 0;
  int targetRpm = 800; 
  
  // Logic Vòng tua 
  targetRpm = map(rawPot, 0, 4095, 800, 8000);

  if (currentGearIndex == GEAR_INDEX_P || currentGearIndex == GEAR_INDEX_N) {
      targetSpeed = 0; 
  } else {
      targetSpeed = map(rawPot, 0, 4095, 0, 160);
  }

  // --- LEVEL CẢNH BÁO ---
  if (alertLevel == 0) {
    // === 0. BÌNH THƯỜNG ===
    digitalWrite(PIN_BUZZER, LOW); 
    displaySpeed = targetSpeed;
    displayRpm = targetRpm;
  } 
  else if (alertLevel == 1) {
    // === 1. WARNING  ===
    digitalWrite(PIN_BUZZER, LOW); 
    if (currentMillis - previousServoMillis >= 40) { 
       previousServoMillis = currentMillis;
       if (servoPos <= 90) servoPos = 95;
       else servoPos = 85;
       myServo.write(servoPos);
    }
    displaySpeed = targetSpeed;
    displayRpm = targetRpm;
  } 
  else if (alertLevel == 2) {
    // === 2. DANGER  ===
    isHazardActive = true; 

    // Còi kêu
    if (currentMillis - previousBuzzMillis >= 100) {
      previousBuzzMillis = currentMillis;
      buzzState = !buzzState;
      digitalWrite(PIN_BUZZER, buzzState);
    }
    if (currentMillis - previousServoMillis >= 60) {
      previousServoMillis = currentMillis;
      
      if (servoDir) {
        servoPos += 2; 
        if (servoPos >= 135) servoDir = false; // Góc tối đa
      } else {
        servoPos -= 2; 
        if (servoPos <= 45) servoDir = true;  // Góc tối thiểu
      }
      myServo.write(servoPos);
    }

    // PHANH TỰ ĐỘNG
    if (currentMillis - lastBrakeTime > 100) {
       lastBrakeTime = currentMillis;
       if (displaySpeed > 0) displaySpeed -= 2;
       if (displaySpeed < 0) displaySpeed = 0;

       if (displaySpeed == 0) displayRpm = 800; 
       else {
           if (displayRpm > 800) displayRpm -= 100;
       }
    }
  }

  
  // B. HIỆU ỨNG LED
  
  if (currentMillis - previousBlinkMillis >= BLINK_INTERVAL) {
    previousBlinkMillis = currentMillis; ledState = !ledState; 
  }
  if (currentMillis - previousFlashMillis >= FLASH_INTERVAL) {
    previousFlashMillis = currentMillis; flashState = !flashState; 
  }

 
  // C. ĐỌC LỆNH TỪ QT/HMI 

  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    
    if (cmd == "CMD:HAZARD_ON")       isHazardActive = true;
    else if (cmd == "CMD:HAZARD_OFF") isHazardActive = false;
    else if (cmd == "CMD:IND_LEFT")   hmiTurnState = 1;
    else if (cmd == "CMD:IND_RIGHT")  hmiTurnState = 2;
    else if (cmd == "CMD:IND_OFF")    hmiTurnState = 0;
    else if (cmd == "CMD:LOWBEAM_ON")  hmiLightState = 1;
    else if (cmd == "CMD:HIGHBEAM_ON") hmiLightState = 2;
    else if (cmd == "CMD:LOWBEAM_OFF" || cmd == "CMD:HIGHBEAM_OFF") hmiLightState = 0;
    
    else if (cmd == "CMD:ALERT_OFF") {
        alertLevel = 0;
        isHazardActive = false; 
        hmiTurnState = 0;
        myServo.write(90);
    }
    else if (cmd == "CMD:ALERT_WARN") {
        alertLevel = 1;
        isHazardActive = false;
        hmiTurnState = 0;
    }
    else if (cmd == "CMD:ALERT_DANGER") {
        alertLevel = 2;
    }
  }

  
  // D. NÚT HAZARD VẬT LÝ 
  int reading = digitalRead(PIN_BTN_HAZARD);
  if (reading != lastHazardReading) lastDebounceTime = millis();
  if ((millis() - lastDebounceTime) > DEBOUNCE_DELAY) {
    if (reading == LOW && lastHazardBtnState == HIGH) { 
        isHazardActive = !isHazardActive; 
        if (isHazardActive) hmiTurnState = 0;
    }
    lastHazardBtnState = reading; 
  }
  lastHazardReading = reading;


  // E. LOGIC XI-NHAN & LED
  int finalIndState = 0; 
  if (isHazardActive) finalIndState = 3;
  else if (hmiTurnState != 0) finalIndState = hmiTurnState;
  else {
    if (digitalRead(PIN_SW_LEFT) == LOW) finalIndState = 1;
    else if (digitalRead(PIN_SW_RIGHT) == LOW) finalIndState = 2;
  }

  if (finalIndState != lastSentIndState) {
    ledState = HIGH; previousBlinkMillis = currentMillis;
    if (finalIndState == 3) Serial.println("IND:HAZARD");
    else if (finalIndState == 1) Serial.println("IND:LEFT");
    else if (finalIndState == 2) Serial.println("IND:RIGHT");
    else Serial.println("IND:OFF");
    lastSentIndState = finalIndState;
  }

  switch (finalIndState) {
    case 3: digitalWrite(PIN_LED_LEFT, ledState); digitalWrite(PIN_LED_RIGHT, ledState); break;
    case 1: digitalWrite(PIN_LED_LEFT, ledState); digitalWrite(PIN_LED_RIGHT, LOW); break;
    case 2: digitalWrite(PIN_LED_LEFT, LOW); digitalWrite(PIN_LED_RIGHT, ledState); break;
    default: digitalWrite(PIN_LED_LEFT, LOW); digitalWrite(PIN_LED_RIGHT, LOW); break;
  }

  // Logic Pha/Cos
  int baseLightState = (hmiLightState != 0) ? hmiLightState : 
                       (digitalRead(PIN_SW_PHA) == LOW ? 2 : (digitalRead(PIN_SW_COS) == LOW ? 1 : 0));
  bool isPassing = (digitalRead(PIN_BTN_FLASH) == LOW);
  
  if (isPassing) {
      digitalWrite(PIN_LED_PHA, flashState); 
      digitalWrite(PIN_LED_COS, (baseLightState >= 1) ? HIGH : LOW);
  } else {
      digitalWrite(PIN_LED_PHA, (baseLightState == 2) ? HIGH : LOW);
      digitalWrite(PIN_LED_COS, (baseLightState >= 1) ? HIGH : LOW);
  }
  
  int reportState = isPassing ? 2 : baseLightState;
  if (reportState != lastSentLightState) {
    if (reportState == 2) Serial.println("LIGHT:HIGH");
    else if (reportState == 1) Serial.println("LIGHT:LOW");
    else Serial.println("LIGHT:OFF");
    lastSentLightState = reportState;
  }

  // G. GỬI TỐC ĐỘ 

  static unsigned long lastGasTime = 0;
  if (currentMillis - lastGasTime > 50) { 
    Serial.print("S:"); Serial.print(displaySpeed);
    Serial.print(",R:"); Serial.println(displayRpm);
    lastGasTime = currentMillis;
  }

 
  // H. SANG SỐ 

  int upReading = digitalRead(PIN_GEAR_UP);
  if (upReading == LOW && lastUpState == HIGH) {
    if (currentGearIndex < MAX_GEAR) currentGearIndex++;
    Serial.println("GEAR_UP"); 
    delay(200); 
  }
  lastUpState = upReading;

  int downReading = digitalRead(PIN_GEAR_DOWN);
  if (downReading == LOW && lastDownState == HIGH) {
    if (currentGearIndex > 0) currentGearIndex--;
    Serial.println("GEAR_DOWN"); 
    delay(200);
  }
  lastDownState = downReading;
}