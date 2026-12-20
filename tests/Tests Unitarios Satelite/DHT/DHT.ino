#include <DHT.h>

#define DHTPIN 13
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);

bool ErrorDHT = true;
float t;
float h;
float Tanteriores[10] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
float Tmedia = 0;
int j;
int n = 0;
int fase = 0;

unsigned long UltimaLecturaDHT = 0;
const unsigned long PeriodoDHT = 2000;

void LeerSensorDHT()
{
  h = dht.readHumidity();
  t = dht.readTemperature();
  UltimaLecturaDHT = millis();

  if (!isnan(t) && !isnan(h))
  {
    ErrorDHT = false;
    Tanteriores[fase] = t;
    fase = (fase + 1) % 10;
    if (n < 10)
      n++;
  }
  else
    ErrorDHT = true;
}

void CalcularTemperaturaMedia()
{
  if (n == 0)
    return;

  Tmedia = 0;
  for (j = 0; j < 10; j++)
  {
    Tmedia = Tmedia + Tanteriores[j];
  }
  Tmedia = Tmedia / n;
}

void setup()
{
  Serial.begin(9600);
  dht.begin();
  UltimaLecturaDHT = millis();
}

void loop()
{
  if (millis() - UltimaLecturaDHT >= PeriodoDHT)
  {
    LeerSensorDHT();

    if (ErrorDHT)
      Serial.println("ERROR:DHT");
    else
    {
      CalcularTemperaturaMedia();
      Serial.print("{T:");
      Serial.print(t);
      Serial.println("}");
      Serial.print("{H:");
      Serial.print(h);
      Serial.println("}");
      Serial.print("{MT:");
      Serial.print(Tmedia);
      Serial.println("}");
    }
  }
}
