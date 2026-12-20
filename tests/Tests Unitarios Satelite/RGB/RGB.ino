int Rojo = 2;
int Verde = 3;
int Azul = 5;

void ColorRGB(bool R, bool G, bool B)
{
  digitalWrite(Rojo, R);
  digitalWrite(Verde, G);
  digitalWrite(Azul, B);
}

void setup()
{
  Serial.begin(9600);

  pinMode(Rojo, OUTPUT);
  pinMode(Verde, OUTPUT);
  pinMode(Azul, OUTPUT);
}

void loop()
{
  Serial.println("ROJO");
  ColorRGB(HIGH, LOW, LOW);
  delay(1500);

  Serial.println("VERDE");
  ColorRGB(LOW, HIGH, LOW);
  delay(1500);

  Serial.println("AZUL");
  ColorRGB(LOW, LOW, HIGH);
  delay(1500);

  Serial.println("AMARILLO");
  ColorRGB(HIGH, HIGH, LOW);
  delay(1500);

  Serial.println("VIOLETA");
  ColorRGB(HIGH, LOW, HIGH);
  delay(1500);

  Serial.println("CIAN");
  ColorRGB(LOW, HIGH, HIGH);
  delay(1500);

  Serial.println("APAGADO");
  ColorRGB(LOW, LOW, LOW);
  delay(1500);
}