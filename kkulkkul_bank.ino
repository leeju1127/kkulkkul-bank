#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_GC9A01A.h>
#include <Adafruit_SSD1306.h>
#include <DFRobotDFPlayerMini.h>

// ===== 와이파이는 코드에 쓰지 않아요 =====
//  저장된 와이파이가 없거나 못 붙으면 저금통이 'KKULKKUL-xxxx' 와이파이를 만들어요.
//  폰으로 접속하면 설정 화면이 뜨고, 거기서 와이파이와 꿀꿀이 코드를 저장해요.
//  (설정 화면이 안 뜨면 사파리에서 192.168.4.1)
const int  MAX_NETS = 5;                 // 기억할 와이파이 개수
const unsigned long PORTAL_MS = 180000;  // 설정 모드 유지 시간 (3분)
const int VOLUME = 25;                   // 소리 크기 0~30

// ===== 표정 단계 (목표 대비 %) =====
//  1단계 0~30% / 2단계 31~70% / 3단계 71~99% / 목표 달성 100%
const int STAGE2_FROM = 31;
const int STAGE3_FROM = 71;

// ===== MicroSD mp3 폴더 =====
//  0001.mp3 : 짧은 '꿀'      (1단계 입금)
//  0002.mp3 : '꿀꿀!'        (2단계 입금)
//  0003.mp3 : 신나는 멜로디  (3단계 입금)
//  0004.mp3 : 팡파레         (목표 달성)

// 화면 색이 이상하게 나오면(분홍이 하늘색 등) 0 <-> 1 바꿔 보세요
#define SWAP_RB 0

// 서버 주소 (Firebase Realtime Database)
const char* DB_HOST = "https://test-bank-6bab9-default-rtdb.asia-southeast1.firebasedatabase.app";
// 설정 화면에서 코드를 넣기 전까지 쓸 기본 꿀꿀이 코드 (비워 두면 처음에 꼭 입력해야 함)
const char* DEFAULT_PIG = "w2xdbamxumd4";

#define TFT_CS  D10
#define TFT_DC  D9
#define TFT_RST D8
#define DF_BUSY D2

Adafruit_GC9A01A tft(TFT_CS, TFT_DC, TFT_RST);
Adafruit_SSD1306 oled(128, 32, &Wire, -1);
DFRobotDFPlayerMini dfp;
bool dfOK = false;
bool busyCheck = false;          // 재생 명령 뒤 BUSY 핀으로 실제 재생 여부 확인
unsigned long busyCheckAt = 0;

// ---------- 색 ----------
uint16_t rgbColor(uint8_t r, uint8_t g, uint8_t b) {
  return SWAP_RB ? tft.color565(b, g, r) : tft.color565(r, g, b);
}
uint16_t C_BG, C_INK, C_WHITE, C_SNOUT_LINE, C_SNOUT, C_BLUSH, C_MOUTH,
         C_TONGUE, C_YELLOW, C_ORANGE, C_HEART;

void initColors() {
  C_BG = rgbColor(255, 163, 168);          // 복숭아 분홍
  C_INK = rgbColor(80, 38, 55);
  C_WHITE = rgbColor(255, 255, 255);
  C_SNOUT_LINE = rgbColor(218, 70, 98);
  C_SNOUT = rgbColor(255, 124, 138);
  C_BLUSH = rgbColor(244, 86, 104);
  C_MOUTH = rgbColor(150, 40, 70);
  C_TONGUE = rgbColor(255, 140, 170);
  C_YELLOW = rgbColor(255, 205, 60);
  C_ORANGE = rgbColor(255, 150, 50);
  C_HEART = rgbColor(238, 52, 80);
}

// ===== 도트 스프라이트 ('.' = 투명) =====
const char* const EYE_OPEN[] = {
  ".####.",
  "######",
  "#WW###",
  "#WW###",
  "######",
  ".####.",
};
const char* const EYE_BIG[] = {
  "..####..",
  ".######.",
  "#WW#####",
  "#WW#####",
  "########",
  "#####W##",
  ".######.",
  "..####..",
};
const char* const EYE_SLEEPY[] = {
  "########",
  ".######.",
  "..####..",
};
const char* const EYE_CLOSED[] = {
  "#......#",
  ".######.",
};
const char* const EYE_SMILE[] = {
  "..###..",
  ".#...#.",
  "#.....#",
};
const char* const EYE_STAR[] = {
  "...Y...",
  "..YYY..",
  "YYYYYYY",
  ".YYYYY.",
  "..YYY..",
  ".YY.YY.",
  ".O...O.",
};
const char* const EYE_HEART[] = {
  ".RR.RR.",
  "RWRRRRR",
  "RRRRRRR",
  ".RRRRR.",
  "..RRR..",
  "...R...",
};
const char* const SNOUT[] = {
  "..PPPPPPPPPP..",
  ".PppppppppppP.",
  "PppppppppppppP",
  "PpppPPppPPpppP",
  "PpppPPppPPpppP",
  "PpppPPppPPpppP",
  "PppppppppppppP",
  ".PppppppppppP.",
  "..PPPPPPPPPP..",
};
const char* const BLUSH[] = {
  ".bbbb.",
  "bbbbbb",
  ".bbbb.",
};
const char* const MOUTH_FROWN[] = {
  ".###.",
  "#...#",
};
const char* const MOUTH_SMILE[] = {
  "#...#",
  ".###.",
};
const char* const MOUTH_O[] = {
  ".###.",
  "#rrr#",
  "#rrr#",
  ".###.",
};
const char* const MOUTH_GRIN[] = {
  "#######",
  "#rrrrr#",
  ".#rtr#.",
  "..###..",
};
const char* const MOUTH_BIG[] = {
  "#########",
  "#rrrrrrr#",
  "#rrrrrrr#",
  ".#rtttr#.",
  "..#####..",
};
const char* const MOUTH_W[] = {
  "#..#..#",
  ".##.##.",
};
const char* const SPARK[] = {
  "..W..",
  "..W..",
  "WWYWW",
  "..W..",
  "..W..",
};
const char* const SPARK_S[] = {
  ".Y.",
  "YWY",
  ".Y.",
};

uint16_t colorOf(char ch) {
  switch (ch) {
    case '#': return C_INK;
    case 'W': return C_WHITE;
    case 'P': return C_SNOUT_LINE;
    case 'p': return C_SNOUT;
    case 'b': return C_BLUSH;
    case 'r': return C_MOUTH;
    case 't': return C_TONGUE;
    case 'Y': return C_YELLOW;
    case 'O': return C_ORANGE;
    case 'R': return C_HEART;
  }
  return C_BG;
}

// 스프라이트를 (cx, cy) 중심에 한 칸 b px로 그림
void drawSprite(const char* const* rows, int n, int cx, int cy, int b) {
  int w = strlen(rows[0]);
  int x0 = cx - (w * b) / 2, y0 = cy - (n * b) / 2;
  for (int j = 0; j < n; j++)
    for (int i = 0; i < w; i++) {
      char ch = rows[j][i];
      if (ch != '.') tft.fillRect(x0 + i * b, y0 + j * b, b, b, colorOf(ch));
    }
}
#define DRAW(name, cx, cy)       drawSprite(name, sizeof(name) / sizeof(name[0]), cx, cy, 5)
#define DRAWB(name, cx, cy, b)   drawSprite(name, sizeof(name) / sizeof(name[0]), cx, cy, b)

// ---------- 상태 ----------
enum { MOOD_IDLE, MOOD_BLINK, MOOD_REACT, MOOD_SMILE };
const int GOAL_STAGE = 4;

long balance = -1, goal = 0;
int stage = 1;            // 1, 2, 3, 4(목표 달성)
int shownKey = -1;        // 지금 화면에 그려진 표정 (stage*10 + mood)
int pollCount = 0;
bool reacting = false;
unsigned long lastPoll = 0, reactUntil = 0, nextBlink = 0;

const int EYE_L = 80, EYE_R = 160, EYE_Y = 88;   // 눈 위치

// ================= 표정 =================
void baseFace() {                      // 볼 + 코
  DRAW(BLUSH, 48, 140);
  DRAW(BLUSH, 192, 140);
  DRAW(SNOUT, 120, 132);
}

void zzz() {
  tft.setTextColor(C_INK);
  tft.setTextSize(1); tft.setCursor(148, 50); tft.print("z");
  tft.setTextSize(2); tft.setCursor(158, 36); tft.print("z");
  tft.setTextSize(3); tft.setCursor(172, 18); tft.print("Z");
}

void drawEyes(int st, int eyeMood) {
  if (st == 1) {                                   // 졸린 눈
    if (eyeMood == MOOD_BLINK) { DRAW(EYE_CLOSED, EYE_L, EYE_Y + 4); DRAW(EYE_CLOSED, EYE_R, EYE_Y + 4); }
    else                       { DRAW(EYE_SLEEPY, EYE_L, EYE_Y + 4); DRAW(EYE_SLEEPY, EYE_R, EYE_Y + 4); }
  } else if (st == 2) {                            // 도트 눈동자 + 가끔 눈웃음
    if (eyeMood == MOOD_BLINK)      { DRAW(EYE_CLOSED, EYE_L, EYE_Y); DRAW(EYE_CLOSED, EYE_R, EYE_Y); }
    else if (eyeMood == MOOD_SMILE) { DRAW(EYE_SMILE, EYE_L, EYE_Y);  DRAW(EYE_SMILE, EYE_R, EYE_Y); }
    else                            { DRAW(EYE_OPEN, EYE_L, EYE_Y);   DRAW(EYE_OPEN, EYE_R, EYE_Y); }
  } else {                                         // 3단계: 눈웃음
    if (eyeMood == MOOD_BLINK) { DRAW(EYE_CLOSED, EYE_L, EYE_Y); DRAW(EYE_CLOSED, EYE_R, EYE_Y); }
    else                       { DRAW(EYE_SMILE, EYE_L, EYE_Y);  DRAW(EYE_SMILE, EYE_R, EYE_Y); }
  }
}

// 깜빡임: 눈 부분만 지우고 다시 그림 (화면 전체가 깜빡이지 않음)
void redrawEyes(int st, int eyeMood) {
  tft.fillRect(EYE_L - 22, EYE_Y - 22, 44, 44, C_BG);
  tft.fillRect(EYE_R - 22, EYE_Y - 22, 44, 44, C_BG);
  drawEyes(st, eyeMood);
}

void bigSparkles() {
  DRAW(SPARK, 48, 56);  DRAW(SPARK, 192, 56);
  DRAW(SPARK, 28, 108); DRAW(SPARK, 212, 108);
}

void goalBanner() {
  for (int a = 28; a <= 152; a += 4) {
    float r = a * PI / 180;
    tft.fillRect(120 + 110 * cos(r) - 2, 120 + 110 * sin(r) - 2, 5, 5, C_YELLOW);
  }
  const char* msg = "100% GOAL!";
  int16_t bx, by; uint16_t bw, bh;
  tft.setTextColor(C_INK);
  tft.setTextSize(2);
  tft.getTextBounds(msg, 0, 0, &bx, &by, &bw, &bh);   // 글자 폭을 재서 가운데 정렬
  tft.setCursor(120 - bw / 2 - bx, 188);
  tft.print(msg);
}

void drawFace(int st, int mood) {
  if (st == GOAL_STAGE) mood = MOOD_IDLE;      // 목표 달성은 표정 하나
  int key = st * 10 + mood;
  if (key == shownKey && mood != MOOD_REACT) return;
  shownKey = key;

  tft.fillScreen(C_BG);

  if (st == GOAL_STAGE) {                      // 100%: 하트 눈 + 축하
    DRAW(SPARK, 52, 58);  DRAW(SPARK, 188, 58);
    DRAW(SPARK, 30, 104); DRAW(SPARK, 210, 104);
    DRAW(SPARK_S, 90, 40); DRAW(SPARK_S, 150, 40); DRAW(SPARK_S, 120, 28);
    baseFace();
    DRAWB(EYE_HEART, EYE_L, EYE_Y, 6);
    DRAWB(EYE_HEART, EYE_R, EYE_Y, 6);
    DRAW(MOUTH_BIG, 120, 172);
    goalBanner();
    return;
  }

  baseFace();
  if (mood == MOOD_REACT) {                    // 입금 반응
    if (st == 1) {
      DRAW(EYE_BIG, EYE_L, EYE_Y); DRAW(EYE_BIG, EYE_R, EYE_Y);
      DRAW(MOUTH_O, 120, 170);
    } else if (st == 2) {
      DRAW(EYE_BIG, EYE_L, EYE_Y); DRAW(EYE_BIG, EYE_R, EYE_Y);
      DRAW(MOUTH_BIG, 120, 172);
    } else {
      bigSparkles();
      DRAWB(EYE_STAR, EYE_L, EYE_Y, 6); DRAWB(EYE_STAR, EYE_R, EYE_Y, 6);
      DRAW(MOUTH_BIG, 120, 172);
    }
  } else {                                     // 평소
    if (st == 1)      { zzz(); DRAW(MOUTH_FROWN, 120, 168); }
    else if (st == 2) { DRAW(MOUTH_SMILE, 120, 168); }
    else              { DRAW(MOUTH_GRIN, 120, 170); DRAW(SPARK_S, 200, 70); DRAW(SPARK_S, 44, 72); }
    drawEyes(st, MOOD_IDLE);
  }
}

int calcStage() {
  if (goal <= 0 || balance < 0) return 1;
  long p = balance * 100 / goal;
  if (p >= 100) return GOAL_STAGE;
  if (p >= STAGE3_FROM) return 3;
  if (p >= STAGE2_FROM) return 2;
  return 1;
}

void playStageSound(int st) {
  Serial.printf("효과음 재생: mp3/%04d.mp3\n", st);
  dfp.playMp3Folder(st);                        // 1~3단계: 0001~0003, 목표: 0004 (연결 확인 실패해도 일단 보냄)
  busyCheck = true;
  busyCheckAt = millis() + 400;
}

// 재생 명령 0.4초 뒤 BUSY 핀 확인: LOW면 실제로 재생 중
void reportBusy() {
  busyCheck = false;
  if (digitalRead(DF_BUSY) == LOW) Serial.println("소리 재생 중 확인 (BUSY LOW)");
  else Serial.println("재생 명령은 보냈지만 DFPlayer가 재생하지 않음 -> 5V 전원(B1·B2), SD카드, TX/RX, BUSY선 확인");
}

// ---------- OLED ----------
String won(long v) {
  String s = String(v);
  for (int i = s.length() - 3; i > 0; i -= 3) s = s.substring(0, i) + "," + s.substring(i);
  return s;
}
void showOled(String top) {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);
  oled.print(top);
  oled.setTextSize(2);
  oled.setCursor(0, 14);
  oled.print("W");
  oled.print(won(balance < 0 ? 0 : balance));
  oled.display();
}
void showStatus() {
  String top = "KKULKKUL BANK";
  if (goal > 0 && balance >= 0) top = "GOAL " + String(balance * 100 / goal) + "%";
  showOled(top);
}

// ---------- 저장 (전원이 꺼져도 남음) ----------
Preferences prefs;
String netS[MAX_NETS], netP[MAX_NETS];
int netCount = 0;
String pigCode = "";
String recentPig[5];                             // 최근에 연결한 꿀꿀이 코드 (시연용 빠른 선택)
int recentCount = 0;
String apiUrl = "";

void buildUrl() { apiUrl = String(DB_HOST) + "/devices/" + pigCode + "/now.json"; }

void loadSettings() {
  prefs.begin("kkul", true);
  netCount = prefs.getInt("n", 0);
  if (netCount < 0 || netCount > MAX_NETS) netCount = 0;
  for (int i = 0; i < netCount; i++) {
    netS[i] = prefs.getString(("s" + String(i)).c_str(), "");
    netP[i] = prefs.getString(("p" + String(i)).c_str(), "");
  }
  pigCode = prefs.getString("pig", DEFAULT_PIG);
  recentCount = constrain(prefs.getInt("rn", 0), 0, 5);
  for (int i = 0; i < recentCount; i++) recentPig[i] = prefs.getString(("c" + String(i)).c_str(), "");
  prefs.end();
  buildUrl();
  Serial.printf("저장된 와이파이 %d개, 꿀꿀이 코드 %s\n", netCount, pigCode.c_str());
}

void saveSettings() {
  prefs.begin("kkul", false);
  prefs.clear();
  prefs.putInt("n", netCount);
  for (int i = 0; i < netCount; i++) {
    prefs.putString(("s" + String(i)).c_str(), netS[i]);
    prefs.putString(("p" + String(i)).c_str(), netP[i]);
  }
  prefs.putString("pig", pigCode);
  prefs.putInt("rn", recentCount);
  for (int i = 0; i < recentCount; i++) prefs.putString(("c" + String(i)).c_str(), recentPig[i]);
  prefs.end();
}

void rememberPig(const String& code) {           // 최근 코드 맨 앞에 (중복 제거, 최대 5개)
  String t[5]; int c = 0;
  t[c++] = code;
  for (int i = 0; i < recentCount && c < 5; i++) if (recentPig[i] != code) t[c++] = recentPig[i];
  for (int i = 0; i < c; i++) recentPig[i] = t[i];
  recentCount = c;
}

void saveNetworksOnly() {                        // 꿀꿀이 코드는 그대로 두고 와이파이만 저장
  String keep = pigCode;
  prefs.begin("kkul", true);
  String savedPig = prefs.getString("pig", "");
  prefs.end();
  pigCode = savedPig;
  saveSettings();
  pigCode = keep;
}

// 새 와이파이를 맨 앞에 저장 (같은 이름이면 비밀번호만 갱신, 넘치면 오래된 것 삭제)
void addNetwork(const String& ssid, const String& pass) {
  String ts[MAX_NETS], tp[MAX_NETS];
  int c = 0;
  ts[c] = ssid; tp[c] = pass; c++;
  for (int i = 0; i < netCount && c < MAX_NETS; i++)
    if (netS[i] != ssid) { ts[c] = netS[i]; tp[c] = netP[i]; c++; }
  for (int i = 0; i < c; i++) { netS[i] = ts[i]; netP[i] = tp[i]; }
  netCount = c;
}

String cleanPig(String v) {                 // 대문자·하이픈·공백 정리
  v.toLowerCase();
  String out = "";
  for (int i = 0; i < (int)v.length(); i++) {
    char ch = v[i];
    if ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9')) out += ch;
  }
  return out;
}

// ---------- OLED 안내 (4줄) ----------
void showLines(const char* a, const char* b = "", const char* c = "", const char* d = "") {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);
  oled.setTextSize(1);
  oled.setCursor(0, 0);  oled.print(a);
  oled.setCursor(0, 8);  oled.print(b);
  oled.setCursor(0, 16); oled.print(c);
  oled.setCursor(0, 24); oled.print(d);
  oled.display();
}

// ---------- 와이파이 연결 ----------
// 와이파이 하나에 12초 동안 연결 시도
void stopLiveAP();
bool connectOne(const String& ssid, const String& pass) {
  stopLiveAP();
  WiFi.mode(WIFI_STA);
  showLines("WIFI...", ssid.c_str());
  Serial.printf("와이파이 연결 시도: %s\n", ssid.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());
  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t < 12000) delay(300);
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("와이파이 연결됨: %s\n", ssid.c_str());
    return true;
  }
  WiFi.disconnect();
  delay(200);
  return false;
}

// 기억하는 와이파이 중 지금 잡히는 것(신호 센 순)부터, 그다음 안 잡히는 것까지 차례로 시도
bool connectKnown() {
  if (netCount == 0) return false;
  stopLiveAP();
  WiFi.mode(WIFI_STA);
  showLines("WIFI SCAN...");
  int n = WiFi.scanNetworks();

  int order[MAX_NETS], oc = 0;
  bool used[MAX_NETS] = { false };
  while (true) {
    int best = -1, bestRssi = -1000;
    for (int k = 0; k < netCount; k++) {
      if (used[k]) continue;
      for (int j = 0; j < n; j++)
        if (WiFi.SSID(j) == netS[k] && WiFi.RSSI(j) > bestRssi) { best = k; bestRssi = WiFi.RSSI(j); }
    }
    if (best < 0) break;
    used[best] = true;
    order[oc++] = best;
  }
  for (int k = 0; k < netCount; k++) if (!used[k]) order[oc++] = k;
  WiFi.scanDelete();

  for (int i = 0; i < oc; i++) {
    int k = order[i];
    if (connectOne(netS[k], netP[k])) return true;
  }
  Serial.println("기억하는 와이파이에 연결 실패");
  return false;
}

// ---------- 설정 모드 (폰으로 와이파이 입력받기) ----------
WebServer server(80);
DNSServer dns;
String nearbyHtml = "";
bool portalSaved = false;
String portalNote = "";                          // 실패 이유 (설정 화면 맨 위에 표시)
String newSsid = "";                             // 방금 입력한 와이파이
String bakS[MAX_NETS], bakP[MAX_NETS];           // 실패하면 되돌릴 이전 목록
int bakCount = 0;
String bakPig = "";
bool apOn = false;                               // 연결된 상태에서도 설정 와이파이 켜 두기
int liveApply = 0;                               // 1: 코드만 바꿈  2: 와이파이 바꿈
int checkPig();
void startLiveAP();
void stopLiveAP();
void goOnline(int pigState);
void runPortal(const char* reason);

String apName() {
  uint64_t mac = ESP.getEfuseMac();
  char buf[24];
  sprintf(buf, "KKULKKUL-%04X", (unsigned)((mac >> 32) & 0xFFFF));
  return String(buf);
}

String htmlEsc(const String& v) {
  String o = "";
  for (int i = 0; i < (int)v.length(); i++) {
    char ch = v[i];
    if (ch == '<') o += "&lt;"; else if (ch == '>') o += "&gt;";
    else if (ch == '&') o += "&amp;"; else if (ch == '"') o += "&quot;";
    else o += ch;
  }
  return o;
}

const char PAGE_HEAD[] PROGMEM = R"HTML(<!doctype html><html lang="ko"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>꿀꿀이 와이파이 설정</title>
<style>
body{margin:0;background:#FFE3E5;color:#50263A;font-family:-apple-system,'Apple SD Gothic Neo',sans-serif}
.w{max-width:440px;margin:0 auto;padding:20px 16px 40px}
h1{font-size:24px;margin:8px 0 4px}p{margin:4px 0 14px;color:#8A5A68;font-size:14px;line-height:1.5}
.card{background:#fff;border:1px solid #F6C9CF;border-radius:18px;padding:16px;margin-bottom:14px}
.net{display:flex;align-items:center;gap:10px;padding:11px 12px;border:1px solid #F6C9CF;border-radius:12px;margin:6px 0;font-size:16px}
.net small{margin-left:auto;color:#B07C88}
label.t{display:block;font-size:13px;color:#8A5A68;margin:12px 0 6px}
input[type=text],input[type=password]{width:100%;box-sizing:border-box;height:48px;border:1.5px solid #F6C9CF;border-radius:12px;padding:0 12px;font-size:17px;background:#FFFBFB}
.hint{font-size:12.5px;color:#B07C88;margin-top:6px}
.warn{background:#FFF4E5;border-color:#F5B971;color:#7A4A10;font-size:14px;line-height:1.5}
.ok{background:#EAF7EE;border-color:#A9D8B8;color:#235C35;font-size:14px;line-height:1.5}
.chips{display:flex;flex-wrap:wrap;gap:6px}.chip{padding:8px 11px;border:1px solid #F6C9CF;border-radius:999px;background:#FFFBFB;font-size:14px;font-family:monospace}
.chk{display:flex;gap:8px;align-items:center;font-size:14px;margin-top:6px}
button{width:100%;height:54px;border:0;border-radius:16px;background:#DA4662;color:#fff;font-size:18px;font-weight:600;margin-top:6px}
</style></head><body><div class="w">)HTML";

void sendPage(const String& body) {
  String html = FPSTR(PAGE_HEAD);
  html += body;
  html += "</div></body></html>";
  server.send(200, "text/html; charset=utf-8", html);
}

String recentHtml() {                            // 최근 코드 버튼: 누르면 코드 칸에 채워짐
  if (recentCount == 0) return "";
  String h = "<label class='t'>최근 연결한 꿀꿀이</label><div class='chips'>";
  for (int i = 0; i < recentCount; i++) {
    String e = htmlEsc(recentPig[i]);
    h += "<span class='chip' onclick=\"document.getElementById('pig').value='" + e + "'\">" + e + "</span>";
  }
  return h + "</div>";
}

void handleRoot() {
  String saved = "";
  for (int i = 0; i < netCount; i++) saved += (i ? ", " : "") + htmlEsc(netS[i]);
  String b = "<h1>꿀꿀이 와이파이 설정</h1>";
  if (apOn) b += "<div class='card ok'>지금 <b>" + htmlEsc(WiFi.SSID()) + "</b>에 연결됨 · 꿀꿀이 <b>" + htmlEsc(pigCode) + "</b><br>"
                 "꿀꿀이 코드만 바꾸려면 와이파이 칸은 비워 두세요.</div>";
  b += "<p>꿀꿀이가 쓸 와이파이를 골라 주세요. 2.4GHz 와이파이만 연결돼요.</p>"
             "<form method='POST' action='/save'>";
  if (portalNote.length()) b += "<div class='card warn'>⚠️ " + portalNote + "</div>";
  b += "<div class='card'>";
  b += nearbyHtml.length() ? nearbyHtml : String("<p>주변 와이파이를 찾지 못했어요. 아래에 이름을 직접 써 주세요.</p>");
  b += "<label class='t'>와이파이 이름</label>"
       "<input type='text' id='s' name='s' autocapitalize='off' autocorrect='off' placeholder='목록에서 고르거나 직접 입력'>"
       "<div class='hint'>아이폰 핫스팟은 이 폰이 설정 와이파이에 접속해 있는 동안 목록에 안 보여요. 이름을 직접 써 주세요.</div>"
       "<label class='t'>비밀번호</label>"
       "<input type='password' name='p' autocapitalize='off' autocorrect='off'>"
       "<div class='hint'>아이폰 설정 → Wi-Fi → ⓘ → 암호(핫스팟은 개인용 핫스팟 → Wi-Fi 암호)에서 복사해 붙여넣으면 편해요.</div>"
       "</div><div class='card'>"
       "<label class='t'>꿀꿀이 코드 (12자리)</label>"
       "<input type='text' id='pig' name='pig' autocapitalize='off' autocorrect='off' value='" + htmlEsc(pigCode) + "'>"
       "<div class='hint'>꿀꿀은행 웹앱 → 사람 아이콘 → 꿀꿀이 코드 [복사]</div>" + recentHtml() +
       "</div><div class='card'>"
       "<p style='margin:0'>기억하는 와이파이: " + (saved.length() ? saved : String("없음")) + "</p>"
       "<label class='chk'><input type='checkbox' name='wipe' value='1'> 기억하는 와이파이 모두 지우기</label>"
       "</div><button type='submit'>" + String(apOn ? "적용하기" : "저장하고 바로 연결하기") + "</button></form>";
  sendPage(b);
}

void handleSave() {
  String ssid = server.arg("s"); ssid.trim();
  String pass = server.arg("p");
  String raw  = server.arg("pig"); raw.trim();
  String pig  = cleanPig(raw);
  bool wipe   = server.arg("wipe") == "1";

  // 입력 확인: 문제 있으면 아무것도 바꾸지 않고 다시 입력 화면으로
  String err = "";
  if (raw.length() && pig.length() != 12)          err = "꿀꿀이 코드는 영문·숫자 12자리예요. (입력: " + htmlEsc(raw) + ")";
  else if (!raw.length() && pigCode.length() != 12) err = "꿀꿀이 코드를 입력해 주세요.";
  else if (!ssid.length() && (wipe || netCount == 0)) err = "와이파이 이름을 입력해 주세요.";
  if (err.length()) {
    sendPage("<h1>다시 확인해 주세요</h1><div class='card warn'>" + err + "</div>"
             "<button onclick=\"location.href='/'\">← 다시 입력하기</button>");
    return;
  }

  // 실패하면 되돌릴 수 있게 지금 상태를 기억
  bakPig = pigCode;
  bakCount = netCount;
  for (int i = 0; i < netCount; i++) { bakS[i] = netS[i]; bakP[i] = netP[i]; }

  if (wipe) netCount = 0;
  if (ssid.length()) addNetwork(ssid, pass);     // 새 와이파이가 맨 앞
  if (pig.length() == 12) pigCode = pig;
  newSsid = ssid;

  if (apOn && !ssid.length()) {                    // 연결된 상태에서 코드만 바꿈 → 바로 확인하고 결과 표시
    int pg = checkPig();
    if (pg == 0) {
      String bad = pigCode;
      pigCode = bakPig;
      sendPage("<h1>코드를 찾지 못했어요</h1><div class='card warn'>꿀꿀이 코드 <b>" + htmlEsc(bad) +
               "</b>가 서버에 없어요. 웹앱에서 다시 복사해 주세요. 꿀꿀이는 <b>" + htmlEsc(pigCode) + "</b> 그대로예요.</div>"
               "<button onclick=\"location.href='/'\">← 다시 입력하기</button>");
      return;
    }
    sendPage("<h1>바꿨어요!</h1><div class='card ok'>이제 꿀꿀이 <b>" + htmlEsc(pigCode) + "</b>의 잔액을 보여줘요.</div>"
             "<p>입금 시연을 하려면 폰을 원래 와이파이(또는 데이터)로 돌려 주세요. 다른 계정으로 또 바꾸려면 언제든 KKULKKUL 와이파이에 다시 접속하면 돼요.</p>"
             "<button onclick=\"location.href='/'\">← 설정 화면으로</button>");
    portalNote = "";
    liveApply = 1;
    return;
  }

  String b = "<h1>바로 연결해 볼게요!</h1><div class='card'>";
  if (ssid.length()) b += "<p>꿀꿀이가 지금 <b>" + htmlEsc(ssid) + "</b>에 연결하고</p>";
  else               b += "<p>꿀꿀이가 기억하는 와이파이로 연결하고</p>";
  b += "<p>꿀꿀이 코드 <b>" + htmlEsc(pigCode) + "</b>를 확인해요.</p></div>"
       "<div class='card'><p><b>꿀꿀이 OLED 화면을 봐 주세요.</b></p>"
       "<p>✅ <b>CONNECTED / PIG OK</b> → 끝! 폰은 원래 와이파이로 돌아가세요.</p>"
       "<p>❌ <b>WIFI FAILED</b> 또는 <b>CODE NOT FOUND</b> → " +
       String(apOn ? "원래 와이파이·코드로 돌아가요. KKULKKUL에 다시 접속해서 고쳐 주세요."
                   : "설정 와이파이(KKULKKUL)가 다시 열려요. 다시 접속해서 고쳐 주세요.") + "</p></div>";
  if (ssid.length()) b += "<p>아이폰 핫스팟이라면 지금 핫스팟을 켜 두세요(호환성 최대화 ON).</p>";
  sendPage(b);
  if (apOn) liveApply = 2; else portalSaved = true;
}

void drawSetupFace() {
  drawFace(2, MOOD_IDLE);
  shownKey = -1;
  const char* msg = "WiFi?";
  int16_t bx, by; uint16_t bw, bh;
  tft.setTextColor(C_INK);
  tft.setTextSize(3);
  tft.getTextBounds(msg, 0, 0, &bx, &by, &bw, &bh);
  tft.setCursor(120 - bw / 2 - bx, 28);
  tft.print(msg);
}

// 설정용 와이파이를 열고, 저장 버튼이 눌리거나 시간이 지날 때까지 기다림
bool openPortal(const String& reason) {
  String ap = apName();
  Serial.printf("설정 모드 (%s): %s 에 접속 → 192.168.4.1\n", reason.c_str(), ap.c_str());
  stopLiveAP();
  drawSetupFace();
  showLines("SETUP MODE", ap.c_str(), "open 192.168.4.1", reason.c_str());

  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);

  // 주변 와이파이 목록 (중복 이름 제외, 최대 12개)
  int n = WiFi.scanNetworks();
  nearbyHtml = "";
  String seen = "|";
  int shown = 0;
  for (int i = 0; i < n && shown < 12; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || seen.indexOf("|" + s + "|") >= 0) continue;
    seen += s + "|";
    int r = WiFi.RSSI(i);
    String bars = r > -60 ? "●●●" : r > -75 ? "●●○" : "●○○";
    String e = htmlEsc(s);
    nearbyHtml += "<label class='net'><input type='radio' name='pick' onclick=\"document.getElementById('s').value=this.value\" value=\"" + e + "\"> " + e + "<small>" + bars + "</small></label>";
    shown++;
  }
  WiFi.scanDelete();

  WiFi.softAP(ap.c_str());                       // 비밀번호 없는 설정용 와이파이
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());           // 어떤 주소로 가도 설정 화면으로
  registerRoutes();
  server.begin();

  portalSaved = false;
  unsigned long t0 = millis();
  while (!portalSaved && millis() - t0 < PORTAL_MS) {
    dns.processNextRequest();
    server.handleClient();
    if (Serial.available()) {                      // 설정 모드에서도 1~4 입력으로 소리 테스트
      char c = Serial.read();
      if (c >= '1' && c <= '4') playStageSound(c - '0');
    }
    if (busyCheck && millis() > busyCheckAt) reportBusy();
    delay(2);
  }
  if (portalSaved) {                               // 안내 페이지 마저 보내기
    unsigned long t1 = millis();
    while (millis() - t1 < 1500) { server.handleClient(); delay(2); }
  }
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  delay(200);
  return portalSaved;
}

// 서버에 이 꿀꿀이 코드가 있는지 확인: 1 있음 / 0 없음 / -1 확인 못 함
int checkPig() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(6000);
  String url = String(DB_HOST) + "/devices/" + pigCode + ".json?shallow=true";
  if (!http.begin(client, url)) return -1;
  int code = http.GET();
  String body = (code == 200) ? http.getString() : "";
  http.end();
  body.trim();
  Serial.printf("꿀꿀이 코드 확인 HTTP %d: %s\n", code, body.c_str());
  if (code != 200) return -1;
  return (body.length() == 0 || body == "null") ? 0 : 1;
}

// 연결 성공 → 새 설정으로 처음부터 다시 읽기 (재부팅 없음)
void goOnline(int pigState) {
  rememberPig(pigCode);
  saveSettings();
  buildUrl();
  balance = -1; goal = 0; stage = 1;
  reacting = false; shownKey = -1; lastPoll = 0;
  showLines("CONNECTED!", WiFi.SSID().c_str(), pigState == 1 ? "PIG OK" : "PIG ? (server)", pigCode.c_str());
  Serial.printf("연결 완료: %s / 꿀꿀이 %s\n", WiFi.SSID().c_str(), pigCode.c_str());
  drawFace(1, MOOD_SMILE);
  playStageSound(1);
  delay(2000);
  drawFace(1, MOOD_IDLE);
  startLiveAP();                                   // 다른 계정으로 바꿀 수 있게 설정 와이파이 다시 켜기
}

// ---------- 연결된 뒤에도 켜 두는 설정 와이파이 ----------
void registerRoutes() {
  static bool done = false;
  if (done) return;
  server.on("/", handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.onNotFound(handleRoot);                 // 아이폰 자동 팝업(captive)용
  done = true;
}

void startLiveAP() {
  if (apOn || WiFi.status() != WL_CONNECTED) return;
  int n = WiFi.scanNetworks();                   // 주변 와이파이 목록 갱신
  nearbyHtml = "";
  String seen = "|";
  for (int i = 0, shown = 0; i < n && shown < 12; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0 || seen.indexOf("|" + s + "|") >= 0) continue;
    seen += s + "|";
    String e = htmlEsc(s);
    nearbyHtml += "<label class='net'><input type='radio' name='pick' onclick=\"document.getElementById('s').value=this.value\" value=\"" + e + "\"> " + e + "</label>";
    shown++;
  }
  WiFi.scanDelete();
  WiFi.mode(WIFI_AP_STA);                        // 연결은 유지한 채 설정 와이파이 추가
  WiFi.softAP(apName().c_str());
  delay(200);
  dns.start(53, "*", WiFi.softAPIP());
  registerRoutes();
  server.begin();
  apOn = true;
  Serial.printf("설정 와이파이 켜 둠: %s → 192.168.4.1 (언제든 계정 바꾸기)\n", apName().c_str());
}

void stopLiveAP() {
  if (!apOn) return;
  server.stop();
  dns.stop();
  WiFi.softAPdisconnect(true);
  apOn = false;
}

// 연결된 상태에서 설정 화면으로 와이파이를 바꿨을 때
void applyNewWifi() {
  if (connectOne(netS[0], netP[0])) {
    showLines("WIFI OK", WiFi.SSID().c_str(), "checking code...");
    int pg = checkPig();
    if (pg == 0) {
      portalNote = "꿀꿀이 코드 <b>" + htmlEsc(pigCode) + "</b>를 찾지 못해 이전 코드로 되돌렸어요.";
      pigCode = bakPig;
      showLines("CODE NOT FOUND", "back to old code");
      delay(2500);
      pg = 1;
    } else portalNote = "";
    goOnline(pg);
    return;
  }
  // 새 와이파이 실패 → 이전 상태로 되돌리고 원래 와이파이로
  showLines("WIFI FAILED", newSsid.c_str(), "back to old wifi");
  portalNote = "와이파이 <b>" + htmlEsc(newSsid) + "</b>에 연결하지 못해 원래 와이파이로 돌아왔어요.";
  netCount = bakCount;
  for (int i = 0; i < bakCount; i++) { netS[i] = bakS[i]; netP[i] = bakP[i]; }
  pigCode = bakPig;
  delay(2500);
  if (connectKnown()) goOnline(1);
  else runPortal("wifi failed");
}

// 설정 모드: 연결과 코드 확인이 끝날 때까지 여기서 돌아감
void runPortal(const char* reason) {
  String why = reason;
  portalNote = "";
  while (true) {
    bool saved = openPortal(why);

    if (!saved) {                                  // 시간 초과: 기억하는 와이파이로 한 번 더
      if (pigCode.length() == 12 && connectKnown()) {
        int pg = checkPig();
        if (pg != 0) { goOnline(pg); return; }
        portalNote = "꿀꿀이 코드 <b>" + htmlEsc(pigCode) + "</b>를 찾지 못했어요. 웹앱에서 다시 복사해 주세요.";
        why = "code not found";
        continue;
      }
      why = "timeout";
      continue;
    }

    // 1) 와이파이
    bool ok = newSsid.length() ? connectOne(netS[0], netP[0]) : connectKnown();
    if (!ok) {
      showLines("WIFI FAILED", newSsid.c_str(), "check password", "reopening...");
      portalNote = "와이파이 <b>" + htmlEsc(newSsid.length() ? newSsid : String("(기억하는 와이파이)")) +
                   "</b>에 연결하지 못했어요. 이름·비밀번호와 2.4GHz인지 확인해 주세요.";
      netCount = bakCount;                         // 틀린 와이파이는 기억하지 않음
      for (int i = 0; i < bakCount; i++) { netS[i] = bakS[i]; netP[i] = bakP[i]; }
      delay(3000);
      why = "wifi failed";
      continue;
    }

    // 2) 꿀꿀이 코드
    showLines("WIFI OK", WiFi.SSID().c_str(), "checking code...");
    int pig = checkPig();
    if (pig == 0) {
      showLines("CODE NOT FOUND", pigCode.c_str(), "reopening...");
      portalNote = "꿀꿀이 코드 <b>" + htmlEsc(pigCode) + "</b>를 찾지 못했어요. 웹앱에서 다시 복사해 주세요.";
      saveNetworksOnly();                          // 와이파이는 맞았으니 기억
      delay(3000);
      why = "code not found";
      continue;
    }
    portalNote = "";
    goOnline(pig);
    return;
  }
}

// ---------- Firebase 읽기 ----------
long readNum(const String& s, const char* key) {
  int i = s.indexOf(key);
  if (i < 0) return -1;
  i += strlen(key);
  while (i < (int)s.length() && (s[i] == ':' || s[i] == '"' || s[i] == ' ')) i++;
  return s.substring(i).toInt();
}

void poll() {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.setTimeout(5000);
  if (!http.begin(client, apiUrl)) { showOled("ERR BEGIN"); return; }
  int code = http.GET();
  if (code != 200) {
    Serial.printf("읽기 실패 HTTP %d\n", code);
    showOled("ERR HTTP " + String(code));
    http.end();
    return;
  }
  String body = http.getString();
  http.end();

  long b = readNum(body, "\"balance\"");
  long g = readNum(body, "\"goal\"");
  if (b < 0) { Serial.println("balance 없음: " + body); showOled("ERR NO DATA"); return; }
  if (g > 0) goal = g;

  if (++pollCount % 5 == 0) Serial.printf("확인 중... 잔액 %ld원 / 목표 %ld원\n", b, goal);

  if (balance < 0) {                               // 켜고 처음 읽음
    balance = b;
    stage = calcStage();
    drawFace(stage, MOOD_IDLE);
    showStatus();
    Serial.printf("시작 잔액 %ld원, 목표 %ld원\n", balance, goal);

  } else if (b > balance) {                        // 입금!
    long add = b - balance;
    balance = b;
    stage = calcStage();
    Serial.printf("입금! +%ld원 -> %ld원 (%d단계)\n", add, balance, stage);
    drawFace(stage, MOOD_REACT);
    playStageSound(stage);
    showOled("+" + won(add));
    reacting = true;
    reactUntil = millis() + (stage == GOAL_STAGE ? 6000 : 4000);

  } else if (b < balance) {                        // 출금: 조용히 갱신
    balance = b;
    stage = calcStage();
    Serial.printf("잔액 감소 -> %ld원\n", balance);
    if (!reacting) { drawFace(stage, MOOD_IDLE); showStatus(); }

  } else if (!reacting) {                          // 잔액 그대로: 목표가 바뀌었을 수 있음
    int s = calcStage();
    if (s == GOAL_STAGE && stage != GOAL_STAGE) playStageSound(GOAL_STAGE);   // 목표를 낮춰 달성
    stage = s;
    drawFace(stage, MOOD_IDLE);                    // 같은 표정이면 다시 그리지 않음
    showStatus();
  }
}

void setup() {
  Serial.begin(115200);
  delay(1500);
  tft.begin();
  initColors();
  drawFace(1, MOOD_IDLE);
  oled.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  oled.setRotation(2);                           // OLED 화면 180도 뒤집기 (다시 원래대로: 0)
  // DFPlayer: SD카드 읽을 시간을 주고, 응답이 없으면 세 번까지 다시 시도
  Serial0.begin(9600);
  pinMode(DF_BUSY, INPUT);
  delay(1200);
  for (int i = 0; i < 3 && !dfOK; i++) {
    dfOK = dfp.begin(Serial0, true, true);
    if (!dfOK) { Serial.println("DFPlayer 응답 없음, 다시 시도..."); delay(800); }
  }
  if (!dfOK) {                                   // 응답을 안 주는 호환칩: 확인 없이 명령만 보내는 모드
    dfp.begin(Serial0, false, false);
    Serial.println("DFPlayer 응답 없이 진행 (배선·SD카드 확인 필요할 수 있음)");
  } else {
    Serial.println("DFPlayer OK");
  }
  delay(200);
  dfp.volume(VOLUME);
  delay(100);
  playStageSound(1);                             // 켤 때 '꿀' 한 번: 소리 점검용
  delay(400);
  reportBusy();

  loadSettings();
  if (netCount == 0)                runPortal("no wifi saved");
  else if (pigCode.length() != 12)  runPortal("need pig code");
  else if (!connectKnown())         runPortal("wifi failed");
  else { rememberPig(pigCode); startLiveAP(); }    // 바로 연결된 경우에도 설정 와이파이 켜 두기
  showStatus();
  nextBlink = millis() + 3000;
}

void loop() {
  if (Serial.available()) {                        // 시리얼 모니터에 1~4 입력: 효과음 테스트
    char c = Serial.read();
    if (c >= '1' && c <= '4') playStageSound(c - '0');
    if (c == 'w' || c == 'W') { runPortal("manual"); showStatus(); }   // w: 언제든 설정 모드
  }
  if (busyCheck && millis() > busyCheckAt) reportBusy();

  if (apOn) { dns.processNextRequest(); server.handleClient(); }   // 설정 화면 응답
  if (liveApply) {
    int a = liveApply; liveApply = 0;
    unsigned long t1 = millis();                   // 결과 페이지 마저 보내기
    while (millis() - t1 < 800) { server.handleClient(); delay(2); }
    if (a == 1) goOnline(1);                       // 코드만 바꿈: 와이파이 그대로, 잔액 새로 읽기
    else        applyNewWifi();
    showStatus();
  }

  if (WiFi.status() != WL_CONNECTED) {             // 와이파이 끊김: 두 번 다시 시도 후 설정 모드
    showLines("WIFI LOST", "reconnecting...");
    if (!connectKnown() && !connectKnown()) runPortal("wifi lost");
    else startLiveAP();
    showStatus();
  }

  if (reacting && millis() > reactUntil) {         // 반응 끝나면 평소 표정으로
    reacting = false;
    drawFace(stage, MOOD_IDLE);
    showStatus();
  }

  // 평소 움직임: 1단계 느린 깜빡임 / 2단계 깜빡임 + 가끔 눈웃음 / 3단계 깜빡임
  if (!reacting && stage != GOAL_STAGE && millis() > nextBlink) {
    if (stage == 2 && random(3) == 0) {
      redrawEyes(stage, MOOD_SMILE);
      delay(900);
    } else {
      redrawEyes(stage, MOOD_BLINK);
      delay(stage == 1 ? 500 : 160);
    }
    redrawEyes(stage, MOOD_IDLE);
    nextBlink = millis() + (stage == 1 ? random(4500, 7000) : random(2500, 5000));
  }

  if (millis() - lastPoll >= 2000) {
    lastPoll = millis();
    poll();
  }
}