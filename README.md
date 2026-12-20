# SAT Grupo 2

### [Video V1](https://drive.google.com/file/d/1hvOzGaZAGr3G5iYpnstDdow7pwcVJ2ZW/view?usp=sharing)

### [Video V2](https://drive.google.com/file/d/1JZbxgElAuV3N5PwONAfIJCs6YoMQGQos/view?usp=sharing)

### [Video V3](...)

## INTRODUCCIÓN

El proyecto se compone de una placa arduino conectada a un ordenador todo considerado el satélite y otra placa conectado a otro ordenador que en este caso es considerado base.

La carpeta base contiene todos los scripts utilizados por la base y la placa arduino asociada a esta.
La carpeta Satélite contiene todo lo relacionado al satélite.
La carpeta tests incluye los tests de base y de satélite.
La carpeta assets incluye los imágenes utilizados.

## DISTRIBUCIÓN

El satélite se encarga de contener los datos de sensores y mediante el lenguaje C en arduino se los envía por conexión LoRa a la otra placa, la base. La base se encarga de almacenar los datos e interpretarlos para hacer una gráfica, para ello, utiliza arduino para recibir la transmisión y recepción y una vez recolecta los datos, los envía a un código hecho con el lenguaje Python que hace toda la interpretación lógica de los datos.

## FUNCIONES

Las funciones disponibles son las siguientes: 
- Captura y transmisión de datos de temperatura, humedad, distancia y posición 
- Un resumen de los datos capturados con un análisis detallado 
- Control de dirección del sensor de distancia 
- Alarma de temperatura mayor que un valor determinado 

## INTERFAZ

La interfaz consiste de una lista de:
- Gráficos de temperatura, humedad, distancia y sus valores medios 
- Una visualización de la posición del satélite en orbita 
- Los controles y una linea para ejecutar comandos con la lista de comandos disponibles 
- Una lista de eventos

Se puede cambiar la gráfica actual, empezar y parar el envió da datos, cambiar donde se calculan los valores medios y crear un resumen de los datos capturados mediante los cuatro botones de control.
También se puede ejecutar comandos para hacer operaciones avanzadas. 

### COMANDOS 

| Comando | Argumentos | Descripción | Ejemplo |
| ------ | ------ | ------ | ------ |
| setPeriod() | numero real (segundos) | cambiar el periodo de transmisión | setPeriod(0.5) |
| setAlarm() | numero real (grado de Celsius) | encender una alarma cuando el medio de los 3 valores de temperatura anteriores supera el numero introducido | setAlarm(45) |
| setAngle() | numero entero entre 0 y 180 | cambiar la orientación del sensor de distancia al angulo introducido | setAngle(90) |
| scan() | texto ('on' / 'off') | empezar o parar el giro automático del sensor de distancia | scan(on) |
| log() | texto | crear una anotación el el registro de eventos | log(hay problema con el sensor de distancia) |
| send() | mensaje de protocolo | enviar un mensaje directamente al satellite | send(SSD:1) |
| addFilter() | clave | filtrar los eventos por palabra introducida (una llamada repetida resulta en el filtro (1r clave && 2n clave && ...) ) | addFilter(note) |
| clrFilter() | - | borrar todos los filtros | clrFilter() | 

## PROTOCOLO 
| Acción | Comando | Valores | Descripción |
| ------ | ------ | ------ | ------ |
| Empezar y Parar |	SS	| 1 o 0	| Si es 1 la transmisión continuará, si es 0 se detendrá	|
| Cambiar velocidad de Transmisión |	V |	x (segundos)	| La diferencia de tiempo entre mensaje y mensaje variará |	
| Cambiar orientación del satélite |	O	| 0-180º	| Cambiar la orientación del satélite	|
| Cambiar frecuencia de Transmisión |	B	| x (baudios)	| Cambia la frecuencia en Baudios a la que se efectúa la transmisión de datos	|
| Calcular Temperatura Media |	CTM	| 1 o 0	| Si es un 1 el satélite se encargará de calcular la temperatura media, si es 0 no	|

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

Para comprobar el funcionamiento sin el segundo Arduino se puede usar la programa en /tests/base/sattelite-test para simular la conexión con un satélite
