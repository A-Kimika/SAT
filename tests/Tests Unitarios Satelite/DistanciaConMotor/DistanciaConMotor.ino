
const int IN1 = 4;
const int IN2 = 8;
const int IN3 = 9;
const int IN4 = 12;

const int TRIG = 6;
const int ECO = 7;

// Variables del motor.
const long PasosVuelta = 4096;
long PosicionActual = 0;
long PosicionDeseada = 0;

int fase = 0;
bool Rastreo = false;
bool Rotar = false;

// Velocidad del motor.
unsigned long EsperaPaso = 8000; 
unsigned long UltimoPaso = 0;

// Variables de distancia.
unsigned long PeriodoDistancia = 250;
unsigned long UltimaLectura = 0;
unsigned long DuracionBarrida;

float Distancia = 0;
float AnguloActual = 0;
bool ErrorDistancia = false;

String MensajeRecibido = "";

// Secuencia de medios pasos.
const byte Secuencia[8][4] =
{
  {1, 0, 0, 0},
  {1, 1, 0, 0},
  {0, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 0},
  {0, 0, 1, 1},
  {0, 0, 0, 1},
  {1, 0, 0, 1}
};

void AplicarPaso()
{
  digitalWrite(IN1, Secuencia[fase][0]);
  digitalWrite(IN2, Secuencia[fase][1]);
  digitalWrite(IN3, Secuencia[fase][2]);
  digitalWrite(IN4, Secuencia[fase][3]);
}

void CambiarOrientacion()
{
  if (!Rotar)
    return;

  if (micros() - UltimoPaso < EsperaPaso)
    return;

  UltimoPaso = micros();

  if (PosicionActual == PosicionDeseada)
  {
    if (Rastreo)
    {
      if (PosicionDeseada == PasosVuelta)
        PosicionDeseada = 0;
      else
        PosicionDeseada = PasosVuelta;
    }
    else
      Rotar = false;

    return;
  }

  if (PosicionActual < PosicionDeseada)
  {
    fase = (fase + 1) % 8;
    PosicionActual++;
  }
  else
  {
    fase = (fase + 7) % 8;
    PosicionActual--;
  }

  AplicarPaso();

  AnguloActual = PosicionActual * 360.0 / PasosVuelta;
}

void CalcularDistancia()
{
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG, LOW);

  DuracionBarrida = pulseIn(ECO, HIGH, 30000UL);

  if (DuracionBarrida == 0)
    ErrorDistancia = true;
  else
  {
    ErrorDistancia = false;
    Distancia = DuracionBarrida / 58.2;
  }
}

void EnviarDistancia()
{
  Serial.print("{O:");
  Serial.print(AnguloActual, 2);

  Serial.print(";D:");

  if (ErrorDistancia)
    Serial.print("ERROR");
  else
    Serial.print(Distancia, 2);

  Serial.println("}");
}

void InterpretarComando(String comando)
{
  comando.trim();

  if (comando == "SCAN")
  {
    Rastreo = true;
    Rotar = true;

    if (PosicionActual == PasosVuelta)
      PosicionDeseada = 0;
    else
      PosicionDeseada = PasosVuelta;
  }
  else if (comando == "STOP")
  {
    Rastreo = false;
    Rotar = false;
    PosicionDeseada = PosicionActual;
  }
  else if (comando == "P")
  {
    EnviarDistancia();
  }
  else
  {
    bool valido = true;

    if (comando.length() == 0)
      valido = false;

    for (unsigned int g = 0; g < comando.length(); g++)
    {
      if (comando[g] < '0' || comando[g] > '9')
        valido = false;
    }

    if (valido)
    {
      long AnguloDeseado = comando.toInt();

      if (AnguloDeseado >= 0 && AnguloDeseado <= 360)
      {
        Rastreo = false;
        PosicionDeseada = (AnguloDeseado * PasosVuelta + 180) / 360;
        Rotar = true;
      }
      else
        Serial.println("ERROR:ANGULO");
    }
    else
      Serial.println("ERROR:CMD");
  }
}

void RecibirMensaje()
{
  while (Serial.available())
  {
    char c = Serial.read();

    if (c == '\n')
    {
      InterpretarComando(MensajeRecibido);
      MensajeRecibido = "";
    }
    else if (c != '\r')
    {
      MensajeRecibido += c;
    }
  }
}

void setup()
{
  Serial.begin(9600);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG, OUTPUT);
  pinMode(ECO, INPUT);

  digitalWrite(TRIG, LOW);

  AplicarPaso();

  Serial.println("Radar preparado");
}

void loop()
{
  RecibirMensaje();

  CambiarOrientacion();

  if (millis() - UltimaLectura >= PeriodoDistancia)
  {
    UltimaLectura = millis();

    CalcularDistancia();
    EnviarDistancia();
  }
}
