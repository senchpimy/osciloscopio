
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <avr/pgmspace.h>               // PROGMEM‚ðŽg‚¤‚½‚ß‚ÉŽg—pi‚½‚Ô‚ñƒCƒ“ƒNƒ‹[ƒh•s—vj
#include <EEPROM.h>

#define SCREEN_WIDTH 128                // OLED display width
#define SCREEN_HEIGHT 64                // OLED display height
#define REC_LENGTH 200                  // ”gŒ`ƒf[ƒ^‚Ìƒoƒbƒtƒ@ƒTƒCƒY

// Declaration for an SSD1306 display connected to I2C (SDA, SCL pins)
#define OLED_RESET     -1      // Reset pin # (or -1 if sharing Arduino reset pin)
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

//@ƒŒƒ“ƒW‚Ì•\Ž¦–¼‚ðƒtƒ‰ƒbƒVƒ…ƒƒ‚ƒŠ‚É•Û‘¶
const char vRangeName[10][5] PROGMEM = {"A50V", "A 5V", " 50V", " 20V", " 10V", "  5V", "  2V", "  1V", "0.5V", "0.2V"}; // cŽ²•\Ž¦•¶Žši\0ŠÜ‚ñ‚¾•¶Žš”‚ª•K—vj
const char * const vstring_table[] PROGMEM = {vRangeName[0], vRangeName[1], vRangeName[2], vRangeName[3], vRangeName[4], vRangeName[5], vRangeName[6], vRangeName[7], vRangeName[8], vRangeName[9]};
const char hRangeName[8][6] PROGMEM = {" 50ms", " 20ms", " 10ms", "  5ms", "  2ms", "  1ms", "500us", "200us"};          // ‰¡Ž²(48ƒoƒCƒgj
const char * const hstring_table[] PROGMEM = {hRangeName[0], hRangeName[1], hRangeName[2], hRangeName[3], hRangeName[4], hRangeName[5], hRangeName[6], hRangeName[7]};

int waveBuff[REC_LENGTH];      // ”gŒ`ƒf[ƒ^[‹L˜^ƒƒ‚ƒŠ (RAM‚ªƒMƒŠƒMƒŠ)
char chrBuff[10];              // •\Ž¦ƒtƒH[ƒ}ƒbƒgƒoƒbƒtƒ@
String hScale = "xxxAs";
String vScale = "xxxx";

float lsb5V = 0.0055549;       // 5VƒŒƒ“ƒW‚ÌŠ´“xŒW”@•W€’lF0.005371 V/1LSB‚Å’è‹`
float lsb50V = 0.051513;       // 50VƒŒƒ“ƒW‚ÌŠ´“xŒW” 0.05371

volatile int vRange;           // ‚’¼ƒŒƒ“ƒW  0:A50V, 1:A 5V, 2:50V, 3:20V, 4:10V, 5:5V, 6:2V, 7:1V, 8:0.5V
volatile int hRange;           // …•½ƒŒƒ“ƒW@0:50m, 1:20m, 2:10m, 3:5m, 4;2m, 5:1m, 6:500u, 7;200u
volatile int trigD;            // ƒgƒŠƒK•ûŒüi‹É«j0:ƒ|ƒWA1:ƒlƒK
volatile int scopeP;           // ‘€ìƒXƒR[ƒvˆÊ’u 0:‚’¼ƒŒƒ“ƒW, 1:…•½ƒŒƒ“ƒW, 2:ƒgƒŠƒK•ûŒü
volatile boolean hold = false; // ƒz[ƒ‹ƒh
volatile boolean paraChanged = false; // Š„ž‚Ý‚Åƒpƒ‰ƒ[ƒ^[‚ª•ÏX‚³‚ê‚½Žž‚É true
volatile int saveTimer;        // EEPROM•Û‘¶‚Ü‚Å‚ÌŽc‚èŽžŠÔ
int timeExec;                  // Œ»Ý‚ÌƒŒƒ“ƒW‚ÌŠTŽZŽÀsŽžŠÔ(ms)

int dataMin;                   // ƒoƒbƒtƒ@‚ÌÅ¬’l(min:0)
int dataMax;                   // ƒoƒbƒtƒ@‚ÌÅ‘å’l(max:1023)
int dataAve;                   // ƒoƒbƒtƒ@‚Ì•½‹Ï’li¸“xŠm•Û‚Ì‚½‚ß10”{‚Å•Û‘¶ max:10230)
int rangeMax;                  // ƒOƒ‰ƒt‚ðƒtƒ‹ƒXƒP[ƒ‹‚É‚·‚éƒoƒbƒtƒ@‚Ì’l
int rangeMin;                  // ƒOƒ‰ƒt‚ð‰ºŒÀ‚É‚·‚éƒoƒbƒtƒ@‚Ì’l
int rangeMaxDisp;              // max•\Ž¦‚Ì’li100”{‚ÅŽw’èj
int rangeMinDisp;              // min•\Ž¦‚Ì’l
int trigP;                     // ƒf[ƒ^ƒoƒbƒtƒ@ã‚ÌƒgƒŠƒKˆÊ’u
boolean trigSync;              // ƒgƒŠƒKŒŸoƒtƒ‰ƒO
int att10x;                    // “ü—ÍƒAƒbƒeƒl[ƒ^[i1‚Å—LŒøj

void setup() {
  pinMode(2, INPUT_PULLUP);    // ƒ{ƒ^ƒ““ü—ÍŠ„ž‚Ý(int0Š„ž‚Ýj
  pinMode(8, INPUT_PULLUP);    // Selectƒ{ƒ^ƒ“
  pinMode(9, INPUT_PULLUP);    // Upƒ{ƒ^ƒ“
  pinMode(10, INPUT_PULLUP);   // Downƒ{ƒ^ƒ“
  pinMode(11, INPUT_PULLUP);   // Hold ƒXƒCƒbƒ`
  pinMode(12, INPUT);          // ƒAƒbƒeƒl[ƒ^[1/10
  pinMode(13, OUTPUT);         // ó‘Ô•\Ž¦

 //     Serial.begin(115200);        // ‚±‚ê‚ðŽg‚¤‚ÆRAM‚ð‘å—Ê‚ÉÁ”ï‚·‚é
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { // Address 0x3C for 128x64
    //       Serial.println(F("SSD1306 failed"));
    for (;;);                               // Don't proceed, loop forever
  }
  loadEEPROM();                             // EEPROM‚©‚ç‘O‰ñ‚ÌÝ’è“à—e‚ð“Ç‚Ýo‚µ
  analogReference(INTERNAL);                // ADC‚Ìƒtƒ‹ƒXƒP[ƒ‹1.1V‚ÉÝ’èi“à•”vref‚ðŽg—p)
  attachInterrupt(0, pin2IRQ, FALLING);     // ƒXƒCƒbƒ`‘€ìŒŸoŽž‚ÉŠ„ž‚Ý”­¶
  startScreen();                            // ‹¤’Ê•”•ª‚ð•`‰æ
}

void loop() {
  digitalWrite(13, HIGH);
  setConditions();                          // ‘ª’èƒpƒ‰ƒ[ƒ^[‚ÌƒZƒbƒg©‚±‚êŽg‚¤‚ÆRAM‚ª40ƒoƒCƒgŒ¸‚é
  readWave();                               // ”gŒ`“Ç‚ÝŽæ‚è (Å¬1.6ms )
  digitalWrite(13, LOW);                    //
  dataAnalize();                            // ƒf[ƒ^[‚ÌŠeŽíî•ñ‚ðŽûW(0.4-0.7ms)
  writeCommonImage();                       // ŒÅ’èƒCƒ[ƒW‚Ì•`‰æ(4.6ms)
  plotData();                               // ƒOƒ‰ƒtƒvƒƒbƒg(5.4ms+ƒ¿)
  dispInf();                                // ŠeŽíî•ñ•\Ž¦(6.2ms)
  display.display();                        // ƒoƒbƒtƒ@‚ð“]‘—‚µ‚Ä•\Ž¦(37ms)
  saveEEPROM();                             // •K—v‚ª‚ ‚ê‚ÎEEPROM‚ÉÝ’è“à—e‚ð•Û‘¶
  while (hold == true) {                    // Holdƒ{ƒ^ƒ“‚ª‰Ÿ‚³‚ê‚Ä‚¢‚½‚ç‘Ò‚Â
    dispHold();
    delay(10);
  }
}

void setConditions() {   // ‘ª’èðŒÝ’è
  // ‰¡Ž²‚ÌƒŒƒ“ƒW‚ðPROGMEM‚©‚çŽ‚Á‚Ä‚­‚é
  strcpy_P(chrBuff, (char*)pgm_read_word(&(hstring_table[hRange])));  // ‰¡Ž²ƒŒƒ“ƒW–¼‚ð
  hScale = chrBuff;                                                   // hScale‚ÉÝ’è

  // cŽ²ƒŒƒ“ƒWÝ’è
  strcpy_P(chrBuff, (char*)pgm_read_word(&(vstring_table[vRange])));  // cŽ²ƒŒƒ“ƒW–¼‚ð
  vScale = chrBuff;                                                   // vScale‚ÉÝ’è

  switch (vRange) {              // cŽ²‚ÌƒŒƒ“ƒW‚²‚Æ‚ÌÝ’è
    case 0: {                    // Auto50VƒŒƒ“ƒW
//        rangeMax = 1023;
//        rangeMin = 0;
        att10x = 1;              // “ü—ÍƒAƒbƒeƒl[ƒ^[Žg—p
        break;
      }
    case 1: {                    // Auto 5VƒŒƒ“ƒW
//        rangeMax = 1023;
//        rangeMin = 0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
    case 2: {                    // 50VƒŒƒ“ƒW
        rangeMax = 50 / lsb50V;  // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 5000;     // cŽ²–Ú·‚èB100”{‚Ì’l‚ÅÝ’è
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 1;              // “ü—ÍƒAƒbƒeƒl[ƒ^[Žg—p
        break;
      }
    case 3: {                    // 20VƒŒƒ“ƒW
        rangeMax = 20 / lsb50V;  // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 2000;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 1;              // “ü—ÍƒAƒbƒeƒl[ƒ^[Žg—p
        break;
      }
    case 4: {                    // 10VƒŒƒ“ƒW
        rangeMax = 10 / lsb50V;  // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 1000;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 1;              // “ü—ÍƒAƒbƒeƒl[ƒ^[Žg—p
        break;
      }
    case 5: {                    // 5VƒŒƒ“ƒW
        rangeMax = 5 / lsb5V;    // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 500;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
    case 6: {                    // 2VƒŒƒ“ƒW
        rangeMax = 2 / lsb5V;    // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 200;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
    case 7: {                    // 1VƒŒƒ“ƒW
        rangeMax = 1 / lsb5V;    // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 100;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
    case 8: {                    // 0.5VƒŒƒ“ƒW
        rangeMax = 0.5 / lsb5V;  // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 50;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
    case 9: {                    // 0.5VƒŒƒ“ƒW
        rangeMax = 0.2 / lsb5V;  // ƒtƒ‹ƒXƒP[ƒ‹‰æ‘f”‚ÌÝ’è
        rangeMaxDisp = 20;
        rangeMin = 0;
        rangeMinDisp =0;
        att10x = 0;              // “ü—ÍƒAƒbƒeƒl[ƒ^[‚ðŽg‚í‚È‚¢
        break;
      }
  }
}

void writeCommonImage() {     // ‹¤’Ê‰æ–Ê‚Ìì‰æ
  display.clearDisplay();                   // ‰æ–Ê‘SÁ‹Ž(0.4ms)
  display.setTextColor(WHITE);              // ”’•¶Žš‚Å•`‚­
  display.setCursor(86, 0);                 // Start at top-left corner
  display.println(F("av    V"));            // 1s–ÚŒÅ’è•¶Žš
  display.drawFastVLine(26, 9, 55, WHITE);  // ¶cü
  display.drawFastVLine(127, 9, 55, WHITE); // ¶cü

  display.drawFastHLine(24, 9, 7, WHITE);   // Max’l‚Ì•â•ƒ}[ƒN
  display.drawFastHLine(24, 36, 2, WHITE);  //
  display.drawFastHLine(24, 63, 7, WHITE);  //

  display.drawFastHLine(51, 9, 3, WHITE);   // Max’l‚Ì•â•ƒ}[ƒN
  display.drawFastHLine(51, 63, 3, WHITE);  //

  display.drawFastHLine(76, 9, 3, WHITE);   // Max’l‚Ì•â•ƒ}[ƒN
  display.drawFastHLine(76, 63, 3, WHITE);  //

  display.drawFastHLine(101, 9, 3, WHITE);  // Max’l‚Ì•â•ƒ}[ƒN
  display.drawFastHLine(101, 63, 3, WHITE); //

  display.drawFastHLine(123, 9, 5, WHITE);  // ‰E’[Max’l‚Ì•â•ƒ}[ƒN
  display.drawFastHLine(123, 63, 5, WHITE); // @

  for (int x = 26; x <= 128; x += 5) {
    display.drawFastHLine(x, 36, 2, WHITE); // ’†Sü(…•½ü)‚ð“_ü‚Å•`‚­
  }
  for (int x = (127 - 25); x > 30; x -= 25) {
    for (int y = 10; y < 63; y += 5) {
      display.drawFastVLine(x, y, 2, WHITE); // cü‚ð“_ü‚Å3–{•`‚­
    }
  }
}

void readWave() {                            // ”gŒ`‚ðƒƒ‚ƒŠ[‚É‹L˜^
  if (att10x == 1) {                         // ‚à‚µ1/10ƒAƒbƒeƒl[ƒ^[‚ª•K—v‚È‚ç
    pinMode(12, OUTPUT);                     // ƒAƒbƒeƒl[ƒ^[§Œäƒsƒ“‚ðo—Í‚É‚µ‚Ä
    digitalWrite(12, LOW);                   // LOW‚ðo—Í
  } else {                                   // ƒAƒbƒeƒl[ƒ^[•sŽg—p‚È‚ç
    pinMode(12, INPUT);                      // ƒAƒbƒeƒl[ƒ^[§Œäƒsƒ“‚ðHi-z‚É‚·‚éi“ü—Í‚É‚·‚éj
  }

  switch (hRange) {                          // ƒŒƒ“ƒW‚É‰ž‚¶‹L˜^‘¬“x‚ð•ÏX

    case 0: {                                // 50msƒŒƒ“ƒW
        timeExec = 400 + 50;                 // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x07;              // •ªŽü”ä128 (arduino‚ÌƒIƒŠƒWƒiƒ‹j
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ112ƒÊs
          delayMicroseconds(1888);           // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 1: {                                // 20msƒŒƒ“ƒW
        timeExec = 160 + 50;                 // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x07;              // •ªŽü”ä128 (arduino‚ÌƒIƒŠƒWƒiƒ‹j
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ112ƒÊs
          delayMicroseconds(688);            // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 2: {                                // 10 msƒŒƒ“ƒW
        timeExec = 80 + 50;                  // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x07;              // •ªŽü”ä128 (arduino‚ÌƒIƒŠƒWƒiƒ‹j
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ112ƒÊs
          delayMicroseconds(288);            // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 3: {                                // 5 msƒŒƒ“ƒW
        timeExec = 40 + 50;                  // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x07;              // •ªŽü”ä128 (arduino‚ÌƒIƒŠƒWƒiƒ‹j
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ112ƒÊs
          delayMicroseconds(88);             // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 4: {                                // 2 msƒŒƒ“ƒW
        timeExec = 16 + 50;                  // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x06;              // •ªŽü”ä64 (0x1=2, 0x2=4, 0x3=8, 0x4=16, 0x5=32, 0x6=64, 0x7=128)
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ56ƒÊs
          delayMicroseconds(24);             // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 5: {                                // 1 msƒŒƒ“ƒW
        timeExec = 8 + 50;                   // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x05;              // •ªŽü”ä16 (0x1=2, 0x2=4, 0x3=8, 0x4=16, 0x5=32, 0x6=64, 0x7=128)
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ28ƒÊs
          delayMicroseconds(12);             // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
        }
        break;
      }

    case 6: {                                // 500usƒŒƒ“ƒW
        timeExec = 4 + 50;                   // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x04;              // •ªŽü”ä16(0x1=2, 0x2=4, 0x3=8, 0x4=16, 0x5=32, 0x6=64, 0x7=128)
        for (int i = 0; i < REC_LENGTH; i++) {     // 200ƒf[ƒ^[
          waveBuff[i] = analogRead(0);       // –ñ16ƒÊs
          delayMicroseconds(4);              // ƒTƒ“ƒvƒŠƒ“ƒOŽüŠú’²®
          // ŽžŠÔ”÷’²®@1.875ƒÊsinop 1‚Â‚Å1ƒNƒƒbƒNA0.0625ƒÊs @16MHz)
          asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop");
          asm("nop"); asm("nop"); asm("nop");
        }
        break;
      }

    case 7: {                                // 200usƒŒƒ“ƒW
        timeExec = 2 + 50;                   // ŠTŽZŽÀsŽžŠÔ(ms) EEPROM•Û‘¶‚Ü‚Å‚ÌƒJƒEƒ“ƒgƒ_ƒEƒ“‚ÉŽg—p
        ADCSRA = ADCSRA & 0xf8;              // ‰º3ƒrƒbƒg‚ðƒNƒŠƒA
        ADCSRA = ADCSRA | 0x02;              // •ªŽü”ä:4(0x1=2, 0x2=4, 0x3=8, 0x4=16, 0x5=32, 0x6=64, 0x7=128)
        for (int i = 0; i < REC_LENGTH; i++) {
          waveBuff[i] = analogRead(0);       // –ñ6ƒÊs
          // ŽžŠÔ”÷’²®@1.875ƒÊsinop 1‚Â‚Å1ƒNƒƒbƒNA0.0625ƒÊs @16MHz)
          asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop");
          asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop");
          asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop"); asm("nop");
        }
        break;
      }
  }
}

void dataAnalize() {                   // ì}‚Ì‚½‚ß‚ÌŠeŽíî•ñ‚ðÝ’è
  int d;
  long sum = 0;

  // Å‘åÅ¬’l‚ð‹‚ß‚é
  dataMin = 1023;                         // Å¬
  dataMax = 0;                            // Å‘å’l‹L˜^•Ï”‚ð‰Šú‰»
  for (int i = 0; i < REC_LENGTH; i++) {  // Å‘å‚ÆÅ¬’l‚ð‹‚ß‚é
    d = waveBuff[i];
    sum = sum + d;
    if (d < dataMin) {                    // Å¬‚Æ
      dataMin = d;
    }
    if (d > dataMax) {                    // Å‘å’l‚ð‹‚ß‚é
      dataMax = d;
    }
  }

  // •½‹Ï’l‚ð‹‚ß‚é
  dataAve = (sum + 10) / 20;               // •½‹Ï’lŒvŽZi¸“xŠm•Û‚Ì‚½‚ß10”{’l‚ÅŒvŽZj

  // •\Ž¦‚Ìmax,min‚ðŒˆ‚ß‚é
  if (vRange <= 1) {                       // AutoƒŒƒ“ƒW‚È‚çiƒŒƒ“ƒW”Ô†‚ª1‚©‚»‚êˆÈ‰ºj
    rangeMin = dataMin - 20;               // •\Ž¦ƒŒƒ“ƒW‰ºŒÀ‚ð-20‰º‚ÉÝ’è
    rangeMin = (rangeMin / 10) * 10;       // 10ƒXƒeƒbƒv‚ÉŠÛ‚ß
    if (rangeMin < 0) {
      rangeMin = 0;                        // ’A‚µ‰ºŒÀ‚Í0
    }
    rangeMax = dataMax + 20;               // •\Ž¦ƒŒƒ“ƒWãŒÀ‚ð+20ã‚ÉÝ’è
    rangeMax = ((rangeMax / 10) + 1) * 10; // Ø‚èã‚°‚Å10ƒXƒeƒbƒv‚ÉŠÛ‚ß
    if (rangeMax > 1020) {
      rangeMax = 1023;                     // ’A‚µ1020ˆÈã‚È‚ç1023‚Å—}‚¦‚é
    }

    if (att10x == 1) {                            // ƒAƒbƒeƒl[ƒ^—L
      rangeMaxDisp = 100 * (rangeMax * lsb50V);   // •\Ž¦”ÍˆÍ‚Íƒf[ƒ^[‚ÅŒˆ‚ß‚éB‚Â‚Ü‚èãŒÀ‚ÍADC‚Ìƒtƒ‹ƒXƒP[ƒ‹‚Ü‚Å
      rangeMinDisp = 100 * (rangeMin * lsb50V);   // ‰ºŒÀ‚Í‘ª’èŒ‹‰Ê‚É‚æ‚é‚ªAÅ’á‚Å‚àƒ[ƒ
    } else {                                      // ƒAƒbƒeƒl[ƒ^–³‚µ
      rangeMaxDisp = 100 * (rangeMax * lsb5V); 
      rangeMinDisp = 100 * (rangeMin * lsb5V);
    }
  } else {                                   // ŒÅ’èƒŒƒ“ƒW‚È‚ç
                                             // •K—v‚Èˆ—‚ð‚±‚±‚É‘‚­i¡‚Ì‚Æ‚±‚ë–³‚µj
  }

  // ƒgƒŠƒKˆÊ’u‚ð’T‚·
  for (trigP = ((REC_LENGTH / 2) - 51); trigP < ((REC_LENGTH / 2) + 50); trigP++) { // ƒf[ƒ^[”ÍˆÍ‚Ì’†‰›‚ÅA’†‰›’l‚ðŒ×‚¢‚Å‚¢‚éƒ|ƒCƒ“ƒg‚ð’T‚·
    if (trigD == 0) {                        // ƒgƒŠƒK•ûŒü‚ª0i³ƒgƒŠƒKj‚È‚ç
      if ((waveBuff[trigP - 1] < (dataMax + dataMin) / 2) && (waveBuff[trigP] >= (dataMax + dataMin) / 2)) {
        break;                              // —§‚¿ã‚ª‚èƒgƒŠƒKŒŸoI
      }
    } else {                                // 0‚Å‚È‚©‚Á‚½‚çi•‰ƒgƒŠƒKj
      if ((waveBuff[trigP - 1] > (dataMax + dataMin) / 2) && (waveBuff[trigP] <= (dataMax + dataMin) / 2)) {
        break;
      }                                    // —§‰º‚èƒgƒŠƒKŒŸoI
    }
  }
  trigSync = true;
  if (trigP >= ((REC_LENGTH / 2) + 50)) {  // ƒgƒŠƒK‚ªŒ©‚Â‚©‚ç‚È‚©‚Á‚½‚ç’†‰›‚É‚µ‚Ä‚¨‚­
    trigP = (REC_LENGTH / 2);
    trigSync = false;                      // Unsync•\Ž¦—pƒtƒ‰ƒO
  }
}

void startScreen() {                 // ŠJŽnŽž‚Ì‰æ–Ê•\Ž¦
  display.clearDisplay();
  display.setTextSize(2);            // •¶Žš‚ð2”{Šp‚ÅA
  display.setTextColor(WHITE);       //
  display.setCursor(10, 15);         //
  display.println(F("DSO start"));   // ŠJŽn‰æ–Ê•\Ž¦
  display.setCursor(10, 35);         //
  display.println(F("    v0.8"));
  display.display();                 // •\Ž¦
  delay(1000);
  display.clearDisplay();
  display.setTextSize(1);            // ˆÈ~‚Í•W€•¶ŽšƒTƒCƒY
}

void dispHold() {                            // ‰æ–Ê‚ÉHold‚ð•\Ž¦
  display.fillRect(32, 12, 24, 8, BLACK);    // 4•¶Žš•ª•“h‚è
  display.setCursor(32, 12);
  display.print(F("Hold"));                  // Hold •\Ž¦
  display.display();                         //
}

void dispInf() {                             // ŠeŽíî•ñ•\Ž¦
  float voltage;
  // ‚’¼Š´“x•\Ž¦
  display.setCursor(2, 0);                   // ‰æ–Ê‚Ì¶ã‚É
  display.print(vScale);                     // ‚’¼Š´“xíŽž
  if (scopeP == 0) {                         // ƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
    display.drawFastHLine(0, 7, 27, WHITE);  // ‰º‘¤˜gü‚ð•\Ž¦
    display.drawFastVLine(0, 5, 2, WHITE);
    display.drawFastVLine(26, 5, 2, WHITE);
  }

  // …•½Š´“x•\Ž¦
  display.setCursor(34, 0);                  //
  display.print(hScale);                     // ‰¡Ž²ƒXƒP[ƒ‹(time/div)•\Ž¦
  if (scopeP == 1) {                         // ƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
    display.drawFastHLine(32, 7, 33, WHITE); // ‰º‘¤˜gü‚ð•\Ž¦
    display.drawFastVLine(32, 5, 2, WHITE);
    display.drawFastVLine(64, 5, 2, WHITE);
  }

  // ƒgƒŠƒK‹É«•\Ž¦
  display.setCursor(75, 0);                  // ”gŒ`‚Ì’†‰›ã‚É
  if (trigD == 0) {
    display.print(char(0x18));               // ƒgƒŠƒK‹É«•\Ž¦ª
  } else {
    display.print(char(0x19));               //               «
  }
  if (scopeP == 2) {      // ƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
    display.drawFastHLine(71, 7, 13, WHITE); // ‰º‘¤˜gü‚ð•\Ž¦
    display.drawFastVLine(71, 5, 2, WHITE);
    display.drawFastVLine(83, 5, 2, WHITE);
  }

  // •½‹Ï“dˆ³•\Ž¦
  if (att10x == 1) {                         // 10”{ƒAƒbƒeƒl[ƒ^[‚ª“ü‚Á‚Ä‚¢‚½‚ç
    voltage = dataAve * lsb50V / 10.0;       // 50VƒŒƒ“ƒW‚ÌŠ´“xŒW”‚Å“dˆ³ŒvŽZ
  } else {
    voltage = dataAve * lsb5V / 10.0;        // 5VƒŒƒ“ƒW‚ÌŠ´“xŒW”‚Å“dˆ³ŒvŽZ
  }
  dtostrf(voltage, 4, 2, chrBuff);           // x.xx Œ`Ž®‚É•ÏŠ·
  display.setCursor(98, 0);                  // ‰æ–Ê‚Ì‰Eã‚É
  display.print(chrBuff);                    // “dˆ³‚Ì•½‹Ï’l‚ð•\Ž¦
  //  display.print(saveTimer);                  // ƒfƒoƒbƒO—p‚Ì•\Ž¦‚Í‚±‚±‚ª•Ö—˜

  // cŽ²–Ú·‚è•\Ž¦
  voltage = rangeMaxDisp / 100.0;            // Max“dˆ³‚ðŠ·ŽZ
  if (vRange == 1 || vRange > 4) {           // Š´“x‚ª5VˆÈ‰º‚à‚µ‚­‚ÍAuto5V‚È‚ç
    dtostrf(voltage, 4, 2, chrBuff);         //  .* Œ`Ž®‚É•ÏŠ·
  } else {                                   //
    dtostrf(voltage, 4, 1, chrBuff);         // *. Œ`Ž®‚É•ÏŠ·
  }
  display.setCursor(0, 9);
  display.print(chrBuff);                    // Max’l•\Ž¦

  voltage = (rangeMaxDisp + rangeMinDisp) / 200.0; // ’†‰›’l‚ðŒvŽZ
  if (vRange == 1 || vRange > 4) {           // Š´“x‚ª5VˆÈ‰º‚à‚µ‚­‚ÍAuto5V‚È‚ç
    dtostrf(voltage, 4, 2, chrBuff);         // ¬”“_ˆÈ‰º2Œ…
  } else {                                   //
    dtostrf(voltage, 4, 1, chrBuff);         // ¬”“_ˆÈ‰º1Œ…
  }
  display.setCursor(0, 33);
  display.print(chrBuff);                    // ’†S’l•\Ž¦

  voltage = rangeMinDisp / 100.0;            // Min’l‚ðŒvŽZ
  if (vRange == 1 || vRange > 4) {           // Š´“x‚ª5VˆÈ‰º‚à‚µ‚­‚ÍAuto5V‚È‚ç
    dtostrf(voltage, 4, 2, chrBuff);         // ”“_ˆÈ‰º2Œ…
  } else {
    dtostrf(voltage, 4, 1, chrBuff);         // ¬”“_ˆÈ‰º1Œ…
  }
  display.setCursor(0, 57);
  display.print(chrBuff);                    // Min’l•\Ž¦

  // ƒgƒŠƒKŒŸoƒ~ƒX•\Ž¦
  if (trigSync == false) {                   // ƒgƒŠƒK‚ÌŒŸo‚ÉŽ¸”s‚µ‚Ä‚¢‚½‚ç
    display.setCursor(60, 55);               // ‰æ–Ê‚Ì’†‰›‰º‚É
    display.print(F("Unsync"));              // Unsync ‚ð•\Ž¦
  }
}

void plotData() {                    // ”z—ñ‚Ì’l‚ÉŠî‚Ã‚«ƒf[ƒ^[‚ðƒvƒƒbƒg
  long y1, y2;
  for (int x = 0; x <= 98; x++) {
    y1 = map(waveBuff[x + trigP - 50], rangeMin, rangeMax, 63, 9); // ƒvƒƒbƒgÀ•W‚Ö•ÏŠ·
    y1 = constrain(y1, 9, 63);                                     // ‚Í‚Ýo‚µ•”‚Í’×‚·
    y2 = map(waveBuff[x + trigP - 49], rangeMin, rangeMax, 63, 9); //
    y2 = constrain(y2, 9, 63);                                     //
    display.drawLine(x + 27, y1, x + 28, y2, WHITE);               // “_ŠÔ‚ðü‚ÅŒ‹‚Ô
  }
}

void saveEEPROM() {                    // ƒ{ƒ^ƒ“‘€ì‚ªI‚í‚Á‚Ä­‚µ‘Ò‚Á‚Ä‚©‚çAEEPROM‚ÉÝ’è’l‚ð•Û‘¶
  if (paraChanged == true) {           // ‚à‚µƒpƒ‰ƒ[ƒ^•ÏX‚ª‚ ‚Á‚½ê‡‚Í
    saveTimer = saveTimer - timeExec;  // ƒJƒEƒ“ƒgƒ_ƒEƒ“ƒ^ƒCƒ}[XV
    if (saveTimer < 0) {               // ƒ^ƒCƒ€ƒAƒbƒv‚µ‚½‚ç
      paraChanged = false;             // ƒpƒ‰ƒ[ƒ^[•ÏXƒtƒ‰ƒOƒNƒŠƒA
      EEPROM.write(0, vRange);        // Œ»Ý‚ÌÝ’èó‘Ô‚ð•Û‘¶
      EEPROM.write(1, hRange);
      EEPROM.write(2, trigD);
      EEPROM.write(3, scopeP);
    }
  }
}

void loadEEPROM() {                // EEPROM‚É•Û‘¶‚µ‚½Ý’è’l‚ð“Ç‚Ýo‚·
  int x;
  x = EEPROM.read(0);             // vRange
  if ((x < 0) || (x > 9)) {        // 0-9‚Ì”ÍˆÍŠO‚¾‚Á‚½‚ç
    x = 3;                         // ƒfƒtƒHƒ‹ƒg’lÝ’è
  }
  vRange = x;

  x = EEPROM.read(1);             // hRange
  if ((x < 0) || (x > 7)) {        // 0-9‚Ì”ÍˆÍŠO‚¾‚Á‚½‚ç
    x = 3;                         // ƒfƒtƒHƒ‹ƒg’lÝ’è
  }
  hRange = x;
  x = EEPROM.read(2);             // trigD
  if ((x < 0) || (x > 1)) {        // 0-9‚Ì”ÍˆÍŠO‚¾‚Á‚½‚ç
    x = 1;                         // ƒfƒtƒHƒ‹ƒg’lÝ’è
  }
  trigD = x;
  x = EEPROM.read(3);             // scopeP
  if ((x < 0) || (x > 2)) {        // 0-9‚Ì”ÍˆÍŠO‚¾‚Á‚½‚ç
    x = 1;                         // ƒfƒtƒHƒ‹ƒg’lÝ’è
  }
  scopeP = x;
}

void pin2IRQ() {                   // Pin2(int0)Š„ž‚Ý‚Ìˆ—
//@‘€ìƒ{ƒ^ƒ“iƒ^ƒNƒgƒXƒCƒbƒ`j‚Ìpin8,9,10,11‚Íƒ_ƒCƒI[ƒh‚Å‘©‚Ë‚ÄPin2‚É
//@Ú‘±‚³‚ê‚Ä‚¢‚éB‚Â‚Ü‚è‚¢‚¸‚ê‚©‚Ìƒ{ƒ^ƒ“‚ª‰Ÿ‚³‚ê‚ê‚Î‚±‚±‚Ìƒ‹[ƒ`ƒ“‚ª”­“®B

  int x;                           // ƒ|[ƒgî•ñ•ÛŽ•Ï”
  x = PINB;                        // ƒ|[ƒgB‚Ìî•ñ‚ð“Ç‚Þ

  if ( (x & 0x07) != 0x07) {       // ‰ºˆÊ3ƒrƒbƒg‚ª‘S•”High‚Å–³‚¯‚ê‚Îi‚Ç‚ê‚©‚ª‰Ÿ‚³‚ê‚Ä‚¢‚½‚çj
    saveTimer = 5000;              // EEPROM•Û‘¶ƒ^ƒCƒ}[ƒZƒbƒg(ms’PˆÊ‚ÅÝ’èj
    paraChanged = true;            // ƒpƒ‰ƒ[ƒ^•Ï‰»—L‚èƒtƒ‰ƒOON
  }

  if ((x & 0x01) == 0) {
    scopeP++;
    if (scopeP > 2) {
      scopeP = 0;
    }
  }

  if ((x & 0x02) == 0) {           // UPƒ{ƒ^ƒ“‚ª‰Ÿ‚³‚ê‚Ä‚¢‚ÄA
    if (scopeP == 0) {             // ‚’¼ƒŒƒ“ƒW‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      vRange++;
      if (vRange > 9) {
        vRange = 9;
      }
    }
    if (scopeP == 1) {             // …•½ƒŒƒ“ƒW‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      hRange++;
      if (hRange > 7) {
        hRange = 7;
      }
    }
    if (scopeP == 2) {             // ƒgƒŠƒK•ûŒüƒ{ƒ^ƒ“‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      trigD = 0;                   // ƒvƒ‰ƒXƒgƒŠƒK
    }
  }

  if ((x & 0x04) == 0) {           // DOWNƒ{ƒ^ƒ“‚ª‰Ÿ‚³‚ê‚Ä‚¢‚ÄA
    if (scopeP == 0) {             // ‚’¼ƒŒƒ“ƒW‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      vRange--;
      if (vRange < 0) {
        vRange = 0;
      }
    }
    if (scopeP == 1) {             // …•½ƒŒƒ“ƒW‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      hRange--;
      if (hRange < 0) {
        hRange = 0;
      }
    }
    if (scopeP == 2) {             // ƒgƒŠƒK•ûŒüƒ{ƒ^ƒ“‚ÉƒXƒR[ƒv‚ª“–‚½‚Á‚Ä‚¢‚½‚ç
      trigD = 1;                   // ƒ}ƒCƒiƒXƒgƒŠƒK
    }
  }

  if ((x & 0x08) == 0) {           // HOLDƒ{ƒ^ƒ“‚ª‰Ÿ‚³‚ê‚Ä‚¢‚½‚ç
    hold = ! hold;                 // ƒtƒ‰ƒO”½“]
  }
}
