//project1 robotics and design 
//aline alhajjah and maram abou sweid

const bool INVERT_GSR=false;
const bool COMMON_ANODE=true;
const bool  TEMP_IS_TEMP36=true;
const bool INVERT_LDR=false;
const bool BUTTONS_ACTIVE_LOW=false;
const bool SERIAL_PLOTTER=true;
const unsigned long PRINT_MS=2500;
const unsigned long PLOT_MS=500;

const int GSR_PIN  = A0;
const int TEMP_PIN = A1;
const int photoresistor_PIN  = A2;

const int PIN_R = 9;    // PWM
const int PIN_G = 6;    // PWM
const int PIN_B = 5;    // PWM
const int PIN_BUZZ = 8; 

const int BTN_MODE = 2; // switch mood / game
const int BTN_CAL  = 3; // calibrate
const int BTN_SENS = 4; // sensitivity (low / medium / high)
const int BTN_OVR  = 7; // override: forces the alarm in game mode incase person was not stressed enough so we could cheat :)

const int N=5; // smoothing average for the last 5 readings


const unsigned long MOOD_CONFIRM_MS = 1500;   // mood: must stay above threshold this long
const unsigned long GAME_CONFIRM_MS = 100;    // game: faster reaction time
const unsigned long CALM_CONFIRM_MS = 2000;   // must stay calm this long to end "stressed"
const float CALM_FRACTION = 0.4;    // below 40% of the threshold = calm
const unsigned long MUSIC_AFTER_MS = 60000;  // is person stressed for 1 minute piezo play calming music
const unsigned long ALARM_MS = 3000;   // game alarm length
const unsigned long CAL_MS  = 5000;   // calibration length
const unsigned long DEBOUNCE_MS = 30;
const float TEMP_ALPHA = 0.05;   // to smooth temprature 
const float COLD_DROP_C = 0.5;    // fingertip is colder -> more sensitive
const float PLOT_FLAG  = 20;     // height of the calm/normal/stressed lines in the plotter

const float SENS[3] = {0.15, 0.10, 0.06};      //  low / medium / high sensitivity

enum { CALM = 0, NORMAL = 1, STRESSED = 2 };
enum { MODE_MOOD = 0, MODE_GAME = 1 };


int samples[N];
long sampleSum=0;
long sampleIdx=0;


float baseline=500;
float baseTemp=25;
float tempSmooth=25;

int mode=MODE_MOOD;
int sensIdx=1;


int state = CALM;
bool timing= false;  // waiting to confirm a state change
unsigned long timerStart  = 0;
unsigned long stressSince = 0;

const int MELODY[][2] = {
  {262, 900}, {330, 900}, {392, 900}, {330, 900},
  {349, 900}, {440, 900}, {392, 1400}, {0, 500},
  {330, 900}, {294, 900}, {262, 1400}, {0, 1200}
};

const int MELODY_LEN = sizeof(MELODY) / sizeof(MELODY[0]);
bool musicOn    = false;
int noteIdx    = 0;
unsigned long noteStart  = 0;

// game alarm
bool alarmOn     = false;
unsigned long alarmStart  = 0;
bool alarmToneOn = false;

unsigned long lastPrint = 0;

bool btnLastRaw[8];
bool btnStable[8];
unsigned long btnChangedAt[8];
const int BUTTON_PINS[4]={BTN_MODE,BTN_CAL,BTN_SENS,BTN_OVR};



void msg(const char* text) {
    Serial.println(text);
}

int readAnalog(int pin) {
  analogRead(pin);
  return analogRead(pin);
}

float readTempC() {
  float v = readAnalog(TEMP_PIN) * 5.0 / 1024.0;
  if (TEMP_IS_TEMP36) {
    return (v - 0.5) * 100.0;
  } else {
    return v * 100.0;
  }
}

 int readBrightness() {
  int light = readAnalog(photoresistor_PIN);

  int bright = map(light, 0, 1023, 60, 255);

  return constrain(bright, 60, 255);//boundaries 
}

float updateSmooth() {
  sampleSum -= samples[sampleIdx];//na22es el old value
  samples[sampleIdx] = readAnalog(GSR_PIN);
  sampleSum += samples[sampleIdx];//zid el new value 
  sampleIdx = (sampleIdx + 1) % N;//kormal el array of say 10 , ma ytl2 3n index 9
  return sampleSum / (float)N;//calculates the average of your sensor readings , allows decimal 
}

void fillSmooth(int value) {
  for (int i = 0; i < N; i++) {
    samples[i] = value;
  }
  sampleSum = (long)value * N;
  sampleIdx = 0;
}

void setColor(int r, int g, int b, int bright) {

  r = (long)r * bright / 255;
  g = (long)g * bright / 255;
  b = (long)b * bright / 255;
  
  analogWrite(PIN_R, r);
  analogWrite(PIN_G, g);
  analogWrite(PIN_B, b);
}
 void moodColor(float rel,float thr, int bright){
  float t=constrain(rel/thr,0.0,1.0);
  int r,g,b;if (t < 0.5) {
    r = 0;
    g = t * 2 * 255;
    b = (1 - t * 2) * 255;
  } else {
    r = (t - 0.5) * 2 * 255;
    g = (1 - (t - 0.5) * 2) * 255;
    b = 0;
  }
  setColor(r, g, b, bright);
}
 

void flashRed(unsigned long now, unsigned long period, int bright) {
  if ((now / period) % 2 == 0) {
    setColor(255, 0, 0, bright);
  } else {
    setColor(0, 0, 0, bright);
  }
}

bool readButtonRaw(int pin) {
  return digitalRead(pin) == HIGH;
}

bool wasPressed(int pin) {
  bool raw = readButtonRaw(pin);
  unsigned long now = millis();
  if (raw != btnLastRaw[pin]) {
    btnLastRaw[pin] = raw;
    btnChangedAt[pin] = now;
  }
  if (now - btnChangedAt[pin] >= DEBOUNCE_MS && raw != btnStable[pin]) {
    btnStable[pin] = raw;
    return raw;  // only on press
  }
  return false;
}


void syncButtons() {
  for (int i = 0; i < 4; i++) {
    int pin = BUTTON_PINS[i];
    bool raw = readButtonRaw(pin);
    btnLastRaw[pin] = raw;
    btnStable[pin] = raw;
    btnChangedAt[pin] = millis();
  }
}
 
 void startMusic(unsigned long now){
  musicOn=true;
  noteIdx=-1;
  noteStart=now;
  msg("stressed for one minute -  playing calm music");
 }

void stopMusic() {
  if (musicOn) {
    musicOn = false;
    noTone(PIN_BUZZ);
  }
}

void updateMusic(unsigned long now) {
  if (!musicOn) return;
  unsigned long len = (noteIdx < 0) ? 0 : MELODY[noteIdx][1];
  if (now - noteStart >= len) {
    noteIdx = (noteIdx + 1) % MELODY_LEN;
    noteStart = now;
    int f = MELODY[noteIdx][0];
    if (f > 0) {
      tone(PIN_BUZZ, f, MELODY[noteIdx][1] * 9UL / 10);  // small gap between notes
    } else {
      noTone(PIN_BUZZ);
    }
  }
}


void startAlarm() {
  alarmOn = true;
  alarmStart = millis();
  alarmToneOn = false;
  msg("STRESS DETECTED!");
}

void stopAlarm() {
  alarmOn = false;
  alarmToneOn = false;
  noTone(PIN_BUZZ);
}

void updateAlarm(unsigned long now) {
  if (!alarmOn) return;
  unsigned long t = now - alarmStart;
  if (t >= ALARM_MS) {
    stopAlarm();
    return;
  }
  bool on = (t / 150) % 2 == 0;
  if (on) {
    setColor(255, 0, 0, 255);
    if (!alarmToneOn) { tone(PIN_BUZZ, 880); alarmToneOn = true; }
  } else {
    setColor(0, 0, 0, 255);
    if (alarmToneOn) { noTone(PIN_BUZZ); alarmToneOn = false; }
  }
}

void stopAllSound() {
  stopMusic();
  stopAlarm();
}


void resetDetection() {
  state = CALM;
  timing = false;
}

bool updateState(float rel, float thr, unsigned long now, unsigned long confirmMs) {
  float calmLevel = thr * CALM_FRACTION;

  if (state != STRESSED) {
    if (rel > thr) {
      if (!timing) {
        timing = true;
        timerStart = now;
      } else if (now - timerStart >= confirmMs) {
        state = STRESSED;
        stressSince = now;
        timing = false;
        msg("STATE: STRESSED");
        return true;
      }
      state = NORMAL;  // above the line, but not confirmed yet
    } else {
      timing = false;
      state = (rel < calmLevel) ? CALM : NORMAL;
    }
  } else {
    if (rel < calmLevel) {
      if (!timing) {
        timing = true;
        timerStart = now;
      } else if (now - timerStart >= CALM_CONFIRM_MS) {
        state = CALM;
        timing = false;
        msg("STATE: CALM again");
      }
    } else {
      timing = false;
    }
  }
  return false;
}
void calibrate() {
  stopAllSound();
  msg("Calibrating... Keep fingers still and stay calm");
  long s = 0;
  float t = 0;
  int n = 0;
  unsigned long start = millis();
  while (millis() - start < CAL_MS) {
    if (((millis() - start) / 250) % 2 == 0) {
      setColor(0, 0, 255, 255);   // blue blink = learning
    } else {
      setColor(0, 0, 0, 255);
    }
    s += readAnalog(GSR_PIN);
    t += readTempC();
    n++;
    delay(20);
  }
  baseline = s / (float)n;
  baseTemp = t / n;
  tempSmooth = baseTemp;

  if (baseline < 1) {
    baseline = 1;  // avoid dividing by zero
    msg("Warning: GSR is 0. Are the straps on?");
  }

fillSmooth((int)baseline);
  resetDetection();
  syncButtons();

  tone(PIN_BUZZ, 1500, 150);
  if (!SERIAL_PLOTTER) {
    Serial.print("Baseline = ");
    Serial.print(baseline);
    Serial.print("  Base temp = ");
    Serial.println(baseTemp);
  }
}

void showSensitivity() {
  for (int i = 0; i <= sensIdx; i++) {  
    setColor(255, 255, 255, 200);
    tone(PIN_BUZZ, 1000, 80);
    delay(150);
    setColor(0, 0, 0, 0);
    delay(150);
  }
  const char* names[3] = {" (low)", " (medium)", " (high)"};
  Serial.print("Sensitivity level: ");
  Serial.print(sensIdx + 1);
  Serial.println(names[sensIdx]);
}

void startGame(){
  mode=MODE_GAME;
  stopAllSound();
  msg("Mode:Game-learning the player's calmlevel");
  tone(PIN_BUZZ,1200,120);
  delay(300);
  calibrate();

  for(int i=0 ; i<3; i++){
    setColor(0,255,0,255);
    tone(PIN_BUZZ,1200,80);
    delay(150);
    setColor(0,0,0,0);
    delay(150);
  }
 syncButtons();
  msg("GO! Try to stay calm...");
}

void startMood() {
  mode = MODE_MOOD;
  stopAllSound();
  resetDetection();
  tone(PIN_BUZZ, 700, 120);
  msg("MODE: MOOD LAMP");
}
void printReadable(float rel, float thr) {
  const char* stateNames[3] = {"CALM    ", "NORMAL  ", "STRESSED"};
  Serial.print(mode == MODE_MOOD ? "MODE: MOOD | " : "MODE: GAME | ");
  Serial.print("State: ");
  Serial.print(stateNames[state]);
  Serial.print(" | GSR change: ");
  if (rel >= 0) Serial.print("+");
  Serial.print(rel * 100, 1);
  Serial.print("% | stress at: ");
  Serial.print(thr * 100, 1);
  Serial.print("% | Finger temp: ");
  Serial.print(tempSmooth, 1);
  Serial.print(" C (");
  float diff = tempSmooth - baseTemp;
  if (diff >= 0) Serial.print("+");
  Serial.print(diff, 1);
  Serial.print(") | sens= ");
  Serial.println(sensIdx + 1);
}

void printPlotter(float rel, float thr) {
  Serial.print("GSR_change:");
  Serial.print(rel * 100);
  Serial.print(",stress_line:");
  Serial.print(thr * 100);
  Serial.print(",calm_line:");
  Serial.print(thr * CALM_FRACTION * 100);
  Serial.print(",calm:");
  Serial.print(state == CALM ? PLOT_FLAG : 0);
  Serial.print(",normal:");
  Serial.print(state == NORMAL ? PLOT_FLAG : 0);
  Serial.print(",stressed:");
  Serial.println(state == STRESSED ? PLOT_FLAG : 0);

}

void setup() {
  Serial.begin(9600);
  pinMode(PIN_R,OUTPUT);
  pinMode(PIN_G,OUTPUT);
  pinMode(PIN_B,OUTPUT);
  for(int i=0;i<4;i++){
    pinMode(BUTTON_PINS[i], BUTTONS_ACTIVE_LOW ? INPUT_PULLUP : INPUT);
  }
  setColor(0,0,0,0);
  fillSmooth(readAnalog(GSR_PIN));
  msg("Poker Face - put fingers on the sensor");
  delay(1500);
  calibrate();
  }


void loop() {
  if (wasPressed(BTN_MODE)) {
    msg(">> MODE button (pin 2) pressed");
    if (mode == MODE_MOOD) {
      startGame();
    } else {
      startMood();
    }
  }
  if (wasPressed(BTN_CAL)) {
    msg(">> CAL button (pin 3) pressed");
    calibrate();
  }
  if (wasPressed(BTN_SENS)) {
    msg(">> SENS button (pin 4) pressed");
    sensIdx = (sensIdx + 1) % 3;
    showSensitivity();
    timing = false;  
  }
  if (wasPressed(BTN_OVR)) {
    msg(">> OVERRIDE button (pin 7) pressed");
    if (mode == MODE_GAME) {
      startAlarm();  
    } else {
      msg("   (override only works in GAME mode - press MODE first)");
    }
  }

  unsigned long now = millis();
  float smooth = updateSmooth();
  float rel = (smooth - baseline) / baseline;  
  if (INVERT_GSR) {
    rel = -rel;
  }

  float thr = SENS[sensIdx];
  tempSmooth = tempSmooth * (1 - TEMP_ALPHA) + readTempC() * TEMP_ALPHA;
  if (baseTemp - tempSmooth > COLD_DROP_C) {
    thr *= 0.7;  
  }
int bright = readBrightness();

  if (mode == MODE_MOOD) {
    updateState(rel, thr, now, MOOD_CONFIRM_MS);

    if (state == STRESSED) {
      flashRed(now, 400, bright);
      if (!musicOn && now - stressSince >= MUSIC_AFTER_MS) {
        startMusic(now);
      }
    } else {
      stopMusic();                 
      moodColor(rel, thr, bright);   
      if (state == CALM) {
        baseline = baseline * 0.9998 + smooth * 0.0002;  // follow slow skin drift
      }
    }
    updateMusic(now);
  } else  {
    
    if (updateState(fabs(rel), thr, now, GAME_CONFIRM_MS)) {//any big change , up or down it triggers the alarm to avoid errors
      startAlarm();
    }
    if (alarmOn) {
      updateAlarm(millis());
      
    
        } else if (state == STRESSED) {
  setColor(255, 0, 0, bright);

  if (!musicOn && millis() - stressSince >= MUSIC_AFTER_MS) {
    startMusic(millis());
  }
} else {
  stopMusic();
}

if (state == NORMAL) {
  setColor(0, 255, 0, bright);
} else {
  setColor(255, 0, 0, bright);
}
updateMusic(millis());
  }

  if (now - lastPrint >= (SERIAL_PLOTTER ? PLOT_MS : PRINT_MS)) {
    lastPrint = now;
    if (SERIAL_PLOTTER) {
      printPlotter(rel, thr);
    } else {
      printReadable(rel, thr);
    }
  }

  delay(20);


}
