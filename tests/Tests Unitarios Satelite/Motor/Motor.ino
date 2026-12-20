const int IN1 = 4;
const int IN2 = 8;
const int IN3 = 9;
const int IN4 = 12;

// Variables del motor.
const long PasosPorVuelta = 4096;
const unsigned long IntervaloPaso = 2500; // microsegundos

long PasosActuales = 0;
long PasosDeseados = 0;
int fase = 0;

bool Rotar = false;
bool Rastreo = false;

unsigned long UltimoPaso = 0;
String MensajeRecibido;

// Secuencia de medios pasos.
const int Secuencia[8][4] = {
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

void MostrarPosicion()
{
  float angulo = PasosActuales * 360.0 / PasosPorVuelta;

  Serial.print("Pasos: ");
  Serial.print(PasosActuales);
  Serial.print(" | Angulo estimado: ");
  Serial.println(angulo);
}

void CambiarOrientacion()
{
  if (!Rotar)
    return;

  if (micros() - UltimoPaso < IntervaloPaso)
    return;

  UltimoPaso = micros();

  if (PasosActuales < PasosDeseados)
  {
    fase++;
    if (fase == 8)
      fase = 0;

    PasosActuales++;
  }
  else if (PasosActuales > PasosDeseados)
  {
    fase--;
    if (fase < 0)
      fase = 7;

    PasosActuales--;
  }
  else
  {
    Rotar = false;
    return;
  }

  AplicarPaso();

  if (PasosActuales == PasosDeseados)
  {
    MostrarPosicion();

    if (Rastreo)
    {
      if (PasosDeseados == PasosPorVuelta)
        PasosDeseados = 0;
      else
        PasosDeseados = PasosPorVuelta;
    }
    else
      Rotar = false;
  }
}

void InterpretarComando(String valor)
{
  valor.trim();

  if (valor == "SCAN")
  {
    Rastreo = true;
    Rotar = true;

    if (PasosActuales == PasosPorVuelta)
      PasosDeseados = 0;
    else
      PasosDeseados = PasosPorVuelta;

    return;
  }
  else if (valor == "STOP")
  {
    Rastreo = false;
    Rotar = false;
    PasosDeseados = PasosActuales;
    MostrarPosicion();
    return;
  }
  else if (valor == "P")
  {
    MostrarPosicion();
    return;
  }
  else if (valor == "ZERO")
  {
    Rastreo = false;
    Rotar = false;
    PasosActuales = 0;
    PasosDeseados = 0;
    MostrarPosicion();
    return;
  }

  // Solo se admiten angulos enteros entre 0 y 360.
  if (valor.length() == 0 || valor.length() > 3)
  {
    Serial.println("ERROR:ANGULO");
    return;
  }

  for (unsigned int j = 0; j < valor.length(); j++)
  {
    if (valor[j] < '0' || valor[j] > '9')
    {
      Serial.println("ERROR:ANGULO");
      return;
    }
  }

  int angulo = valor.toInt();

  if (angulo > 360)
  {
    Serial.println("ERROR:ANGULO");
    return;
  }

  Rastreo = false;
  PasosDeseados = (long)(angulo * PasosPorVuelta / 360.0 + 0.5);

  if (PasosDeseados != PasosActuales)
    Rotar = true;
  else
  {
    Rotar = false;
    MostrarPosicion();
  }
}

void RecibirMensaje()
{
  while (Serial.available())
  {
    char c = (char)Serial.read();

    if (c == '\n' || c == '\r')
    {
      if (MensajeRecibido.length() > 0)
      {
        InterpretarComando(MensajeRecibido);
        MensajeRecibido = "";
      }
    }
    else
      MensajeRecibido += c;
  }
}

void setup()
{
  Serial.begin(9600);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  AplicarPaso();
  Serial.println("Motor listo. Angulo inicial: 0");
}

void loop()
{
  RecibirMensaje();
  CambiarOrientacion();
}
