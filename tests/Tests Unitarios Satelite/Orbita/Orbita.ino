String posicion;
unsigned long UltimaLecturaOrbita = 0;

//ORBITA
// Constants
const double G = 6.67430e-11;
const double M = 5.97219e24;
const double R_EARTH = 6371000;
const double ALTITUDE = 400000;
const double EARTH_ROTATION_RATE = 7.2921159e-5;
const unsigned long MILLIS_BETWEEN_UPDATES = 1000;
const double TIME_COMPRESSION = 90.0;

// Variables
unsigned long PeriodoOrbita = MILLIS_BETWEEN_UPDATES;
double real_orbital_period;
double r;

void simulate_orbit(unsigned long millis, double inclination, int ecef)
{
    double time = (millis / 1000.0) * TIME_COMPRESSION;
    double angle = 2 * PI * (time / real_orbital_period);
    double x = r * cos(angle);
    double y = r * sin(angle) * cos(inclination);
    double z = r * sin(angle) * sin(inclination);

    if (ecef)
    {
        double theta = EARTH_ROTATION_RATE * time;
        double x_ecef = x * cos(theta) - y * sin(theta);
        double y_ecef = x * sin(theta) + y * cos(theta);
        x = x_ecef;
        y = y_ecef;
    }

    posicion = String("X:") + String(x, 2) + ";Y:" + String(y, 2) + ";Z:" + String(z, 2);
    UltimaLecturaOrbita = millis;
}

void setup()
{
  Serial.begin(9600);
  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));
  Serial.print("Periodo orbital real (s): ");
  Serial.println(real_orbital_period);

  simulate_orbit(0, 0, 0);
  Serial.println(posicion);
}

void loop()
{
  if (millis() - UltimaLecturaOrbita >= PeriodoOrbita)
  {
    simulate_orbit(millis(), 0, 0);
    Serial.println(posicion);
  }
}
