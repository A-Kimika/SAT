#include <Servo.h>

Servo ServoVentilador;

//Ints.
int PINVentilador = A2;
int PINServo = A1;
int Angulo = 90;
int Sentido = 1;

//Booleans.
bool VentiladorActivo = false;

//Unsigned longs.
unsigned long UltimoMovimiento = 0;
unsigned long PeriodoServo = 30;

//Funciones del ventilador.
void ActivarVentilador()
{
  VentiladorActivo = true;
  digitalWrite(PINVentilador, HIGH);
}

void DesactivarVentilador()
{
  VentiladorActivo = false;
  digitalWrite(PINVentilador, LOW);
}

//Funciones del servo.
void BarridoVentilador()
{
  if (millis() - UltimoMovimiento >= PeriodoServo)
  {
    UltimoMovimiento = millis();

    Angulo = Angulo + Sentido;

    if (Angulo >= 135)
      Sentido = -1;
    else if (Angulo <= 45)
      Sentido = 1;

    ServoVentilador.write(Angulo);
  }
}

void setup()
{
  Serial.begin(9600);

  pinMode(PINVentilador, OUTPUT);
  digitalWrite(PINVentilador, LOW);

  ServoVentilador.attach(PINServo);
  ServoVentilador.write(Angulo);
}

void loop()
{
  if (Serial.available())
  {
    char c = Serial.read();

    if (c == '1')
      ActivarVentilador();
    else if (c == '0')
      DesactivarVentilador();
  }

  if (VentiladorActivo)
    BarridoVentilador();
}