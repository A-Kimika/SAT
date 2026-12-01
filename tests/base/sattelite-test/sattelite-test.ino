#include <SoftwareSerial.h>

// Constants
const double G = 6.67430e-11; // Gravitational constant (m^3 kg^-1 s^-2)
const double M = 5.97219e24; // Mass of Earth (kg)
const double R_EARTH = 6371000; // Radius of Earth (meters)
const double ALTITUDE = 400000; // Altitude of satellite above Earth's surface (meters)
const double EARTH_ROTATION_RATE = 7.2921159e-5; // Earth's rotational rate (radians/second)
const unsigned long MILLIS_BETWEEN_UPDATES = 1000; // Time in milliseconds between each orbit simulation update
const double TIME_COMPRESSION = 90.0; // Time compression factor (90x)

float i = 0;

int t1 = 0;
int t2 = 0;

int timer = 0;

bool sendAvg = false;

// Variables
unsigned long nextUpdate; // Time in milliseconds when the next orbit simulation update should occur
double real_orbital_period; // Real orbital period of the satellite (seconds)
double r; // Total distance from Earth's center to satellite (meters)

void setup() {
  Serial.begin(9600);
  pinMode(12, OUTPUT);
  pinMode(13, OUTPUT);
  t1 = millis();
  t2 = millis();

  nextUpdate = MILLIS_BETWEEN_UPDATES;
  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));
}

void loop() {
  i += 0.1;

  int dt = t2 - t1;
  timer += dt;
  t1 = millis();

  if(t1>nextUpdate) {
    simulate_orbit(t1, 0, 0);
    nextUpdate = t1 + MILLIS_BETWEEN_UPDATES;
  }

  Serial.println("{RDY}");
  Serial.println("{T}");

  String cmd = Serial.readString();
  
  String buf[10];
  int index = 0;
  int count = 0;

  if(cmd != "") {
    while(index < cmd.length() - 1) {
        int newIndex = cmd.indexOf(';', index);
        buf[count] = cmd.substring(index, newIndex);
        index = newIndex + 1;
        count++;
    };

    for(int i = 0; i < count; i++) {
      if(buf[i] == "CMT:1")
        sendAvg = true;    
        
      if(buf[i] == "CMT:0")
        sendAvg = false;

      if(buf[i] == "ARM:1")
        digitalWrite(13, HIGH);    
        
      if(buf[i] == "ARM:0")
        digitalWrite(13, LOW);    
    };
  };
  if (timer > 1000) {
    timer = 0;

    Serial.print("{");
      Serial.print("H:");
        Serial.print(sin(i) * 50 + 50);
    Serial.print(";");
      Serial.print("T:");
      Serial.print(cos(i) * 25 + 25);
    Serial.print(";");
      Serial.print("D:");
      Serial.print(tan(i) + 50);
    Serial.println('}');

    if(sendAvg) {
      Serial.print("{");
        Serial.print("MT:");
          Serial.print(25);
      Serial.print(";");
        Serial.print("MH:");
        Serial.print(50);
      Serial.println('}');
    };
  };

  if(cmd != "")
    Serial.println("{R}");
  t2 = millis();
}

void simulate_orbit(unsigned long millis, double inclination, int ecef) {
  double time = (millis / 1000) * TIME_COMPRESSION; // Real orbital time
  double angle = 2 * PI * (time / real_orbital_period); // Angle in radians
  double x = r * cos(angle); // X-coordinate (meters)
  double y = r * sin(angle) * cos(inclination); // Y-coordinate (meters)
  double z = r * sin(angle) * sin(inclination); // Z-coordinate (meters)

  if (ecef) {
    double theta = EARTH_ROTATION_RATE * time;
    double x_ecef = x * cos(theta) - y * sin(theta);
    double y_ecef = x * sin(theta) + y * cos(theta);
    x = x_ecef;
    y = y_ecef;
  }
  
  // Send the data to the serial port
  Serial.print("{X:");
  Serial.print(x);
  Serial.print(";Y:");
  Serial.print(y);
  Serial.print(";Z:");
  Serial.print(z);
  Serial.println("}");
}
