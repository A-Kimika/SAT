// Bibliotecas
#include <DHT.h>
#include <Servo.h>
#include <SoftwareSerial.h>

//Definiciones
// Cambia a 1 para probar el satélite usando el Monitor Serie sin LoRa.
#define MODO_PRUEBA_USB 0
#define DHTPIN 13
#define DHTTYPE DHT11

//Inicialización
DHT dht(DHTPIN, DHTTYPE);
Servo ServoVentilador;
const int Rojo = 2;
const int Verde = 3;
const int Azul = 5;
#if MODO_PRUEBA_USB
  #define Base Serial
#else
  SoftwareSerial Base(10, 11); // RX, TX (Rojo, Azul)
#endif

//Variables

  //Booleans
    //Control térmico
    bool VentiladorActivo = false;
    bool VentiladorManual = false;

    //Control general
    bool Medir = false; // Al arrancar solo mide cuando la base lo solicite
    bool CalcularEnSatelite = false;
    bool Alarma = false;
    bool ModoAutonomo = false; //Tras unos segundos sin saber de la base, el satelite hace por su cuenta mediciones
    bool ModoAhorro = false; //Si la base lo desea, apagamos el motor y reducimos mediciones, con tal de ahorrar

    //RGB
    bool EnviandoRGB = false; //RGB de estado

    //Comunicaciones
    bool ChecksumObligatorio = false; //Puramente comprobaciones
    bool valido = false;
    bool CorromperSiguienteMensaje = false;
    bool Recibiendo = false;
    bool TramaInvalida = false;

    //Motor
    bool Rotar = false;
    bool Rastreo = false;

    //Sensores
    bool ErrorDHT = true;
    bool ErrorDistancia = true;
    bool DHTComprobado = false;
    bool IgnorarErrorDHT = false; // Temporal para pruebas del RGB.
    bool IgnorarTodosErrores = false; // Solo para pruebas del RGB.

  //Int
    //Control térmico
    const int PINVentilador = A2;
    const int PINServo = A1;
    int AnguloVentilador = 45;
    int SentidoVentilador = 1;

    //DHT
    int j;
    int n = 0;
    int fase = 0;

    //Motor
    const int PinesMotor[4] = {4, 8, 9, 12};
    int FaseMotor = 0;

    //Sensor de distancia
    int TRIG = 6;
    int ECO = 7;
    int Distancia = 0;

    //Comunicaciones
    const unsigned int MaxTrama = 96;

  //Longs
    //Motor
    const long PasosVuelta = 4096;
    long PosicionActual = 0;
    long PosicionDeseada = 0;

  //Unsigned longs
    //Control térmico
    unsigned long UltimoMovimientoVentilador = 0;
    const unsigned long PeriodoServoVentilador = 30;

    //RGB
    unsigned long InicioEnvioRGB = 0;
    const unsigned long DuracionEnvioRGB = 200;

    //Control general
    unsigned long UltimoComandoValido = 0;
    const unsigned long TiempoAutonomia = 15000;
    const unsigned long PeriodoDHTAhorro = 10000;

    //Comunicaciones
    unsigned long TramasValidas = 0;
    unsigned long ErroresChecksum = 0;
    unsigned long ErroresTrama = 0;
    unsigned long ErroresBuffer = 0;
    unsigned long ErroresComando = 0;
    unsigned long EsperaDisponible = 3000;
    unsigned long UltimaEspera = 0;
    unsigned long UltimoByteRecibido = 0;
    unsigned long UltimoEnvioLoRa = 0;
    const unsigned long SeparacionLoRa = 500;
    const unsigned long EsperaTrama = 1000;

    //DHT
    unsigned long PeriodoDHT = 5000;
    unsigned long UltimaLecturaDHT = 0;

    //Sensor de distancia
    unsigned long DuracionBarrida;
    unsigned long PeriodoDistancia = 8250;
    unsigned long UltimaLecturaDistancia = 0;

    //Motor
    unsigned long EsperaPaso = 8000;
    unsigned long UltimoPaso = 0;

    //Órbita
    unsigned long UltimaLecturaOrbita = 0;

  //Floats
    //Control térmico
    const float TemperaturaEncendido = 26;
    const float TemperaturaApagado = 24;

    //DHT
    float h;
    float t;
    float Tanteriores[10] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    float Tmedia = 0;
    float Hanteriores[10] = {0};
    float Hmedia = 0;

    //Motor
    float o = 0; //Orientación

  //Bytes
    //Motor
    const byte Secuencia[8][4] = {{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,1,1},{0,0,0,1},{1,0,0,1}};

  //Strings
    //Comunicaciones
    String comando;
    String valor;
    String MensajeRecibido;

    //Órbita
    String posicion;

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


void EnviarMensaje(String texto, bool datos = false);
void ColorRGB(bool R, bool G, bool B);
void ActualizarRGB();
void DesactivarMotor();

//Funciones

//Funciones de comunicaciones
// Suma los bytes del mensaje y devuelve un valor de 0 a 255. El uint8 es como hacer return suma %256 pero encontré una variable que hace eso automaticamente
int CalcularChecksum(const String &texto)
{
  uint8_t suma = 0;
  for (unsigned int g = 0; g < texto.length(); g++)
  {
    suma = (uint8_t)(suma + (uint8_t)texto[g]);
  }
  return suma;
}

void EnviarMensaje(String texto, bool datos)
{
  if (texto == "ERROR:CHECKSUM")
    ErroresChecksum++;
  else if (texto == "ERROR:CMD")
    ErroresComando++;

  if (texto.startsWith("ERROR:"))
  {
    Serial.println(texto);
    texto = "ERROR";
  }
  int Schecksum = CalcularChecksum(texto);

  // La funcion de corromper el mensaje, que es TEST:1, lo que hace es altera el siguiente mensaje de datos después de calcular su checksum.
  if (datos && CorromperSiguienteMensaje)
  {
    for (unsigned int g = 0; g < texto.length(); g++)
    {
      if (texto[g] >= '0' && texto[g] <= '9')
      {
        if (texto[g] == '0')
          texto[g] = '1';
        else
          texto[g] = '0';

        CorromperSiguienteMensaje = false;
        Serial.println("TEST: mensaje alterado");
        break;
      }
    }
  }

  // Enviamos el mensaje, primero checksum.
  EnviandoRGB = true;
  ColorRGB(LOW, HIGH, HIGH);
  Base.print("{C:");
  Base.print(Schecksum);
  Base.println("}");
  Base.print("{");
  Base.print(texto);
  Base.println("}");

  UltimoEnvioLoRa = millis();
  InicioEnvioRGB = UltimoEnvioLoRa;
}


// Devuelve true si el número es válido y no negativo (puede ser decimal).
bool LeerNumero(const String &dato, float &numero)
{
  bool punto = false;
  bool digito = false;
  for (unsigned int g = 0; g < dato.length(); g++)
  {
    char c = dato[g];
    if (c >= '0' && c <= '9')
      digito = true;
    else if (c == '.' && !punto)
      punto = true;
    else
      return false;
  }
  if (!digito)
    return false;

  numero = dato.toFloat();
  return isfinite(numero);
}

// El checksum es obligatorio si ChecksumObligatorio es true.
// Si es false, se admite un comando sin checksum.
// Si llega un checksum, siempre se comprueba.
bool ValidarMensaje(const String &data)
{
  String contenido;
  int p = data.lastIndexOf(";C:");

  if (p == -1)
  {
    if (ChecksumObligatorio)
    {
      EnviarMensaje("ERROR:CHECKSUM");
      return false;
    }

    contenido = data;
  }
  else
  {
    if (p == 0)
    {
      EnviarMensaje("ERROR:CHECKSUM");
      return false;
    }

    String checksum = data.substring(p + 3);
    contenido = data.substring(0, p);

    if (checksum.length() == 0 || checksum.length() > 3)
    {
      EnviarMensaje("ERROR:CHECKSUM");
      return false;
    }

    for (unsigned int g = 0; g < checksum.length(); g++)
    {
      if (checksum[g] < '0' || checksum[g] > '9')
      {
        EnviarMensaje("ERROR:CHECKSUM");
        return false;
      }
    }

    int Bchecksum = checksum.toInt();
    if (Bchecksum > 255 || Bchecksum != CalcularChecksum(contenido))
    {
      EnviarMensaje("ERROR:CHECKSUM");
      return false;
    }
  }

  // Separa el comando y su valor, si tiene.
  p = contenido.indexOf(':');
  if (contenido.length() == 0 || contenido.indexOf(';') != -1 ||
      p == 0 || (p != -1 && ((unsigned int)(p + 1) >= contenido.length() ||
      contenido.indexOf(':', p + 1) != -1)))
  {
    EnviarMensaje("ERROR:CMD");
    return false;
  }

  if (p == -1)
  {
    comando = contenido;
    valor = "";
  }
  else
  {
    comando = contenido.substring(0, p);
    valor = contenido.substring(p + 1);
  }

  return true;
}

void RecibirMensaje()
{
  valido = false;

  // Si el buffer de se desborda, se descarta lo que tenemos almacenado.
  #if !MODO_PRUEBA_USB
    if (Base.overflow())
    {
      ErroresBuffer++;
      while (Base.available())
        Base.read();

      Recibiendo = false;
      TramaInvalida = false;
      MensajeRecibido = "";
      UltimoByteRecibido = millis();
      Serial.println("ERROR:BUFFER");
      return;
    }
  #endif

  // Si llega una trama incompleta, se descarta.
  if (Recibiendo && !Base.available() && millis() - UltimoByteRecibido >= EsperaTrama)
  {
    Recibiendo = false;
    MensajeRecibido = "";
    ErroresTrama++;
    Serial.println("ERROR:TRAMA");
  }

  while (Base.available())
  {
    char c = (char)Base.read();
    UltimoByteRecibido = millis();

    if (c == '{')
    {
      // Una nueva corcheta interrumpe la trama anterior si estaba incompleta.
      if (Recibiendo)
        ErroresTrama++;

      MensajeRecibido = "";
      Recibiendo = true;
      TramaInvalida = false;
    }
    else if (Recibiendo)
    {
      if (c == '}')
      {
        Recibiendo = false;
        if (TramaInvalida)
        {
          ErroresTrama++;
          Serial.println("ERROR:TRAMA");
        }
        else
        {
          Serial.println(MensajeRecibido);
          valido = ValidarMensaje(MensajeRecibido);
          if (valido)
            TramasValidas++;
        }
        MensajeRecibido = "";
        return;
      }
      else if ((unsigned char)c < 32 || (unsigned char)c > 126)
        TramaInvalida = true;
      else if (MensajeRecibido.length() < MaxTrama)
        MensajeRecibido += c;
      else
        TramaInvalida = true;
    }
  }
}

// Envía las estadísticas de la comunicación cuando las solicite la base con SSE.
void EnviarEstadisticas()
{
  String estadisticas = String("TV:") + String(TramasValidas);
  estadisticas += String(";EC:") + String(ErroresChecksum);
  estadisticas += String(";ET:") + String(ErroresTrama);
  estadisticas += String(";EB:") + String(ErroresBuffer);
  estadisticas += String(";EM:") + String(ErroresComando);

  EnviarMensaje(estadisticas, true);
}

// Heartbeat. 
void Disponible()
{
  EnviarMensaje("K");
  UltimaEspera = millis();
}


//Funciones de control general

// Inicia las mediciones.
void start()
{
  Medir = true;
  ModoAhorro = false;
  ModoAutonomo = false;
  UltimoComandoValido = millis();
  Serial.println("S1");
}

// Detiene las mediciones periódicas. El heartbeat sigue y las solucitudes también.
void stop()
{
  Medir = false;
  ModoAhorro = true;
  ModoAutonomo = false;
  Rastreo = false;
  Rotar = false;
  PosicionDeseada = PosicionActual;
  DesactivarMotor();
  Serial.println("S2");
}

// Hace lo contrario, reanuda o inicia las mediciones periódicas.
bool StartStop(String valor)
{
  if (valor == "1")
    start();
  else if (valor == "0")
    stop();
  else
    return false;
  return true;
}

// Cambia el periodo de medición.
bool CambiarPeriodo(String valor, unsigned long &periodo, unsigned long minimo)
{
  float segundos;
  if (!LeerNumero(valor, segundos) || segundos < minimo || segundos > 86400.0)
    return false;

  periodo = (unsigned long)(segundos * 1000.0);
  return true;
}

// Cambia el periodo de todas las mediciones.
bool CambiarVTr(String valor)
{
  if (!CambiarPeriodo(valor, PeriodoDHT, 2))
    return false;

  PeriodoDistancia = PeriodoDHT;
  PeriodoOrbita = PeriodoDHT;
  Serial.println(PeriodoDHT);
  return true;
}
// Más detalles en el github, resumen: satelite depende menos de la base.
void ActualizarAutonomia()
{
  if (Medir && !ModoAutonomo && millis() - UltimoComandoValido >= TiempoAutonomia)
  {
    ModoAutonomo = true;
    Rastreo = false;
    Rotar = false;
    PosicionDeseada = PosicionActual;
    VentiladorManual = false;
    DesactivarMotor();
  }
}

//Función lógica de interpretación de comandos.
void InterpretarComandos()
{
  bool aceptado = false;

  //Pedir datos.
  if (comando == "SST" && (valor == "" || valor == "1"))
  {
    EnviarTemperatura();
    return;
  }
  else if (comando == "SSH" && (valor == "" || valor == "1"))
  {
    EnviarHumedad();
    return;
  }
  else if (comando == "SSD" && (valor == "" || valor == "1"))
  {
    if (millis() - UltimaLecturaDistancia >= 60)
      CalcularDistancia();

    if (ErrorDistancia)
      EnviarMensaje("ERROR:Distancia");
    else
      EnviarMensaje(String("D:") + String(Distancia) + ";O:" + String(o, 2), true);
    return;
  }
  else if (comando == "SSP" && (valor == "" || valor == "1"))
  {
    simulate_orbit(millis(), 0, 0);
    EnviarMensaje(posicion, true);
    return;
  }

  else if (comando == "SSE" && (valor == "" || valor == "1"))
  {
    EnviarEstadisticas();
    return;
  }

  //Mediciones
  else if (comando == "SS")
    aceptado = StartStop(valor);

  else if (comando == "V")
    aceptado = CambiarVTr(valor);

  else if (comando == "VT")
    aceptado = CambiarPeriodo(valor, PeriodoDHT, 2);

  else if (comando == "VD")
    aceptado = CambiarPeriodo(valor, PeriodoDistancia, 1);

  else if (comando == "VP")
    aceptado = CambiarPeriodo(valor, PeriodoOrbita, 1);

  //Orientación del sensor de distancia.
  else if (comando == "O")
    aceptado = IniciarRotacion(valor);

  else if (comando == "SCAN")
    aceptado = IniciarRastreo(valor);

  //Control térmico.
  else if (comando == "FAN")
  {
    if (valor == "1")
    {
      VentiladorManual = true;
      VentiladorActivo = true;
      aceptado = true;
    }
    else if (valor == "0")
    {
      VentiladorManual = true;
      VentiladorActivo = false;
      aceptado = true;
    }
    else if (valor == "2")
    {
      VentiladorManual = false;
      aceptado = true;
    }
  }

  else if (comando == "ARM")
  {
    if (valor == "1" || valor == "0")
    {
      if (valor == "1")
        Alarma = true;
      else
        Alarma = false;
      aceptado = true;
    }
  }

  //Calcular en satélite.
  else if (comando == "CTM")
  {
    if (valor == "1" || valor == "0")
    {
      if (valor == "1")
        CalcularEnSatelite = true;
      else
        CalcularEnSatelite = false;
      aceptado = true;
    }
  }

  //Prueba del checksum.
  else if (comando == "TEST")
  {
    if (valor == "1" || valor == "0")
    {
      if (valor == "1")
        CorromperSiguienteMensaje = true;
      else
        CorromperSiguienteMensaje = false;
      aceptado = true;
    }
  }

  if (aceptado)
    EnviarMensaje("R");
  else
    EnviarMensaje("ERROR:CMD");
}


//Funciones DHT.
void LeerSensorDHT()
{
  h = dht.readHumidity();
  t = dht.readTemperature();
  UltimaLecturaDHT = millis();
  DHTComprobado = true;

  if (!isnan(t) && !isnan(h))
  {
    ErrorDHT = false;
    Tanteriores[fase] = t;
    Hanteriores[fase] = h;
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
  Hmedia = 0;
  for (j = 0; j < 10; j++)
  {
    Tmedia = Tmedia + Tanteriores[j];
    Hmedia = Hmedia + Hanteriores[j];
  }
  Tmedia = Tmedia / n;
  Hmedia = Hmedia / n;
}

// Vuelve a leer el DHT, por si la base pide pero no hacemos mediciones periódicas o la última fue mayor a la espera que tenemos.
void ActualizarDHT()
{
  if (millis() - UltimaLecturaDHT >= 2000)
    LeerSensorDHT();
}

// Se ejecuta al recibir SST.
void EnviarTemperatura()
{
  ActualizarDHT();

  if (ErrorDHT)
    EnviarMensaje("ERROR:DHT");
  else
  {
    String temperatura = String("T:") + String(t);
    if (CalcularEnSatelite)
    {
      CalcularTemperaturaMedia();
      temperatura += String(";MT:") + String(Tmedia);
    }
    EnviarMensaje(temperatura, true);
  }
}

// Se ejecuta al recibir SSH.
void EnviarHumedad()
{
  ActualizarDHT();

  if (ErrorDHT)
    EnviarMensaje("ERROR:DHT");
  else
  {
    String humedad = String("H:") + String(h);
    if (CalcularEnSatelite)
    {
      CalcularTemperaturaMedia();
      humedad += String(";MH:") + String(Hmedia);
    }
    EnviarMensaje(humedad, true);
  }
}

//Funciones del sensor de distancia.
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
  UltimaLecturaDistancia = millis();
}

//Funciones del motor paso a paso
void DesactivarMotor()
{
  for (int i = 0; i < 4; i++)
    digitalWrite(PinesMotor[i], LOW);
}

void AplicarPaso()
{
  for (int i = 0; i < 4; i++)
    digitalWrite(PinesMotor[i], Secuencia[FaseMotor][i]);
}

bool IniciarRotacion(String valor)
{
  float angulo;
  if (!LeerNumero(valor, angulo) || angulo > 360)
    return false;
  ModoAhorro = false;
  Rastreo = false;
  PosicionDeseada = (long)(angulo * PasosVuelta / 360.0 + 0.5);
  Rotar = true;
  return true;
}

bool IniciarRastreo(String valor)
{
  if (valor == "1" || valor == "on")
  {
    ModoAhorro = false;
    Rastreo = true;
    Rotar = true;
    if (PosicionActual == PasosVuelta)
      PosicionDeseada = 0;
    else
      PosicionDeseada = PasosVuelta;
  }
  else if (valor == "0" || valor == "off")
  {
    Rastreo = false;
    Rotar = false;
    PosicionDeseada = PosicionActual;
  }
  else
    return false;
  return true;
}

void CambiarOrientacion()
{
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
    FaseMotor = (FaseMotor + 1) % 8;
    PosicionActual++;
  }
  else
  {
    FaseMotor = (FaseMotor + 7) % 8;
    PosicionActual--;
  }
  AplicarPaso();
  o = PosicionActual * 360.0 / PasosVuelta;
}

//Funciones de órbita
//ORBIT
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

//Funciones RGB.
void ColorRGB(bool R, bool G, bool B)
{
  digitalWrite(Rojo, R);
  digitalWrite(Verde, G);
  digitalWrite(Azul, B);
}

void ActualizarRGB()
{
  if (EnviandoRGB)
  {
    if (millis() - InicioEnvioRGB < DuracionEnvioRGB)
      return;
    EnviandoRGB = false;
  }

  if (!IgnorarTodosErrores && (Alarma || (!IgnorarErrorDHT && DHTComprobado && ErrorDHT)))
    ColorRGB(HIGH, LOW, LOW); //Error (rojo)
  else if (ModoAutonomo)
    ColorRGB(HIGH, HIGH, LOW); //Autonomo (amarillo)
  else if (ModoAhorro)
    ColorRGB(HIGH, LOW, HIGH); //Modo Ahorro (morado)
  else if (Medir)
    ColorRGB(LOW, HIGH, LOW); //Todo bien (verde)
  else
    ColorRGB(LOW, LOW, HIGH); //Esperando (azul)
}

//Funciones de control térmico.
void ActualizarControlTermico()
{
  if (!VentiladorManual && !ErrorDHT)
  {
    if (t >= TemperaturaEncendido)
      VentiladorActivo = true;
    else if (t <= TemperaturaApagado)
      VentiladorActivo = false;
  }

  if (VentiladorActivo)
  {
    digitalWrite(PINVentilador, HIGH);
    //Oscila entre 135 y 45.
    if (millis() - UltimoMovimientoVentilador >= PeriodoServoVentilador)
    {
      UltimoMovimientoVentilador = millis();
      AnguloVentilador += SentidoVentilador;
      if (AnguloVentilador >= 135)
        SentidoVentilador = -1;
      else if (AnguloVentilador <= 45)
        SentidoVentilador = 1;
      ServoVentilador.write(AnguloVentilador);
    }
  }
  else
    digitalWrite(PINVentilador, LOW);
}

//Configuración inicial.
void setup()
{
  pinMode(PINVentilador, OUTPUT);
  digitalWrite(PINVentilador, LOW);
  ServoVentilador.attach(PINServo);
  ServoVentilador.write(AnguloVentilador);
  for (int i = 0; i < 4; i++)
    pinMode(PinesMotor[i], OUTPUT);
  DesactivarMotor();
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  pinMode(ECO, INPUT);
  pinMode(Rojo, OUTPUT);
  pinMode(Verde, OUTPUT);
  pinMode(Azul, OUTPUT);
  ActualizarRGB();
  Serial.begin(9600);
  #if !MODO_PRUEBA_USB
    Base.begin(9600);
  #endif
  MensajeRecibido.reserve(MaxTrama);
  comando.reserve(12);
  valor.reserve(16);
  posicion.reserve(48);

  dht.begin();

  //ORBIT
  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));
  simulate_orbit(millis(), 0, 0);

  // Se permite una primera medición de distancia inmediatamente.
  UltimaLecturaDistancia = millis() - PeriodoDistancia;
  // El DHT se deja estabilizar al encender.
  UltimaLecturaDHT = millis();
  UltimaEspera = millis();
}

//Bucle principal.
void loop()
{
  ActualizarControlTermico();
  ActualizarRGB();
  if (Rotar)
    CambiarOrientacion();

  // La recepción de solicitudes tiene prioridad a todo lo demás.
  RecibirMensaje();

  if (valido)
  {
    UltimoComandoValido = millis();
    ModoAutonomo = false;
    InterpretarComandos();
    return;
  }

  if (Recibiendo || Base.available())
    return;

  ActualizarAutonomia(); //Una vez comprobar si hay mensajes o si estamos en mitad de algo, miramos si es momento de entrar en estado autónomo.

  // Heartbeat, solo si no estamos intercambiando mensajes.
  if (millis() - UltimaEspera >= EsperaDisponible &&
      millis() - UltimoEnvioLoRa >= 100 &&
      millis() - UltimoByteRecibido >= 100)
  {
    Disponible();
    return;
  }

  // Evita comenzar una medición automática justo después de comunicarnos.
  if (millis() - UltimoEnvioLoRa < SeparacionLoRa ||
      millis() - UltimoByteRecibido < SeparacionLoRa)
    return;

  // El DHT sigue activo para el control térmico incluso en reposo.
  unsigned long periodo = PeriodoDHT;
  if (ModoAhorro)
    periodo = PeriodoDHTAhorro;
  if (millis() - UltimaLecturaDHT >= periodo)
  {
    LeerSensorDHT();
    return;
  }

  if (Medir)
  {
  
    if (millis() - UltimaLecturaDistancia >= PeriodoDistancia)
    {
      CalcularDistancia();
      return;
    }

    if (millis() - UltimaLecturaOrbita >= PeriodoOrbita)
    {
      simulate_orbit(millis(), 0, 0);
      return;
    }
  }
}