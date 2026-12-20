// Suma los bytes del mensaje y devuelve un valor de 0 a 255.
int CalcularChecksum(const String &texto)
{
  uint8_t suma = 0;
  for (unsigned int g = 0; g < texto.length(); g++)
  {
    suma = (uint8_t)(suma + (uint8_t)texto[g]);
  }
  return suma;
}

void Comprobar(String texto, int esperado)
{
  int checksum = CalcularChecksum(texto);
  Serial.print(texto);
  Serial.print(" -> ");
  Serial.print(checksum);

  if (checksum == esperado)
    Serial.println(" OK");
  else
    Serial.println(" ERROR");
}

void setup()
{
  Serial.begin(9600);
  Serial.println("TEST CHECKSUM");

  Comprobar("SST", 250);
  Comprobar("SSH", 238);
  Comprobar("SSD", 234);
  Comprobar("SSP", 246);
  Comprobar("O:120", 28);
  Comprobar("TEST:1", 171);
  Comprobar("T:24.00", 130);
  Comprobar("H:52.00", 119);
  Comprobar("K", 75);
  Comprobar("", 0);
}

void loop()
{
}
