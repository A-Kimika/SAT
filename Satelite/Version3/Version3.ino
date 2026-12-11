// Bibliotecas
#include <DHT.h>
#include <SoftwareSerial.h>
#include <Servo.h>

//Definiciones
#define DHTPIN 13
#define DHTTYPE DHT11

//Inicialización
DHT dht(DHTPIN, DHTTYPE);
const int led1 = 2;
Servo myServo;
SoftwareSerial Base(10, 11); // RX, TX (Rojo, Azul)

//Variables

  //Booleans
    bool transmisionDHT = false;
    bool transmisionDistancia = false;
    bool transmisionOrbita = false;
    bool CalcularEnSatelite = false;
    bool Rotar = false;
    bool Rastreo = false;
    bool valido = false;
    bool CorromperSiguienteMensaje = false;
    bool Recibiendo = false;
    bool TramaInvalida = false;
  //Int
    int j;
    int n = 0;  
    int fase = 0;
    int TRIG = 7;
    int ECO = 6;
    int Distancia;
    int PINServo = 4;
    int Bchecksum;
    int Schecksum;
    int ContadorEnvioDHT = 0;
    int ContadorEnvioDistancia = 0;
    int ContadorEnvioPosicion = 0;
  //Unsigned longs
    unsigned long DuracionBarrida;
    unsigned long EsperaDisponible = 5000;
    unsigned long PeriodoDHT = 8250;
    unsigned long PeriodoDistancia = 8250;
    unsigned long UltimoEnvioDHT = 0;
    unsigned long UltimoEnvioDistancia = 0;
    unsigned long UltimoEnvioOrbita = 0;
    unsigned long UltimaEspera = 0;
    unsigned long EsperaRotar = 0;
    unsigned long UltimoByteRecibido = 0;
    unsigned long EsperaContinuarDHT = 0;
    unsigned long EsperaContinuarDistancia = 0;
    unsigned long EsperaContinuarPosicion = 0;
    unsigned long UltimoEnvioLoRa = 0;
    const unsigned long SeparacionLoRa = 500;
    const unsigned long EsperaTrama = 1000;
    const unsigned int MaxTrama = 96; // Máximo de caracteres dentro de las llaves
  //Floats
    float h;
    float t;
    float AnguloDeseado = 90;
    float o = 90;
    float Tanteriores[10] = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
    float Tmedia = 0;
  //Strings
    String comandos[10];
    String valores[10];
    String MensajeRecibido;


//ORBITA
// Constants
const double G = 6.67430e-11;  // Gravitational constant (m^3 kg^-1 s^-2)
const double M = 5.97219e24;   // Mass of Earth (kg)
const double R_EARTH = 6371000;  // Radius of Earth (meters)
const double ALTITUDE = 400000;  // Altitude of satellite above Earth's surface (meters)
const double EARTH_ROTATION_RATE = 7.2921159e-5;  // Earth's rotational rate (radians/second)
const unsigned long MILLIS_BETWEEN_UPDATES = 1000; // Initial time in milliseconds between orbit updates
const double TIME_COMPRESSION = 90.0; // Time compression factor (90x)

// Variables
unsigned long PeriodoOrbita = MILLIS_BETWEEN_UPDATES;
double real_orbital_period;  // Real orbital period of the satellite (seconds)
double r;  // Total distance from Earth's center to satellite (meters)


void EnviarMensaje(String texto, bool datos = false);

//Funciones
void start() //Inicia las tres transmisiones. 
{
  transmisionDHT = true;
  transmisionDistancia = true;
  transmisionOrbita = true;
  UltimoEnvioDHT = millis();
  UltimoEnvioDistancia = millis();
  UltimoEnvioOrbita = millis();
  Serial.println("S1");
}

void stop() //Detiene las tres transmisiones. Sin embargo el el heartbeat continua.
{
  transmisionDHT = false;
  transmisionDistancia = false;
  transmisionOrbita = false;
  Serial.println("S2");
}

// Suma los bytes del mensaje y returna un valor de 0 a 255 para optimizar los recursos del arduino.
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
  Schecksum = CalcularChecksum(texto);
  if (datos && CorromperSiguienteMensaje)
  {
    for (unsigned int g = 0; g < texto.length(); g++)
    {
      if (texto[g] >= '0' && texto[g] <= '9')
      {
        texto[g] = (texto[g] == '0') ? '1' : '0';
        CorromperSiguienteMensaje = false;
        Serial.println("TEST: mensaje alterado");
        break;
      }
    }
  }

  Base.print("{");
  Base.print("C:"); 
  Base.print(Schecksum);
  Base.println("}");
  Base.print("{");
  Base.print(texto);
  Base.println("}");

  UltimoEnvioLoRa = millis(); // NUEVO
}


// Devuelve true si el número no es negativo ni decimal y es válido y escribe el número en numero.
bool LeerNumero(const String &valor, float &numero)
{
  bool punto = false;
  bool digito = false;
  for (unsigned int g = 0; g < valor.length(); g++)
  {
    char c = valor[g];
    if (c >= '0' && c <= '9')
      digito = true;
    else if (c == '.' && !punto)
      punto = true;
    else
      return false;
  }
  if (!digito)
    return false;

  numero = valor.toFloat();
  return isfinite(numero);
}

//Comprueba si el checksum es igual y si el mensaje es correcto
/*bool ValidarMensaje(const String &data)
{
  int posicion = data.lastIndexOf(";C:");
  if (posicion <= 0)
  {
    EnviarMensaje("ERROR:CHECKSUM");
    return false;
  }

  String checksum = data.substring(posicion + 3);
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

  String contenido = data.substring(0, posicion);
  Bchecksum = checksum.toInt();
  Schecksum = CalcularChecksum(contenido);
  if (Bchecksum > 255 || Bchecksum != Schecksum)
  {
    EnviarMensaje("ERROR:CHECKSUM");
    return false;
  }

  // Después de validar separa el comando y valor.
  posicion = contenido.indexOf(':');
  if (posicion <= 0 || (unsigned int)(posicion + 1) >= contenido.length() ||
      contenido.indexOf(':', posicion + 1) != -1 || contenido.indexOf(';') != -1)
  {
    EnviarMensaje("ERROR:CMD");
    return false;
  }

  comandos[1] = contenido.substring(0, posicion);
  valores[1] = contenido.substring(posicion + 1);
  return true;
}*/
bool ValidarMensaje(const String &data)
{
  String contenido = data;

  int posicion = contenido.indexOf(";C:");

  if (posicion != -1)
    contenido = contenido.substring(0, posicion);

  posicion = contenido.indexOf(':');

  if (posicion <= 0)
    return false;

  comandos[1] = contenido.substring(0, posicion);
  valores[1] = contenido.substring(posicion + 1);

  return true;
}

void RecibirMensaje()
{
  valido = false;

  if (Recibiendo && !Base.available() && millis() - UltimoByteRecibido >= EsperaTrama)
  {
    Recibiendo = false;
    MensajeRecibido = "";
    EnviarMensaje("ERROR:TRAMA");
  }

  while (Base.available())
  {
    char c = (char)Base.read(); 

    if (c == '{') // Inicio de una trama
    {
      MensajeRecibido = "";
      Recibiendo = true;
      TramaInvalida = false;
      UltimoByteRecibido = millis();
    }
    else if (Recibiendo)
    {
      UltimoByteRecibido = millis();
      if (c == '}')
      {
        Recibiendo = false;
        if (TramaInvalida)
          EnviarMensaje("ERROR:TRAMA");
        else
        {
          Serial.println("Recibo");
          Serial.println(MensajeRecibido);
          valido = ValidarMensaje(MensajeRecibido);
        }
        MensajeRecibido = "";
        return; // Reinicio.
      }
      /*else if ((unsigned char)c < 32 || (unsigned char)c > 126)
        TramaInvalida = true; */
      else if (MensajeRecibido.length() < MaxTrama)
        MensajeRecibido += c;
      else
        TramaInvalida = true;
    }
  }
}

// valor: 1. Empezar/reanudar todas las transmisiones. 2. Parar todas las transmisiones.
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

// Cambia una transmisión de una variable usando TH, D, P.
bool CambiarTransmision(String valor, bool &estado, unsigned long &ultimo)
{
  if (valor == "1")
  {
    estado = true;
    ultimo = millis();
  }
  else if (valor == "0")
    estado = false;
  else
    return false;
  return true;
}


// Lo mismo pero para cuando envia.
bool CambiarPeriodo(String valor, unsigned long &periodo, unsigned long minimo)
{
  float segundos;
  if (!LeerNumero(valor, segundos) || segundos < minimo || segundos > 86400.0)
    return false;

  periodo = (unsigned long)(segundos * 1000.0);
  return true;
}

// Lo cambia de todas las variables
bool CambiarVTr(String valor)
{
  if (!CambiarPeriodo(valor, PeriodoDHT, 2))
    return false;

  PeriodoDistancia = PeriodoDHT;
  PeriodoOrbita = PeriodoDHT;
  Serial.println(PeriodoDHT);
  return true;
}

//Funciones del Servo
bool IniciarRotacion(String valor)
{
  float nuevoAngulo;
  if (!LeerNumero(valor, nuevoAngulo) || nuevoAngulo > 180)
    return false;

  Rastreo = false;
  AnguloDeseado = nuevoAngulo;
  Rotar = true;
  return true;
}

// Para barrer 180-0 y 0-180.
bool IniciarRastreo(String valor)
{
  if (valor == "1")
  {
    Rastreo = true;
    AnguloDeseado = (o >= 180) ? 0 : 180;
    Rotar = true;
  }
  else if (valor == "0")
  {
    if (Rastreo)
    {
      Rotar = false;
      AnguloDeseado = o;
    }
    Rastreo = false;
  }
  else
    return false;
  return true;
}

//Permite a la base mover a una orientación querida.
void CambiarOrientacion()
{
  if (millis() - EsperaRotar >= 15) //15ms de paso
  {
    EsperaRotar = millis();
    float diferencia = AnguloDeseado - o;

    if (abs(diferencia) <= 1.0)
    {
      o = AnguloDeseado;
      myServo.write((int)o);
      if (Rastreo)
        AnguloDeseado = (AnguloDeseado == 180) ? 0 : 180;
      else
        Rotar = false;
    }
    else if (diferencia > 0)
    {
      o = o + 1.0;
      myServo.write((int)o);
    }
    else
    {
      o = o - 1.0;
      myServo.write((int)o);
    }
  }
}


// La función que se encarga de la lógica de los comandos. Envía un R si se acepta o ERROR:CMD si no lo hace.
void InterpretarComandos()
{
  bool aceptado = false;

//Transmision
  if (comandos[1] == "SS") 
    aceptado = StartStop(valores[1]);

  else if (comandos[1] == "SST")
    aceptado = CambiarTransmision(valores[1], transmisionDHT, UltimoEnvioDHT);

  else if (comandos[1] == "SSD")
    aceptado = CambiarTransmision(valores[1], transmisionDistancia, UltimoEnvioDistancia);

  else if (comandos[1] == "SSP")
    aceptado = CambiarTransmision(valores[1], transmisionOrbita, UltimoEnvioOrbita);
 
 //Velocidad de intercambio de datos
  else if (comandos[1] == "V")
    aceptado = CambiarVTr(valores[1]);

  else if (comandos[1] == "VT")
    aceptado = CambiarPeriodo(valores[1], PeriodoDHT, 2);

  else if (comandos[1] == "VD")
    aceptado = CambiarPeriodo(valores[1], PeriodoDistancia, 1);

  else if (comandos[1] == "VP")
    aceptado = CambiarPeriodo(valores[1], PeriodoOrbita, 1);

//Orientación sensor de distancia
  else if (comandos[1] == "O") 
    aceptado = IniciarRotacion(valores[1]);

  else if (comandos[1] == "SCAN")
    aceptado = IniciarRastreo(valores[1]);

//Calcular en satélite
  else if (comandos[1] == "CTM") 
  {
    if (valores[1] == "1" || valores[1] == "0")
    {
      CalcularEnSatelite = (valores[1] == "1");
      aceptado = true;
    }
  }

//Prueba del checksum
  else if (comandos[1] == "TEST") 
  {
    if (valores[1] == "1" || valores[1] == "0")
    {
      CorromperSiguienteMensaje = (valores[1] == "1");
      aceptado = true;
    }
  }

  if (aceptado)
    EnviarMensaje("R");
  else
    EnviarMensaje("ERROR:CMD");
}

void LeerSensorDHT()
{
  h = dht.readHumidity();
  t = dht.readTemperature();
  if (!isnan(t) && !isnan(h))
  {
    Tanteriores[fase] = t;
    fase = (fase + 1) % 10;
    if (n < 10)
      n++;
  }
}

void CalcularTemperaturaMedia()
{
  if (n == 0)
    return;

  Serial.print("CalcularEnSatelite: ");
  Serial.println(CalcularEnSatelite);

  Tmedia = 0;
  for (j = 0; j < 10; j++)
  {
    Tmedia = Tmedia + Tanteriores[j];
  }
  Tmedia = Tmedia / n;
  Serial.println(Tmedia);
  EnviarMensaje(String("MT:") + String(Tmedia), true);
}

void EnviarDHT()
{
  String texto = String("H:") + String(h) + ";T:" + String(t);
  digitalWrite(led1, HIGH);
  EnviarMensaje(texto, true);
  digitalWrite(led1, LOW);
  UltimoEnvioDHT = millis();
}

// Heartbeat
void Disponible()
{
  EnviarMensaje("K");
  UltimaEspera = millis();
}

void ErrorDeteccionDHT()
{
  EnviarMensaje("ERROR:DHT");
  UltimoEnvioDHT = millis();
}

void CalcularDistancia()
{
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);

  DuracionBarrida = pulseIn(ECO, HIGH, 30000UL);
  if (DuracionBarrida <= 0)
    EnviarMensaje("ERROR:DIST");
  else
  {
    Distancia = DuracionBarrida / 58.2;
    EnviarMensaje(String("D:") + String(Distancia), true);
  }
  UltimoEnvioDistancia = millis();
  }

//ORBIT
void simulate_orbit(unsigned long millis, double inclination, int ecef)
{
    double time = (millis / 1000.0) * TIME_COMPRESSION;  // Real orbital time
    double angle = 2 * PI * (time / real_orbital_period);  // Angle in radians
    double x = r * cos(angle);  // X-coordinate (meters)
    double y = r * sin(angle) * cos(inclination);  // Y-coordinate (meters)
    double z = r * sin(angle) * sin(inclination);  // Z-coordinate (meters)

    if (ecef) {
        double theta = EARTH_ROTATION_RATE * time;
        double x_ecef = x * cos(theta) - y * sin(theta);
        double y_ecef = x * sin(theta) + y * cos(theta);
        x = x_ecef;
        y = y_ecef;
    }

    // Enviar las coordenadas al Arduino tierra con el formato de Python.
    String texto = String("X:") + String(x, 2) + ";Y:" + String(y, 2) + ";Z:" + String(z, 2);
    EnviarMensaje(texto, true);
}

// El setup, que hace que las cosas necesarias se activen
void setup()
{
  myServo.attach(PINServo);
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  pinMode(ECO, INPUT);
  pinMode(led1, OUTPUT);
  digitalWrite(led1, LOW);
  Serial.begin(9600);
  Base.begin(9600);
  MensajeRecibido.reserve(MaxTrama);

  // Inicialización del sensor DHT
  dht.begin();
  myServo.write(90);

  //ORBIT
  r = R_EARTH + ALTITUDE;
  real_orbital_period = 2 * PI * sqrt(pow(r, 3) / (G * M));
}

void loop()
{
  if (Rotar == true)
  {
    CambiarOrientacion();
  }

  // Detectar el mensaje
  RecibirMensaje();

  if (valido == true)
  {
    InterpretarComandos();
    return;
  }

  if (Recibiendo || Base.available())
    return;

  // Dejar tiempo para recibir entre transmisiones
  if (millis() - UltimoEnvioLoRa < SeparacionLoRa)
    return;

  // Reiniciar contadores después de 5 segundos
  if (ContadorEnvioDHT >= 5 &&
      millis() - EsperaContinuarDHT >= 5000)
    ContadorEnvioDHT = 0;

  if (ContadorEnvioDistancia >= 5 &&
      millis() - EsperaContinuarDistancia >= 5000)
    ContadorEnvioDistancia = 0;

  if (ContadorEnvioPosicion >= 5 &&
      millis() - EsperaContinuarPosicion >= 5000)
    ContadorEnvioPosicion = 0;

  // Heartbeat
  if (millis() - UltimaEspera >= EsperaDisponible)
  {
    Disponible();
    return;
  }

  // Transmisión de temperatura y humedad
  if (transmisionDHT && ContadorEnvioDHT < 5 &&
      millis() - UltimoEnvioDHT >= PeriodoDHT)
  {
    LeerSensorDHT();

    if (isnan(h) || isnan(t))
      ErrorDeteccionDHT();
    else
    {
      if (CalcularEnSatelite == true)
        CalcularTemperaturaMedia();

      EnviarDHT();
      ContadorEnvioDHT++;

      if (ContadorEnvioDHT == 5)
        EsperaContinuarDHT = millis();
    }

    return;
  }

  // Transmisión de distancia
  if (transmisionDistancia && ContadorEnvioDistancia < 5 &&
      millis() - UltimoEnvioDistancia >= PeriodoDistancia)
  {
    CalcularDistancia();
    ContadorEnvioDistancia++;

    if (ContadorEnvioDistancia == 5)
      EsperaContinuarDistancia = millis();

    return;
  }

  // Transmisión de la posición orbital
  if (transmisionOrbita && ContadorEnvioPosicion < 5 &&
      millis() - UltimoEnvioOrbita >= PeriodoOrbita)
  {
    simulate_orbit(millis(), 0, 0);
    UltimoEnvioOrbita = millis();

    ContadorEnvioPosicion++;

    if (ContadorEnvioPosicion == 5)
      EsperaContinuarPosicion = millis();

    return;
  }
}