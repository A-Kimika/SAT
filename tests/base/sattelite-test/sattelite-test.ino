#include <SoftwareSerial.h>

// Constants
const double G = 6.67430e-11;
const double M = 5.97219e24;
const double R_EARTH = 6371000;
const double ALTITUDE = 400000;
const double EARTH_ROTATION_RATE = 7.2921159e-5;
const unsigned long MILLIS_BETWEEN_UPDATES = 1000;
const double TIME_COMPRESSION = 90.0;

float i = 0;
int t1 = 0;
int t2 = 0;
int timer = 0;

bool sendAvg = false;
bool dataOn = false;
bool scanOn = true;
bool sendT = true;
bool sendH = true;
bool sendD = true;
bool sendPos = true;

int period = 1000;
double inclination = 51.6;

unsigned long nextUpdate;
unsigned long lastK = 0;
const int HEARTBEAT = 2000;

double real_orbital_period;
double r;

int checksum(String s) {
  int cs = 0;
  for (int x = 0; x < s.length(); x++) {
    cs += s[x];
    cs = cs % 256;
  }
  return cs;
}

void sendWithChecksum(String s) {
  Serial.print("{C:");
  Serial.print(checksum(s));
  Serial.println("}");
  Serial.print("{");
  Serial.print(s);
  Serial.println("}");
}

void setup() {
  Serial.begin(9600);
  Serial.setTimeout(10);
  pinMode(12, OUTPUT);
  pinMode(13, OUTPUT);
  t1 = millis();
  t2 = millis();

  nextUpdate = MILLIS_BETWEEN_UPDATES;
  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));

  Serial.println("{RDY}");
  lastK = millis();
}

void loop() {
  i += 0.1;

  int dt = t2 - t1;
  timer += dt;
  t1 = millis();

  if (millis() - lastK >= HEARTBEAT) {
    Serial.println("{K}");
    lastK = millis();
  }

  if (t1 > nextUpdate && dataOn) {
    simulate_orbit(t1, inclination, 1);
    nextUpdate = t1 + MILLIS_BETWEEN_UPDATES;
  }

  String cmd = Serial.readString();

  if (cmd != "") {
    cmd.replace("{", "");
    cmd.replace("}", "");
    cmd.trim();

    String buf[10];
    int index = 0;
    int count = 0;

    while (index <= cmd.length()) {
      int newIndex = cmd.indexOf(';', index);
      if (newIndex == -1) newIndex = cmd.length();
      buf[count] = cmd.substring(index, newIndex);
      index = newIndex + 1;
      count++;
      if (newIndex == (int)cmd.length()) break;
    }

    for (int x = 0; x < count; x++) {
      if (buf[x] == "SS:1") {
        dataOn = true;
        digitalWrite(12, HIGH);
        Serial.println("{R}");
      } else if (buf[x] == "SS:0") {
        dataOn = false;
        digitalWrite(12, LOW);
        Serial.println("{R}");
      } else if (buf[x] == "CTM:1") {
        sendAvg = true;
        Serial.println("{R}");
      } else if (buf[x] == "CTM:0") {
        sendAvg = false;
        Serial.println("{R}");
      } else if (buf[x] == "ARM:1") {
        digitalWrite(13, HIGH);
        Serial.println("{R}");
      } else if (buf[x] == "ARM:0") {
        digitalWrite(13, LOW);
        Serial.println("{R}");
      } else if (buf[x] == "SST:1") {
        sendT = true;
        Serial.println("{R}");
      } else if (buf[x] == "SST:0") {
        sendT = false;
        Serial.println("{R}");
      } else if (buf[x] == "SSH:1") {
        sendH = true;
        Serial.println("{R}");
      } else if (buf[x] == "SSH:0") {
        sendH = false;
        Serial.println("{R}");
      } else if (buf[x] == "SSD:1") {
        sendD = true;
        Serial.println("{R}");
      } else if (buf[x] == "SSD:0") {
        sendD = false;
        Serial.println("{R}");
      } else if (buf[x] == "SSP:1") {
        sendPos = true;
        Serial.println("{R}");
      } else if (buf[x] == "SSP:0") {
        sendPos = false;
        Serial.println("{R}");
      } else if (buf[x].startsWith("V:")) {
        period = buf[x].substring(2).toInt() * 1000;
        if (period == 0) period = 1000;
        Serial.println("{R}");
      } else if (buf[x] == "SCAN:on") {
        scanOn = true;
        Serial.println("{R}");
      } else if (buf[x] == "SCAN:off") {
        scanOn = false;
        Serial.println("{R}");
      } else if (buf[x].startsWith("O:")) {
        inclination = buf[x].substring(2).toFloat();
        Serial.println("{R}");
      } else if (buf[x] != "") {
        Serial.println("{ERROR}");
      }
    }
  }

  if (timer > period && dataOn && scanOn) {
    timer = 0;

    String data = "";
    if (sendT) data += "T:" + String(cos(i) * 25 + 25, 2);
    if (sendH) {
      if (data != "") data += ";";
      data += "H:" + String(sin(i) * 50 + 50, 2);
    }
    if (sendD) {
      if (data != "") data += ";";
      data += "D:" + String(tan(i) + 50, 2);
    }
    if (data != "") sendWithChecksum(data);

    if (sendAvg) {
      sendWithChecksum("MT:25;MH:50");
    }
  }

  t2 = millis();
}

void simulate_orbit(unsigned long millis, double incl, int ecef) {
  double time = (millis / 1000) * TIME_COMPRESSION;
  double angle = 2 * PI * (time / real_orbital_period);
  double x = r * cos(angle);
  double y = r * sin(angle) * cos(radians(incl));
  double z = r * sin(angle) * sin(radians(incl));

  if (ecef) {
    double theta = EARTH_ROTATION_RATE * time;
    double x_ecef = x * cos(theta) - y * sin(theta);
    double y_ecef = x * sin(theta) + y * cos(theta);
    x = x_ecef;
    y = y_ecef;
  }

  if (sendPos) {
    String data = "X:" + String(x, 2) + ";Y:" + String(y, 2) + ";Z:" + String(z, 2);
    sendWithChecksum(data);
  }
}
