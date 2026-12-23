#include <SoftwareSerial.h>

// Constants
const double G = 6.67430e-11;
const double M = 5.97219e24;
const double R_EARTH = 6371000;
const double ALTITUDE = 400000;
const double EARTH_ROTATION_RATE = 7.2921159e-5;
const double TIME_COMPRESSION = 90.0;

float i = 0;

bool sendAvg = false;
bool dataOn = false;
bool scanOn = true;
bool fanAuto = false;

int period = 1000;
double inclination = 51.6;

unsigned long lastK = 0;
const int HEARTBEAT = 2000;

double real_orbital_period;
double r;

int statPasses = 0;
int statHashErrors = 0;
int statParseErrors = 0;
int statBufferErrors = 0;
int statCommandErrors = 0;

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
  pinMode(11, OUTPUT);
  pinMode(12, OUTPUT);
  pinMode(13, OUTPUT);
  digitalWrite(11, LOW);
  digitalWrite(12, LOW);
  digitalWrite(13, LOW);

  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));

  sendWithChecksum("RDY");
  lastK = millis();
}

void loop() {
  i += 0.1;

  if (millis() - lastK >= HEARTBEAT) {
    sendWithChecksum("K");
    lastK = millis();
  }

  if (fanAuto) {
    float temp = cos(i) * 25 + 25;
    digitalWrite(11, temp > 35 ? HIGH : LOW);
  }

  String cmd = Serial.readString();

if (cmd != "") {
    cmd.replace("{", "");
    cmd.replace("}", "");
    cmd.trim();
    cmd.replace("|", ";");
    
    String buf[10];
    int index = 0;
    int count = 0;
    bool overflow = false;

    while (index <= (int)cmd.length()) {
      int newIndex = cmd.indexOf(';', index);
      if (newIndex == -1) newIndex = cmd.length();
      if (count < 10) {
        buf[count] = cmd.substring(index, newIndex);
      } else {
        overflow = true;
      }
      index = newIndex + 1;
      count++;
      if (newIndex == (int)cmd.length()) break;
    }
    if (overflow) statBufferErrors++;

    int receivedCS = -1;
    String payload = "";
    for (int x = 0; x < count && x < 10; x++) {
      if (buf[x].startsWith("C:")) {
        receivedCS = buf[x].substring(2).toInt();
      } else if (buf[x] != "") {
        if (payload != "") payload += ";";
        payload += buf[x];
      }
    }

    bool ok = true;
    if (receivedCS != -1 && checksum(payload) != receivedCS) {
      statHashErrors++;
      sendWithChecksum("ERROR");
      ok = false;
    }

    if (ok) {
      for (int x = 0; x < count && x < 10; x++) {
        if (buf[x].startsWith("C:") || buf[x] == "") continue;

        if (buf[x] == "SS:1") {
          dataOn = true;
          digitalWrite(12, HIGH);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SS:0") {
          dataOn = false;
          digitalWrite(12, LOW);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "CTM:1") {
          sendAvg = true;
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "CTM:0") {
          sendAvg = false;
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "ARM:1") {
          digitalWrite(13, HIGH);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "ARM:0") {
          digitalWrite(13, LOW);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SST:1") {
          if (scanOn) {
            sendWithChecksum("T:" + String(cos(i) * 25 + 25, 2));
            if (sendAvg) sendWithChecksum("MT:25");
          }
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SST:0") {
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSH:1") {
          if (scanOn) {
            sendWithChecksum("H:" + String(sin(i) * 50 + 50, 2));
            if (sendAvg) sendWithChecksum("MH:50");
          }
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSH:0") {
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSD:1") {
          if (scanOn) {
            sendWithChecksum("D:" + String(tan(i) + 50, 2) + ";O:" + String(inclination, 2));
          }
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSD:0") {
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSP:1") {
          if (scanOn) simulate_orbit(millis(), inclination, 1);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSP:0") {
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x].startsWith("V:")) {
          float v = buf[x].substring(2).toFloat();
          if (v <= 0) {
            statParseErrors++;
            sendWithChecksum("ERROR");
          } else {
            period = v * 1000;
            statPasses++;
            sendWithChecksum("R");
          }
        } else if (buf[x] == "SCAN:on") {
          scanOn = true;
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SCAN:off") {
          scanOn = false;
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x].startsWith("O:")) {
          float a = buf[x].substring(2).toFloat();
          if (a < 0 || a > 360) {
            statParseErrors++;
            sendWithChecksum("ERROR");
          } else {
            inclination = a;
            statPasses++;
            sendWithChecksum("R");
          }
        } else if (buf[x] == "FAN:1") {
          fanAuto = false;
          digitalWrite(11, HIGH);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "FAN:0") {
          fanAuto = false;
          digitalWrite(11, LOW);
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "FAN:2") {
          fanAuto = true;
          statPasses++;
          sendWithChecksum("R");
        } else if (buf[x] == "SSE:1") {
          statPasses++;
          sendWithChecksum("V:" + String(statPasses) + ";EC:" + String(statHashErrors) + ";ET:" + String(statParseErrors) + ";EB:" + String(statBufferErrors) + ";EM:" + String(statCommandErrors));
          sendWithChecksum("R");
        } else {
          statCommandErrors++;
          sendWithChecksum("ERROR");
        }
      }
    }
  }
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

  String data = "X:" + String(x, 2) + ";Y:" + String(y, 2) + ";Z:" + String(z, 2);
  sendWithChecksum(data);
}
