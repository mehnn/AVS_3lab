// PIR alarm for Arduino Uno. Original idea: Wokwi alarmSyst project.
// Our improvement: a button starts a 15-second exit delay before arming.
// PIR is ignored while the system is disarmed or counting down.

const byte PIR_PIN = 2;
const byte BUZZER_PIN = 5;
const byte BUTTON_PIN = 7;
const byte STATUS_LED_PIN = 12;  // yellow: blink = countdown, ON = armed
const byte ALARM_LED_PIN = 13;   // red: motion detected

const unsigned long EXIT_DELAY_MS = 15000UL;
const unsigned long BUTTON_DEBOUNCE_MS = 40UL;

enum AlarmState { DISARMED, ARMING, ARMED, ALARM };
AlarmState state = DISARMED;

unsigned long armStartedAt = 0;
bool lastButtonRawHigh = true;
bool stableButtonHigh = true;
unsigned long buttonChangedAt = 0;
bool buzzerPlaying = false;

void setState(AlarmState next, unsigned long now) {
  state = next;
  if (next == DISARMED) {
    Serial.println("DISARMED: alarm off. Press the button to arm.");
  } else if (next == ARMING) {
    armStartedAt = now;
    Serial.println("ARMING: 15 seconds to exit. Motion is ignored.");
  } else if (next == ARMED) {
    Serial.println("ARMED: motion detection is active.");
  } else if (next == ALARM) {
    Serial.println("ALARM: motion detected!");
  }
}

void checkButton(unsigned long now) {
  bool rawHigh = (digitalRead(BUTTON_PIN) == HIGH);
  if (rawHigh != lastButtonRawHigh) {
    buttonChangedAt = now;
  }
  if ((now - buttonChangedAt >= BUTTON_DEBOUNCE_MS)
      && (rawHigh != stableButtonHigh)) {
    stableButtonHigh = rawHigh;
    if (!stableButtonHigh) { // button pressed (INPUT_PULLUP)
      if (state == DISARMED) {
        setState(ARMING, now);
      } else {
        setState(DISARMED, now);
      }
    }
  }
  lastButtonRawHigh = rawHigh;
}

void updateIndicators(unsigned long now) {
  bool statusOn = (state == ARMED || state == ALARM);
  if (state == ARMING) {
    statusOn = ((now / 300UL) % 2UL == 0UL);
  }
  digitalWrite(STATUS_LED_PIN, statusOn ? HIGH : LOW);
  digitalWrite(ALARM_LED_PIN, state == ALARM ? HIGH : LOW);

  bool needBuzzer = (state == ALARM);
  if (needBuzzer != buzzerPlaying) {
    if (needBuzzer) tone(BUZZER_PIN, 1200);
    else noTone(BUZZER_PIN);
    buzzerPlaying = needBuzzer;
  }
}

void setup() {
  pinMode(PIR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(STATUS_LED_PIN, OUTPUT);
  pinMode(ALARM_LED_PIN, OUTPUT);
  Serial.begin(9600);
  setState(DISARMED, millis());
  updateIndicators(millis());
}

void loop() {
  unsigned long now = millis();
  checkButton(now);

  if (state == ARMING && now - armStartedAt >= EXIT_DELAY_MS) {
    setState(ARMED, now);
  }

  bool motion = (digitalRead(PIR_PIN) == HIGH);
  if (state == ARMED && motion) {
    setState(ALARM, now);
  } else if (state == ALARM && !motion) {
    Serial.println("Motion ended. Alarm off; system remains armed.");
    setState(ARMED, now);
  }
  updateIndicators(now);
}
