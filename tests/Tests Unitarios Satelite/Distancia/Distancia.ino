int TRIG = 7;
int ECO = 6;
unsigned long DuracionBarrida;
int Distancia;
bool ErrorDistancia = true;

unsigned long UltimaLecturaDistancia = 0;
const unsigned long EsperaSensorDistancia = 1000;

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

void setup()
{
  pinMode(TRIG, OUTPUT);
  digitalWrite(TRIG, LOW);
  pinMode(ECO, INPUT);
  Serial.begin(9600);
}

void loop()
{
  if (millis() - UltimaLecturaDistancia >= EsperaSensorDistancia)
  {
    CalcularDistancia();

    if (ErrorDistancia)
      Serial.println("ERROR:Distancia");
    else
    {
      Serial.print("{D:");
      Serial.print(Distancia);
      Serial.println("}");
    }
  }
}
