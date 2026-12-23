
# SAT Grupo 2

### [Video V4](https://drive.google.com/file/d/1pcgRYobw3S4ppYwzdgGxX1FUDKs9hNOt/view?usp=sharing)

## INTRODUCCIÓN

El proyecto se compone de una placa arduino conectada a un ordenador todo considerado el satélite y otra placa conectado a otro ordenador que en este caso es considerado base.

- La carpeta base contiene todos los scripts utilizados por la base y la placa arduino asociada a esta.
- La carpeta Satélite contiene todo lo relacionado al satélite.
- La carpeta tests incluye los tests de base y de satélite.
- La carpeta assets incluye los imágenes utilizados.

## DISTRIBUCIÓN

El satélite se encarga de contener los datos de sensores y mediante el lenguaje C en arduino se los envía por conexión LoRa a la otra placa, la base. La base se encarga de almacenar los datos e interpretarlos para hacer una gráfica, para ello, utiliza arduino para recibir la transmisión y recepción y una vez recolecta los datos, los envía a un código hecho con el lenguaje Python que hace toda la interpretación lógica de los datos.

## FUNCIONES

Las funciones disponibles son las siguientes:

- Captura y transmisión de datos de temperatura, humedad, distancia y posición.
- Un resumen de los datos capturados con un análisis detallado.
- Control de dirección del sensor de distancia.
- Alarma de temperatura mayor que un valor determinado.
- Cálculo de temperatura y humedad media en el satélite o en la base.
- Control de errores mediante checksum.
- Validación de mensajes y control del buffer de recepción.
- Registro de estadísticas de comunicación.
- Barrido automático de 360º del sensor de distancia.
- Indicador RGB del estado del satélite.
- Control térmico automático mediante ventilador y servo.
- Modo autónomo ante la pérdida de comunicación con la base.
- Modo de ahorro energético.

## INTERFAZ

![](./assets/demo.png)

La interfaz consiste de:

- Gráficos de temperatura, humedad, distancia y sus valores medios.
- Una visualización de la posición del satélite en orbita.
- Los controles y una linea para ejecutar comandos.
- Una lista de eventos.

Se puede cambiar la gráfica actual, empezar y parar el envió da datos, cambiar donde se calculan los valores medios y crear un resumen de los datos capturados mediante los cuatro botones de control.

También se puede ejecutar comandos para hacer operaciones avanzadas.

### COMANDOS

| Comando | Argumentos | Descripción | Ejemplo |
| ------ | ------ | ------ | ------ |
| setPeriod() | numero real (segundos) | cambiar el periodo de transmisión | setPeriod(0.5) |
| setAlarm() | numero real (grado de Celsius) | encender una alarma cuando los 3 últimos valores de temperatura media superan el numero introducido | setAlarm(45) |
| setAngle() | numero entre 0 y 360 | cambiar la orientación del sensor de distancia al angulo introducido | setAngle(90) |
| scan() | 'on' / 'off' | empezar o parar el giro automático del sensor de distancia | scan(on) |
| log() | texto | crear una anotación el el registro de eventos | log(hay problema con el sensor de distancia) |
| send() | mensaje de protocolo | enviar un mensaje directamente al satellite | send(SSD:1) |
| addFilter() | clave | filtrar los eventos por palabra introducida (una llamada repetida resulta en el filtro (1r clave && 2n clave && ...) ) | addFilter(note) |
| clrFilter() | - | borrar todos los filtros | clrFilter() |
| setFan() | 'on' / 'off' / 'auto' | encender / apagar el ventilador o usar control automático | setFan(auto) |
| getStats() | - | pedir las estadísticas de comunicación | getStats() |

## PROTOCOLO

En la versión 4, la base solicita individualmente los datos que necesita. El satélite realiza las mediciones y almacena los resultados, pero no los transmite continuamente.

Los comandos se reciben entre llaves y pueden contener un valor asociado.

Ejemplo:

```
{SST:1}
```

Desde la interfaz se pueden ejecutar mediante la función send():

```
send(SST:1)
```

### Comandos del satélite

| Acción | Comando | Valores | Descripción |
| ------ | ------ | ------ | ------ |
| Empezar y parar | SS | 1 o 0 | Inicia las mediciones periódicas o activa el modo de ahorro energético |
| Solicitar temperatura | SST | 1 | Solicita la temperatura |
| Solicitar humedad | SSH | 1 | Solicita la humedad |
| Solicitar distancia | SSD | 1 | Solicita la distancia y la orientación del sensor |
| Solicitar posición | SSP | 1 | Solicita las coordenadas de la posición orbital simulada |
| Solicitar estadísticas | SSE | 1 | Solicita las estadísticas de comunicación |
| Cambiar periodo de medición | V | 2-86400 segundos | Cambia el periodo de todas las mediciones periódicas |
| Cambiar periodo DHT | VT | 2-86400 segundos | Cambia el periodo de medición de temperatura y humedad |
| Cambiar periodo de distancia | VD | 1-86400 segundos | Cambia el periodo de medición de distancia |
| Cambiar periodo orbital | VP | 1-86400 segundos | Cambia el periodo de actualización de la posición orbital |
| Cambiar orientación | O | 0-360º | Cambia la orientación del sensor de distancia |
| Barrido automático | SCAN | 1 o 0 / on u off | Activa o desactiva el barrido automático |
| Calcular medias | CTM | 1 o 0 | Determina si el satélite debe enviar la temperatura y humedad media |
| Control del ventilador | FAN | 0, 1 o 2 | Apagado manual, encendido manual o control automático |
| Alarma | ARM | 1 o 0 | Activa o desactiva el indicador de alarma |
| Prueba del checksum | TEST | 1 o 0 | Activa o cancela la corrupción intencionada del siguiente mensaje de datos |

### Respuestas del satélite

| Identificador | Descripción |
| ------ | ------ |
| T | Temperatura en grados Celsius |
| H | Humedad relativa en porcentaje |
| MT | Temperatura media |
| MH | Humedad media |
| D | Distancia en centímetros |
| O | Orientación estimada del sensor en grados |
| X, Y, Z | Coordenadas de la posición orbital simulada en metros |
| C | Checksum del mensaje |
| K | Heartbeat del satélite |
| R | Comando de configuración aceptado |
| ERROR | Error detectado |

Ejemplos de mensajes:

```
{T:25.00;MT:24.50}
{H:45.00;MH:44.50}
{D:35;O:90.00}
{X:6771000.00;Y:0.00;Z:0.00}
```

## MEJORAS DEL SATÉLITE V4

### Comunicaciones

Se ha modificado el funcionamiento de las comunicaciones para evitar que el satélite transmita continuamente y pueda interferir con los mensajes enviados por la base.

El satélite responde a las solicitudes de datos y envía periódicamente un heartbeat para indicar que sigue disponible.

También se comprueba que los mensajes recibidos tengan un formato válido. Si se recibe una trama incompleta, demasiado larga o con caracteres no válidos, se descarta.

### Checksum

El checksum permite detectar alteraciones en los mensajes durante la comunicación.

Para calcularlo se suman los valores ASCII de los caracteres del mensaje y se obtiene el resto de dividir el resultado entre 256.

El satélite envía primero el checksum y posteriormente el mensaje.

Ejemplo:

```
{C:131}
{T:25.00}
```

También se pueden recibir comandos con checksum:

```
{SST:1;C:101}
```

El checksum de recepción puede configurarse como obligatorio mediante la variable ChecksumObligatorio. Si está desactivada, se aceptan mensajes sin checksum, pero si contienen uno, siempre se comprueba.

Para comprobar el funcionamiento de la detección de errores se puede utilizar el comando TEST:1, que altera el siguiente mensaje de datos después de calcular su checksum.

### Estadísticas de comunicación

El satélite almacena información sobre los mensajes recibidos y los errores detectados durante la comunicación.

Se pueden solicitar las estadísticas mediante:

```
send(SSE:1)
```

Ejemplo de respuesta:

```
{V:20;EC:2;ET:1;EB:0;EM:1}
```

| Identificador | Descripción |
| ------ | ------ |
| V | Tramas que han superado la validación |
| EC | Errores de checksum |
| ET | Errores de trama |
| EB | Desbordamientos del buffer |
| EM | Errores de comando |

Los contadores se reinician al reiniciar el Arduino.

### Radar de 360º

Se ha sustituido el servo utilizado para orientar el sensor de distancia por un motor paso a paso 28BYJ-48 controlado mediante un ULN2003.

El motor utiliza una secuencia de ocho fases y aproximadamente 4096 medios pasos por vuelta.

Se puede orientar el sensor de distancia a un ángulo determinado o activar un barrido automático.

```
send(O:90)
send(SCAN:1)
send(SCAN:0)
```

El barrido se realiza de 0º a 360º y de 360º a 0º, evitando que el motor gire continuamente en el mismo sentido y se enrollen los cables.

La orientación se calcula a partir de los pasos realizados por el motor y se envía junto con la distancia.

Al no disponer de un sensor de posición físico, la orientación es estimada y se debe colocar el motor en la posición inicial antes de encender el satélite.

### LED RGB

Se ha añadido un LED RGB para conocer el estado del satélite sin necesidad de consultar la base.

| Color | Estado |
| ------ | ------ |
| Azul | Satélite en espera |
| Verde | Funcionamiento normal |
| Rojo | Alarma o error del DHT |
| Amarillo | Modo autónomo |
| Morado | Modo de ahorro energético |
| Cian | Transmisión de información |

El color cian se mantiene durante 200 milisegundos después de enviar un mensaje y posteriormente se recupera el color correspondiente al estado del satélite.

### Control térmico

Se ha añadido un ventilador controlado automáticamente mediante la temperatura medida por el DHT11.

Cuando la temperatura alcanza los 26ºC, el ventilador se activa. Cuando baja hasta los 24ºC, se desactiva.

La diferencia entre ambos límites evita que el ventilador se encienda y apague constantemente cuando la temperatura está cerca del límite.

Además, mientras el ventilador está encendido, un servo realiza un barrido entre 45º y 135º para distribuir el aire.

También se puede controlar manualmente desde la base:

```
send(FAN:1)
send(FAN:0)
send(FAN:2)
```

El último comando permite recuperar el funcionamiento automático.

Este sistema representa el control térmico de la maqueta, ya que un ventilador no puede refrigerar mediante convección exterior en el vacío del espacio.

### Modo autónomo

Si el satélite está realizando mediciones y pasan 15 segundos sin recibir una trama válida de la base, entra automáticamente en modo autónomo.

En este modo:

- Continúa midiendo temperatura, humedad y distancia.
- Continúa calculando la posición orbital.
- Mantiene el control térmico automático.
- Detiene y desactiva el motor paso a paso.
- Continúa enviando el heartbeat.
- El LED RGB pasa a amarillo si no hay una alarma activa.

Cuando vuelve a recibir una trama válida, recupera el funcionamiento normal.

El objetivo es reducir la dependencia del satélite respecto a la base y permitir que continúe funcionando si se pierde temporalmente la comunicación.

### Modo de ahorro energético

El modo de ahorro energético se activa al recibir el comando SS:0.

En este modo:

- Se detienen las mediciones periódicas de distancia y posición orbital.
- Se desactivan las bobinas del motor paso a paso.
- Se reduce la frecuencia de las mediciones periódicas del DHT a una cada 10 segundos.
- Se mantiene el control térmico.
- Se mantienen las comunicaciones y el heartbeat.
- El LED RGB pasa a morado si no hay una alarma activa.

Se pueden seguir solicitando datos desde la base.

Para recuperar el funcionamiento normal se utiliza SS:1. Una orden de movimiento del radar también desactiva el modo de ahorro.

Este modo reduce la actividad de los componentes sin apagar completamente el satélite.

## COMPONENTES DEL SATÉLITE

| Componente | Pin Arduino |
| ------ | ------ |
| DHT11 | D13 |
| HC-SR04 TRIG | D6 |
| HC-SR04 ECHO | D7 |
| LoRa RX | D10 |
| LoRa TX | D11 |
| ULN2003 IN1 | D4 |
| ULN2003 IN2 | D8 |
| ULN2003 IN3 | D9 |
| ULN2003 IN4 | D12 |
| RGB rojo | D2 |
| RGB verde | D3 |
| RGB azul | D5 |
| Servo del ventilador | A1 |
| Control del ventilador | A2 |

El ventilador se controla mediante un transistor y un diodo de protección.

## USO

para abrir la programa que contiene el interfaz gráfico:

```
python ./base/ui.py
```

Es posible que sera necesario cambiar el port de comunicación:

```
device = '/dev/ttyACM0'
```

El port actual se puede ver en la implicación Arduino IDE

Por defecto, el archivo con la lista de eventos se guarda en la directoria de trabajo actual, para cambiar-lo, hay que editar la linea:

```
logFile = './event.log'
```

## TEST

Para comprobar el funcionamiento sin el segundo Arduino se puede usar la programa en /tests/base/sattelite-test para simular la conexión con un satélite.

### Prueba del satélite sin la base

También se puede comprobar el funcionamiento del satélite directamente desde el Monitor Serie de Arduino IDE sin utilizar la conexión LoRa.

Para ello se debe modificar la siguiente definición:

```cpp
#define MODO_PRUEBA_USB 1
```

El Monitor Serie debe estar configurado a 9600 baudios.

Los comandos se introducen directamente entre llaves:

```
{SS:1}
{SST:1}
{SSH:1}
{SSD:1}
{SSE:1}
{SCAN:1}
{SCAN:0}
{FAN:1}
{FAN:0}
{FAN:2}
{SS:0}
```

Para recuperar el funcionamiento mediante LoRa se debe volver a configurar:

```cpp
#define MODO_PRUEBA_USB 0
```

Durante las pruebas del RGB también se pueden utilizar las variables IgnorarErrorDHT e IgnorarTodosErrores para evitar que una alarma o error impida visualizar los demás estados.

En funcionamiento normal ambas variables deben estar desactivadas.
