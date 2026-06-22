# Smart Parking ESP32

Sistema inteligente de control de acceso a un parking mediante ESP32, RFID, barrera automática, semáforo, buzzer, sensor IR y página web local.

Proyecto desarrollado para la asignatura de Procesadores Digitales.

Autores:
- Hugo Sanz
- Edgar Martirosyan


============================================================
1. DESCRIPCIÓN GENERAL DEL PROYECTO
============================================================

Smart Parking ESP32 es una maqueta funcional de un sistema de parking inteligente. El objetivo del proyecto es simular el control de entrada de vehículos autorizados a un aparcamiento mediante identificación RFID, gestión automática de una barrera física y monitorización del estado del parking desde una página web alojada en el propio ESP32.

El sistema permite que un usuario acerque una tarjeta o llavero RFID al lector RC522. El ESP32 lee el UID de la tarjeta y decide si el acceso está permitido o denegado. Si el UID es válido y todavía quedan plazas libres, la barrera se abre mediante un servomotor, se enciende el LED verde y el buzzer emite un pitido corto. La barrera permanece abierta hasta que el sensor IR detecta que el vehículo ha pasado. En ese momento, la barrera se cierra, se registra la entrada y se actualiza el contador de coches dentro del parking.

Si el UID no es válido, o si el parking está lleno, la barrera no se abre. En ese caso, se enciende el LED rojo, el buzzer emite una señal larga de alarma y se incrementa el contador de accesos denegados.

Además, el ESP32 crea una red WiFi propia y aloja una página web local. Desde esa web se puede consultar el estado del parking en tiempo real: número de coches dentro, plazas libres, accesos denegados, último UID leído, estado de la barrera, historial de eventos y registro de entradas. También se incluye un botón para registrar salidas del parking y otro para reiniciar el sistema.


============================================================
2. UTILIDAD DEL PROYECTO
============================================================

Este proyecto representa una versión simplificada pero funcional de un sistema real de control de acceso a parkings privados, comunidades, empresas o zonas restringidas.

La utilidad principal es automatizar el acceso de vehículos mediante tarjetas o llaveros RFID, evitando la apertura manual de una barrera. Además, el sistema permite controlar el aforo del parking y consultar el estado desde una interfaz web sin necesidad de instalar aplicaciones externas.

Aplicaciones posibles:
- Parking privado con acceso mediante tarjeta RFID.
- Control de entrada a garajes comunitarios.
- Acceso restringido a zonas privadas.
- Maqueta educativa para aprender ESP32, FreeRTOS, RFID, WiFi y control de actuadores.
- Prototipo ampliable con base de datos, usuarios configurables y notificaciones.


============================================================
3. FUNCIONAMIENTO DEL SISTEMA
============================================================

El funcionamiento completo del sistema se puede resumir en el siguiente flujo:

1. El ESP32 arranca y crea una red WiFi local llamada SmartParking_ESP32.
2. El servidor web queda disponible en la dirección http://192.168.4.1.
3. La primera tarjeta RFID leída se guarda como UID autorizado.
4. Cuando se acerca una tarjeta al lector RFID, el ESP32 lee su UID.
5. Si el UID no coincide con el autorizado:
   - La barrera permanece cerrada.
   - Se enciende el LED rojo.
   - El buzzer emite un pitido largo.
   - Se suma un acceso denegado.
   - La web actualiza el último evento.
6. Si el UID es válido pero el parking está lleno:
   - La barrera permanece cerrada.
   - Se enciende el LED rojo.
   - El buzzer emite un pitido largo.
   - Se suma un acceso denegado.
7. Si el UID es válido y hay plazas libres:
   - Se enciende el LED verde.
   - El buzzer emite un pitido corto.
   - El servomotor abre la barrera a 90 grados.
   - El sistema espera a que el sensor IR detecte el paso del coche.
8. Cuando el sensor IR detecta el vehículo:
   - La barrera baja.
   - El LED vuelve a rojo.
   - Se registra una entrada.
   - Se suma un coche dentro del parking.
   - Se guarda el UID y la hora relativa de entrada.
9. Desde la página web se puede pulsar el botón Registrar salida:
   - Se resta un coche del parking.
   - Se liberan plazas.
   - Se guarda el evento de salida.


============================================================
4. COMPONENTES UTILIZADOS
============================================================

Los componentes principales utilizados en el proyecto son:

1. ESP32 DevKit
   - Microcontrolador principal del proyecto.
   - Gestiona la lectura RFID, el sensor IR, el servo, LEDs, buzzer, WiFi, servidor web y tareas FreeRTOS.

2. Lector RFID RC522
   - Permite leer tarjetas o llaveros RFID de 13,56 MHz.
   - Se comunica con el ESP32 mediante SPI.
   - Cada tarjeta tiene un UID único que se usa para decidir si el acceso está permitido.

3. Servomotor SG90 180 grados
   - Simula la barrera física del parking.
   - Se controla mediante señal PWM.
   - En el proyecto se usa una posición cerrada y una posición abierta de 90 grados.

4. Sensor IR de obstáculos
   - Detecta el paso del coche después de abrir la barrera.
   - Permite cerrar la barrera solo cuando el coche ya ha pasado.
   - En la versión final se utiliza un sensor para confirmar la entrada.

5. LED verde
   - Indica acceso permitido.
   - Se enciende cuando la barrera se abre correctamente.

6. LED rojo
   - Indica acceso denegado, barrera cerrada o parking lleno.
   - Es el estado habitual cuando la barrera está cerrada.

7. Buzzer activo KY-012
   - Emite señales sonoras.
   - Pitido corto: acceso permitido.
   - Pitido largo: acceso denegado o parking lleno.

8. Protoboard y cables Dupont
   - Permiten montar el circuito y conectar todos los módulos al ESP32.

9. Resistencias de 330 ohmios
   - Se utilizan en serie con los LEDs para limitar la corriente.


============================================================
5. CONEXIONES FÍSICAS
============================================================

5.1. Conexiones del RFID RC522

RC522       -> ESP32
SDA / SS    -> GPIO5
SCK         -> GPIO18
MOSI        -> GPIO23
MISO        -> GPIO19
RST         -> GPIO4
3.3V        -> 3V3
GND         -> GND
IRQ         -> Sin conectar

Importante:
- El RC522 debe alimentarse a 3.3 V, nunca a 5 V.
- El pin SDA del RC522 no se usa como SDA de I2C, sino como CS/SS del bus SPI.


5.2. Conexiones del servomotor SG90

Servo              -> ESP32
Marrón / negro     -> GND
Rojo               -> 5V / VIN
Naranja / amarillo -> GPIO25

Recomendación:
Si el ESP32 se reinicia o el RFID se vuelve inestable al mover el servo, conviene alimentar el servo con una fuente externa de 5 V, uniendo siempre el GND de la fuente externa con el GND del ESP32.


5.3. Conexiones del sensor IR

Sensor IR   -> ESP32
VCC         -> 3V3
GND         -> GND
OUT / DO/S  -> GPIO32


5.4. Conexiones de los LEDs

LED verde:
GPIO26 -> resistencia 330 ohmios -> pata larga del LED verde
pata corta del LED verde -> GND

LED rojo:
GPIO27 -> resistencia 330 ohmios -> pata larga del LED rojo
pata corta del LED rojo -> GND


5.5. Conexiones del buzzer activo

Buzzer KY-012 -> ESP32
S / Signal    -> GPIO14
+ / VCC       -> 3V3
- / GND       -> GND


============================================================
6. CONFIGURACIÓN DEL ENTORNO
============================================================

El proyecto está desarrollado usando PlatformIO con framework Arduino.

Archivo platformio.ini recomendado:

[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200

lib_deps =
    madhephaestus/ESP32Servo@^3.0.6
    miguelbalboa/MFRC522@^1.4.12

Librerías usadas:
- Arduino.h: funciones base de Arduino.
- SPI.h: comunicación SPI con el lector RFID.
- MFRC522.h: control del módulo RFID RC522.
- ESP32Servo.h: control del servomotor SG90.
- WiFi.h: creación del punto de acceso WiFi.
- WebServer.h: servidor HTTP local.


============================================================
7. PARTES PRINCIPALES DEL CÓDIGO
============================================================

El archivo main.cpp está dividido en varios bloques funcionales para facilitar la lectura y la defensa del proyecto.


7.1. Librerías

En la primera parte se importan las librerías necesarias para controlar cada módulo del sistema.

- SPI y MFRC522 permiten usar el lector RFID.
- ESP32Servo permite controlar el servomotor.
- WiFi y WebServer permiten crear una red WiFi y alojar la página web.
- Arduino proporciona las funciones básicas del entorno.

Esta parte define las herramientas que utiliza el programa.


7.2. Pines

En este bloque se definen todos los pines usados por el proyecto.

Ejemplos:
- RFID_SS_PIN = GPIO5
- RFID_SCK_PIN = GPIO18
- SERVO_PIN = GPIO25
- IR_SENSOR_PIN = GPIO32
- LED_GREEN = GPIO26
- LED_RED = GPIO27
- BUZZER_PIN = GPIO14

La utilidad de esta sección es que todas las conexiones quedan centralizadas. Si en algún momento se cambia un pin físico, solo hay que modificarlo en esta parte.


7.3. Configuración general

Aquí se definen parámetros importantes del funcionamiento:

- SERVO_CLOSED: posición de la barrera cerrada.
- SERVO_OPEN: posición de la barrera abierta.
- IR_DETECTED_LEVEL: nivel lógico que indica detección en el sensor IR.
- TOTAL_SLOTS: número total de plazas del parking.
- AP_SSID y AP_PASS: nombre y contraseña de la red WiFi creada por el ESP32.
- RFID_COOLDOWN_MS: tiempo mínimo entre lecturas RFID para evitar lecturas repetidas.
- MAX_ENTRIES y MAX_EVENTS: tamaño del registro de entradas y eventos.

Esta sección permite ajustar el comportamiento general sin modificar la lógica interna.


7.4. Objetos principales

En esta parte se crean los objetos que representan los módulos más importantes:

- MFRC522 rfid: representa el lector RFID.
- Servo barrierServo: representa el servomotor de la barrera.
- WebServer server(80): representa el servidor web HTTP en el puerto 80.
- SemaphoreHandle_t stateMutex: mutex usado para proteger datos compartidos.

Estos objetos son la base sobre la que trabaja el resto del código.


7.5. Estado compartido del sistema

Este bloque contiene las variables que guardan el estado actual del parking:

- UID autorizado.
- Si ya se ha aprendido el UID válido.
- Si la barrera está abierta o cerrada.
- Si el sistema está esperando al sensor IR.
- Número de coches dentro.
- Número de accesos denegados.
- Último UID leído.
- Último evento registrado.
- Estado de la barrera.
- Historial de entradas.
- Historial de eventos.

Estas variables se llaman compartidas porque son usadas tanto por la tarea física del parking como por la tarea de la web. Por eso se protegen con un mutex.


7.6. Página web embebida

La página web está incluida directamente dentro del código como una cadena de texto grande que contiene HTML, CSS y JavaScript.

La web muestra:
- Coches dentro del parking.
- Plazas libres.
- Accesos denegados.
- Estado de la barrera.
- Último UID leído.
- Último evento.
- Tabla de entradas.
- Historial de eventos.

También tiene botones para:
- Registrar salida.
- Reiniciar parking.

El JavaScript de la web consulta periódicamente la ruta /data para actualizar la información sin recargar manualmente la página.


7.7. Funciones de estado y registro

Estas funciones gestionan la información interna del sistema.

Funciones principales:
- lockState(): bloquea el acceso al estado compartido.
- unlockState(): libera el acceso al estado compartido.
- getTimeString(): genera una hora relativa desde que arrancó el ESP32.
- addEvent(): añade un evento al historial.
- addEntryLocked(): registra una entrada con UID y hora.

Esta parte es importante porque permite que la web muestre un historial claro de lo ocurrido.


7.8. Funciones RFID

Este bloque contiene la lógica relacionada con el lector RC522.

Funciones principales:
- getUIDString(): convierte el UID leído a texto.
- finishRFIDRead(): finaliza correctamente una lectura.
- resetRFIDReader(): reinicia el lector RFID si es necesario.

En el proyecto, la primera tarjeta leída se guarda como UID autorizado. A partir de ese momento, el sistema compara cada UID leído con el autorizado.

Casos posibles:
- Primera lectura: se aprende el UID autorizado.
- UID válido y hay plazas: se abre la barrera.
- UID válido pero parking lleno: acceso denegado.
- UID no válido: acceso denegado.


7.9. Actuadores

En esta parte se controlan las salidas físicas:

- LED verde.
- LED rojo.
- Buzzer.

Funciones principales:
- setGreen(): enciende LED verde y apaga LED rojo.
- setRed(): enciende LED rojo y apaga LED verde.
- startBuzzer(): activa el buzzer durante un tiempo.
- updateBuzzer(): apaga el buzzer cuando termina el tiempo.
- feedbackAccessGranted(): indica acceso permitido.
- feedbackAccessDenied(): indica acceso denegado.

La ventaja de usar estas funciones es que la lógica del programa queda más clara y no se repiten instrucciones de LEDs y buzzer en todas partes.


7.10. Barrera

Este bloque controla el servomotor y el estado físico de la barrera.

Funciones principales:
- openGate(): abre la barrera a 90 grados, activa el LED verde y deja el sistema esperando el paso del coche.
- closeGateAndConfirmEntry(): cierra la barrera, registra la entrada y suma un coche dentro.
- isGateOpen(): devuelve si la barrera está abierta.

El punto clave es que la barrera no se cierra por tiempo. Permanece abierta hasta que el sensor IR detecta que el coche ha pasado.


7.11. Lógica del parking en Core 1

La lógica del parking se ejecuta en una tarea FreeRTOS fijada al core 1 del ESP32.

Esta parte se encarga de:
- Leer tarjetas RFID.
- Comprobar si el UID es válido.
- Comprobar si quedan plazas libres.
- Abrir la barrera si corresponde.
- Denegar el acceso si el UID no es válido o el parking está lleno.
- Leer el sensor IR.
- Cerrar la barrera cuando el coche pasa.
- Actualizar LEDs y buzzer.

Esta tarea representa la parte física y de control en tiempo real de la maqueta.


7.12. Web en Core 0

La parte web se ejecuta en una tarea FreeRTOS fijada al core 0.

Rutas principales del servidor:

- / : envía la página web principal.
- /data : envía los datos actuales del parking en formato JSON.
- /exit : registra una salida desde la web.
- /reset : reinicia el estado del parking.

La ruta /data es fundamental porque permite que la web se actualice automáticamente cada segundo.


7.13. Tareas FreeRTOS Dual Core

El proyecto usa dos tareas principales:

1. taskParkingCore1
   - Ejecutada en core 1.
   - Gestiona RFID, IR, servo, LEDs, buzzer y lógica de acceso.

2. taskWebCore0
   - Ejecutada en core 0.
   - Atiende el servidor web y las peticiones HTTP.

Esto permite defender que el proyecto aprovecha los dos cores del ESP32 de forma explícita.


7.14. Setup

El setup inicializa todo el sistema:

- Inicia el monitor serie.
- Crea el mutex.
- Configura los pines.
- Coloca el LED rojo encendido y la barrera cerrada.
- Inicializa el servomotor.
- Inicializa SPI y el lector RFID.
- Crea el punto de acceso WiFi.
- Inicia el servidor web.
- Crea las dos tareas FreeRTOS.

Después del setup, el sistema queda listo para funcionar.


7.15. Loop vacío

El loop principal queda prácticamente vacío porque el trabajo real lo hacen las tareas FreeRTOS.

Esto demuestra que el proyecto no depende de un único bucle principal, sino de una estructura multitarea.


============================================================
8. USO DE FREERTOS Y DOBLE CORE
============================================================

Una de las características más importantes del proyecto es el uso de FreeRTOS con dos tareas fijadas a cores diferentes.

En el ESP32 clásico:
- Core 0: PRO_CPU, relacionado normalmente con protocolos como WiFi y Bluetooth.
- Core 1: APP_CPU, usado normalmente para la aplicación principal.

En este proyecto se usa:

Core 0:
- WiFi.
- Servidor web.
- Peticiones HTTP.
- Actualización de datos para la web.

Core 1:
- Lectura RFID.
- Sensor IR.
- Control del servo.
- LEDs.
- Buzzer.
- Lógica de acceso al parking.

La separación tiene sentido porque permite que la interfaz web y el control físico funcionen de manera independiente. Aunque la web esté recibiendo peticiones, la tarea física puede seguir leyendo RFID y controlando la barrera.

Como ambas tareas comparten datos, se utiliza un mutex. El mutex evita que una tarea modifique datos mientras la otra los está leyendo.

Ejemplo de datos compartidos:
- Número de coches dentro.
- Último UID.
- Estado de la barrera.
- Historial de eventos.
- Registro de entradas.


============================================================
9. FUNCIONALIDAD DE LA PÁGINA WEB
============================================================

La página web es una interfaz de monitorización y administración del parking.

Para acceder:
1. Encender el ESP32.
2. Conectarse desde el móvil u ordenador a la red WiFi:
   SmartParking_ESP32
3. Introducir la contraseña:
   12345678
4. Abrir el navegador y entrar en:
   http://192.168.4.1

La web muestra:

1. Coches dentro
   Muestra cuántos coches hay actualmente dentro del parking.

2. Plazas libres
   Se calcula restando los coches dentro al número total de plazas.

3. Accesos denegados
   Cuenta las veces que un UID incorrecto o un parking lleno han bloqueado la entrada.

4. Estado de la barrera
   Indica si la barrera está abierta o cerrada.

5. Último UID leído
   Muestra la última tarjeta o llavero detectado por el RFID.

6. Último evento
   Muestra la última acción registrada por el sistema.

7. Registro de entradas
   Guarda el UID y la hora relativa de cada entrada.

8. Historial de eventos
   Muestra acciones importantes como accesos autorizados, denegados, entradas registradas, salidas o reinicios.

9. Botón Registrar salida
   Permite simular la salida de un coche. Al pulsarlo, se resta un coche del parking y se libera una plaza.

10. Botón Reset parking
   Reinicia contadores y registros del sistema.


============================================================
10. INSTRUCCIONES DE USO PASO A PASO
============================================================

10.1. Preparar el proyecto

1. Instalar Visual Studio Code.
2. Instalar la extensión PlatformIO.
3. Crear un proyecto para ESP32 DevKit.
4. Copiar el archivo main.cpp en la carpeta src.
5. Copiar el contenido correcto en platformio.ini.
6. Conectar el ESP32 al ordenador por USB.
7. Subir el programa al ESP32.
8. Abrir el monitor serie a 115200 baudios.


10.2. Encender y comprobar arranque

Al iniciar, el monitor serie debe mostrar mensajes similares a:

SMART PARKING ESP32 - DUAL CORE
WiFi AP creado
SSID: SmartParking_ESP32
Password: 12345678
IP: 192.168.4.1
Task Parking ejecutandose en core 1
Task Web ejecutandose en core 0

Esto confirma que el sistema ha arrancado, ha creado la red WiFi y ha lanzado las dos tareas FreeRTOS.


10.3. Acceder a la web

1. Desde un móvil o portátil, buscar la red WiFi SmartParking_ESP32.
2. Conectarse usando la contraseña 12345678.
3. Abrir el navegador.
4. Entrar en http://192.168.4.1.
5. Verificar que aparecen los contadores y el estado del parking.


10.4. Registrar la tarjeta autorizada

1. Acercar la tarjeta RFID que se quiere usar como válida.
2. El sistema guarda ese UID como autorizado.
3. Retirar la tarjeta.
4. Volver a acercarla para probar la apertura de la barrera.

Nota: La primera lectura no abre la barrera. Solo aprende el UID autorizado.


10.5. Entrada válida

1. Acercar la tarjeta autorizada.
2. El sistema detecta UID válido.
3. El LED verde se enciende.
4. El buzzer hace un pitido corto.
5. El servo abre la barrera a 90 grados.
6. Pasar un objeto o coche por delante del sensor IR.
7. El sensor detecta el paso.
8. La barrera baja.
9. Se suma un coche dentro del parking.
10. La web actualiza el registro de entrada.


10.6. Acceso denegado

1. Acercar un llavero o tarjeta no autorizada.
2. El sistema detecta UID no válido.
3. La barrera no se abre.
4. El LED rojo se enciende.
5. El buzzer hace un pitido largo.
6. Se suma un acceso denegado.
7. La web muestra el evento.


10.7. Parking lleno

1. Cuando el número de coches dentro alcanza el total de plazas, el parking se considera lleno.
2. Aunque se acerque un UID válido, el sistema no abre la barrera.
3. Se activa el LED rojo y el buzzer largo.
4. Se incrementa el contador de accesos denegados.


10.8. Registrar salida

1. Entrar en la web.
2. Pulsar Registrar salida.
3. El número de coches dentro disminuye.
4. Las plazas libres aumentan.
5. Se añade un evento de salida.


10.9. Reiniciar parking

1. Entrar en la web.
2. Pulsar Reset parking.
3. Se reinician los contadores y registros.
4. El sistema queda preparado para nuevas pruebas.


============================================================
11. DECISIONES DEL ESP32
============================================================

El ESP32 toma decisiones según los siguientes casos:

Caso 1: Primera tarjeta detectada
- El sistema guarda el UID como autorizado.
- No abre todavía la barrera.

Caso 2: UID no válido
- Barrera cerrada.
- LED rojo.
- Buzzer largo.
- Se suma acceso denegado.

Caso 3: UID válido y hay plazas libres
- LED verde.
- Buzzer corto.
- Servo abre barrera.
- Espera al sensor IR.
- Cuando el IR detecta el paso, cierra y registra entrada.

Caso 4: UID válido pero parking lleno
- Barrera cerrada.
- LED rojo.
- Buzzer largo.
- Se suma acceso denegado.

Caso 5: Salida desde web
- Se resta un coche.
- Se libera una plaza.
- Se registra evento de salida.


============================================================
12. PROBLEMAS ENCONTRADOS Y SOLUCIONES
============================================================

Durante el desarrollo aparecieron varios problemas importantes.


12.1. Cambio de idea inicial

La idea inicial era un proyecto basado en sensores de barrera óptica KY-010. Sin embargo, estos sensores tienen una ranura de detección muy pequeña y no eran adecuados para detectar el paso de un coche en una maqueta de parking.

Solución:
Se adaptó el proyecto a un sistema de parking inteligente con RFID, servo, sensor IR, LEDs, buzzer y web.


12.2. Sensor IR defectuoso

Inicialmente se planteó usar dos sensores IR: uno para entrada y otro para salida. Sin embargo, uno de los sensores no funcionaba correctamente. Se comportaba de forma inestable o no detectaba de manera fiable.

Solución:
Se decidió usar un sensor IR fiable para confirmar la entrada y gestionar la salida mediante un botón en la página web.


12.3. RFID inestable

En algunas pruebas, el RC522 detectaba tarjetas inexistentes o dejaba de leer después de varias lecturas.

Causas posibles:
- Cableado flojo.
- Alimentación 3V3 incorrecta.
- Masa común mal conectada.
- Ruido eléctrico del servo.

Solución:
Se revisó el cableado, se conectó correctamente el pin 3V3 del ESP32 a la protoboard y se comprobó la masa común. Después de corregir la alimentación, el RFID funcionó correctamente.


12.4. Servo y alimentación

El servo puede consumir más corriente que otros componentes y provocar caídas de tensión si se alimenta directamente desde el ESP32 en ciertas condiciones.

Solución recomendada:
Usar alimentación externa de 5 V para el servo si aparecen reinicios o fallos, siempre compartiendo GND con el ESP32.


12.5. Código demasiado extenso

La página web embebida ocupa muchas líneas de código, pero permite tener una interfaz más completa y visual.

Decisión:
Mantener una web más completa aunque el código sea más largo, porque mejora la demostración del proyecto y permite justificar mejor la parte de conectividad.


============================================================
13. MEJORAS FUTURAS
============================================================

El proyecto funciona correctamente como maqueta, pero se podría mejorar en varios aspectos:

1. Añadir segundo sensor IR fiable
   Permitiría automatizar también la salida física del parking.

2. Gestión de usuarios desde la web
   Se podrían añadir o eliminar UID autorizados directamente desde la interfaz web.

3. Memoria persistente
   Actualmente los datos se pierden al reiniciar. Se podría usar NVS para guardar UID autorizados, historial o configuración.

4. Hora real
   Ahora se usa una hora relativa desde el arranque. Se podría usar NTP si el ESP32 se conecta a internet.

5. Notificaciones
   Se podrían enviar avisos por Telegram, MQTT o correo cuando haya accesos denegados o parking lleno.

6. Alimentación independiente
   Usar una fuente externa estable para el servo y un diseño eléctrico más robusto.

7. Carcasa o PCB
   Montar el circuito en una placa más estable para evitar cables sueltos en protoboard.

8. Base de datos externa
   Registrar entradas y salidas en un servidor para análisis posterior.


============================================================
14. REPARTO DEL TRABAJO
============================================================

El trabajo se repartió de forma que cada integrante pudiera defender una parte coherente del proyecto.


14.1. Hugo Sanz

Hugo se encargó principalmente de la parte física y funcional de la maqueta:

- Montaje y conexión de componentes.
- Pruebas individuales de LEDs, buzzer, servo, RFID y sensor IR.
- Validación del funcionamiento del RC522.
- Control de la barrera con el servomotor.
- Lógica de acceso mediante UID RFID.
- Gestión del comportamiento ante UID válido, UID no válido y parking lleno.
- Integración del sensor IR para cerrar la barrera tras el paso del coche.
- Depuración de problemas de alimentación y cableado del RFID.
- Defensa de la parte de hardware y lógica del parking en core 1.


14.2. Edgar Martirosyan

Edgar se encargó principalmente de la parte web, estructura del programa y organización multitarea:

- Diseño de la página web local.
- Implementación del servidor HTTP en el ESP32.
- Creación de la red WiFi propia del ESP32 en modo Access Point.
- Implementación de las rutas /, /data, /exit y /reset.
- Registro de entradas con UID y hora relativa.
- Contador de coches dentro, plazas libres y accesos denegados.
- Botón de salida desde la web.
- Organización del código con FreeRTOS en dos cores.
- Uso del mutex para proteger el estado compartido.
- Defensa de la parte de web, WiFi, estado compartido y core 0.


============================================================
15. CONCLUSIÓN
============================================================

Smart Parking ESP32 es una maqueta funcional que integra sensores, actuadores, comunicación inalámbrica y programación multitarea en un único sistema.

El proyecto permite controlar la entrada de vehículos mediante RFID, accionar una barrera con un servomotor, indicar el estado mediante LEDs y buzzer, detectar el paso del vehículo con un sensor IR y monitorizar el estado completo desde una página web local.

Además, el uso de FreeRTOS con dos tareas fijadas a cores distintos permite aprovechar la arquitectura dual-core del ESP32. Una tarea se encarga de la parte física del parking y otra de la web y comunicación WiFi.

Durante el desarrollo se resolvieron problemas reales de hardware, como sensores defectuosos, alimentación inestable y comportamiento irregular del RFID. Estas incidencias obligaron a adaptar el diseño inicial y priorizar una solución robusta y demostrable.

Como resultado, el proyecto final cumple su objetivo principal: simular un sistema de parking inteligente, visual, funcional y defendible desde el punto de vista de hardware, software, conectividad y concurrencia.


============================================================
16. RESUMEN RÁPIDO PARA USO
============================================================

1. Conectar todos los componentes según el esquema de pines.
2. Subir el código al ESP32 desde PlatformIO.
3. Abrir monitor serie a 115200 baudios.
4. Conectarse al WiFi SmartParking_ESP32.
5. Abrir http://192.168.4.1.
6. Acercar una primera tarjeta para guardarla como autorizada.
7. Volver a acercarla para abrir la barrera.
8. Pasar el coche por el sensor IR para cerrar y registrar entrada.
9. Usar la web para ver plazas, registros y accesos denegados.
10. Usar Registrar salida para liberar plazas.

