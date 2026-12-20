#include <SoftwareSerial.h>
bool Recibiendo = false;
SoftwareSerial Base(10, 11); // RX, TX (Rojo, Azul)
unsigned long UltimoByteRecibido = 0;
const unsigned long EsperaTrama = 1000;
const unsigned int MaxTrama = 96;
String MensajeRecibido;
void EnviarMensaje(String texto, bool datos)
{
  Base.print("{");
  Base.print(";C:");
  Base.println("}");
  Base.print(texto);
  Base.print("{");
  //Base.print(Schecksum);
  Base.println("}");
}
void EnviarMensaje(String texto, bool datos = false);

void RecibirMensaje()
{
  //valido = false;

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
      //TramaInvalida = false;
      UltimoByteRecibido = millis();
    }
    else if (Recibiendo)
    {
      UltimoByteRecibido = millis();
      if (c == '}')
      {
        Recibiendo = false;
   /*      if (TramaInvalida)
          EnviarMensaje("ERROR:TRAMA");*/
        
        
          Serial.println("Recibo");
          Serial.println(MensajeRecibido);
          //valido = ValidarMensaje(MensajeRecibido);
        
        MensajeRecibido = "";
        return; // Reinicio.
      }
      //else if ((unsigned char)c < 32 || (unsigned char)c > 126)
        //TramaInvalida = true; 
      else if (MensajeRecibido.length() < MaxTrama)
        MensajeRecibido += c;
      
        //TramaInvalida = true;
    
    }
  }
}

void setup() {
  // put your setup code here, to run once:
  Base.begin(9600);
  Serial.begin (9600);
  Base.setTimeout(50);
}

void loop() {
  // put your main code here, to run repeatedly:
  delay (1000);
  RecibirMensaje();
}
