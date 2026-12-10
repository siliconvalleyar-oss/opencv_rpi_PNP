
PROMPT UNICO Y DEFINITIVO: PROYECTO C++ RASPBERRY PI + OPENCV + BCM2835 PARA VISION DE PICK-AND-PLACE

Debes generar un proyecto C++ completo para Raspberry Pi, compatible con 32 y 64 bits, que use OpenCV para vision artificial y la libreria bcm2835 para control de hardware GPIO/SPI/I2C. El objetivo funcional es un modulo de vision para una maquina pick-and-place: capturar imagenes de la camara situada en la base, detectar si hay un componente, calcular su angulo de orientacion y enviar comandos a la maquina para que gire o posicione correctamente el componente. El proyecto debe ser autocontenido, compilable con make, y debe incluir todo el codigo fuente, cabeceras, scripts de instalacion, documentacion y archivos de configuracion.

======================================================================
ESTRUCTURA OBLIGATORIA: CREAR TODOS LOS DIRECTORIOS Y ARCHIVOS
======================================================================

bin/
  App

config/
  config.cfg
  hardware.cfg

docs/
  API.md
  ARCHITECTURE.md
  BLUETOOTH.md
  BUILD.md
  CHANGELOG.md
  CONTRIBUTING.md
  DEPLOY.md
  doxygen/
  HARDWARE.md
  INSTALLS_DEPS.md
  LEARNINGS.md
  MEMORY_MAP.md
  ROADMAP.md
  SECURITY.md
  SKILLS.md
  TODO.md
  TROUBLESHOOTING.md

include/
  core/
    Device_t.hpp
  drivers/
  engine/
    VisionProcessor.hpp
    ComponentDetector.hpp
    MotionCommander.hpp
  libraries/
  nlohmann/
    json.hpp
  oled/
    SSD1306_OLED_font.hpp
    SSD1306_OLED_graphics.hpp
    SSD1306_OLED.hpp
    SSD1306_OLED_Print.hpp
  security/

LICENSE

Makefile

obj/

README.md

scripts/
  install_deps.sh
  setup_git.sh

src/
  engine/
    VisionProcessor.cpp
    ComponentDetector.cpp
    MotionCommander.cpp
  main.cpp
  oled/
    SSD1306_OLED.cpp
    SSD1306_OLED_font.cpp
    SSD1306_OLED_graphics.cpp
    SSD1306_OLED_Print.cpp

VERSION

======================================================================
REQUISITOS FUNCIONALES DEL CODIGO
======================================================================

1. NUCLEO DE VISION: VisionProcessor / ComponentDetector

- Usa OpenCV para capturar fotogramas desde la camara de Raspberry Pi.
- La camara puede ser la oficial CSI o una USB. Para la camara CSI, asumir que el modulo bcm2835-v4l2 esta cargado y que el dispositivo aparece como /dev/video0 o similar, de modo que cv::VideoCapture funcione.
- El procesamiento debe seguir un pipeline tipico de vision industrial:
  1. Captura del fotograma en gris o color.
  2. Preprocesado: desenfoque, umbralizacion adaptativa o espacio HSV segun el tipo de componente.
  3. Deteccion de contornos con cv::findContours.
  4. Para el contorno mas relevante, el de mayor area o el que cumpla un area minima, calcular el rectangulo rotado minimo con cv::minAreaRect.
- Calculo del angulo: a partir de cv::RotatedRect obtener los cuatro puntos con rotatedRect.points(). Para evitar la ambiguedad de que minAreaRect puede devolver el angulo tomando como referencia el lado corto o el largo, elegir el borde mas largo del rectangulo y calcular el angulo respecto a la horizontal, eje X, usando acos sobre el producto punto.
- La funcion de deteccion debe devolver un booleano indicando si se encontro un componente y, por referencia o mediante una estructura, la posicion del centro cv::Point2f y el angulo calculado en grados.

2. TRIGGER DE LLEGADA A LA BASE DE LA CAMARA

- La camara esta en la base y el componente llega alli transportado por la maquina.
- Prever una senal de disparo por GPIO: un pin configurado como entrada que, al activarse por flanco ascendente, indique que el componente esta sobre la camara.
- En el bucle principal de Device_t::run(), consultar ese pin con bcm2835_gpio_lev(). Solo cuando el trigger este activo se procesa el fotograma para deteccion y calculo del angulo. Esto evita procesar imagenes vacias o inutiles y se alinea con el funcionamiento real de una pick-and-place.

3. ENVIO DE COMANDOS DE CORRECCION: MotionCommander

- Una vez calculado el angulo y opcionalmente la posicion del centro, el sistema debe enviar un comando a la maquina para que gire la boquilla o ajuste la posicion.
- El medio de comunicacion con la electronica de control, drivers de motores, Arduino, STM32, etc., debe implementarse con bcm2835.
- Implementar al menos una via de forma funcional:
  - GPIO con pulsos paso/direccion: si el driver de la boquilla acepta senales de paso y direccion, generar los pulsos necesarios con bcm2835_gpio_write() y retardos, o conmutar un pin de direccion segun el signo del angulo. Tambien se puede enviar un pulso de strobe cuando el comando esta listo.
  - SPI: si se utiliza un driver o microcontrolador que recibe comandos por SPI, inicializar el bus con bcm2835_spi_begin() y enviar los bytes correspondientes al angulo y la accion: girar, colocar, etc.
- El comando debe ser relativo: el angulo detectado se usa para calcular cuanto debe girar la boquilla para alinear el componente. Si el angulo detectado es, por ejemplo, menos 12.5 grados, el comando enviado debe indicar un giro de mas 12.5 grados o el que corresponda segun la convencion de la maquina. La logica de conversion debe estar comentada y ser ajustable mediante parametros en config.cfg.

4. ESTRUCTURA DE Device_t Y main.cpp

- El main.cpp debe tener el siguiente formato exacto, sin cambios en la logica:

  #include <memory>
  #include "Device_t.hpp"

  int main() {
      auto device = std::make_unique<Device::Device_t>();
      device->run();
      return 0;
  }

- La clase Device_t, en el namespace Device, debe tener un metodo run() que contenga el bucle principal:
  1. Inicializar bcm2835 con bcm2835_init().
  2. Inicializar la camara con cv::VideoCapture.
  3. Configurar el pin de trigger como entrada y los pines de salida GPIO/SPI para los comandos.
  4. Entrar en un bucle:
     - Leer el estado del trigger.
     - Si el trigger esta activo, capturar un fotograma.
     - Llamar a ComponentDetector para obtener found, center y angle.
     - Si found, llamar a MotionCommander para enviar el comando de correccion.
     - Opcional: mostrar el resultado en consola o en la pantalla OLED.
  5. Al salir, liberar recursos con bcm2835_close() y cap.release().
- No usar new/delete explicitos. La memoria se gestiona con std::unique_ptr.
- Incluir siempre #include <memory> para gestion inteligente de memoria.
- Definir un namespace, por ejemplo Device, y dentro una clase Device_t.

======================================================================
VERSION DE LA APLICACION EN TIEMPO DE COMPILACION
======================================================================

- La version de la aplicacion NO se lee del archivo VERSION en tiempo de ejecucion, sino que se define como una macro en tiempo de compilacion.
- El Makefile debe pasar la version al compilador usando -DVERSION="$(VERSION)" o similar, leyendo el numero del archivo VERSION.
- En el codigo, por ejemplo en Device_t o en main, se debe mostrar la version al iniciar la aplicacion, por ejemplo imprimiendo por consola: App v1.2.3.
- Ademas, se debe soportar un argumento de linea de comandos, por ejemplo --version, que muestre la version y termine la ejecucion.
- Todo el codigo debe estar completamente documentado con comentarios, explicando que hace cada funcion, clase y partes importantes.

======================================================================
SCRIPTS Y MAKEFILE
======================================================================

- scripts/install_deps.sh:
  * Debe instalar bcm2835, descargando y compilando desde el sitio oficial o usando apt.
  * Debe instalar OpenCV con libopencv-dev y dependencias de video con v4l-utils.
  * Debe instalar g++, make, git y otras dependencias necesarias.
  * Debe funcionar en Raspberry Pi OS de 32 y 64 bits.

- Makefile:
  * Debe leer la version del archivo VERSION con $(shell cat VERSION) y pasarla como -DVERSION="..." a todos los objetos.
  * Compila todos los .cpp de src/ y sus subdirectorios, generando los .o en obj/ manteniendo la jerarquia, por ejemplo obj/src/main.o, obj/src/oled/SSD1306_OLED.o, obj/src/engine/VisionProcessor.o.
  * El binario final se llama App y se coloca en bin/.
  * Debe enlazar con la libreria bcm2835 con -lbcm2835.
  * Debe detectar la version de OpenCV instalada y usar pkg-config --cflags --libs opencv4.
  * Debe enlazar tanto bcm2835 como OpenCV: -lbcm2835 $(shell pkg-config --libs opencv4).
  * Debe usar -std=c++17 o superior.
  * Debe soportar ambas arquitecturas, 32 y 64 bits, mediante flags condicionales o deteccion automatica.
  * Incluye objetivos: all, clean, distclean, install opcional.

- generate_basic_src.sh:
  * Puede ser un script auxiliar para generar archivos fuente. Puede estar vacio o contener una ayuda basica.

- scripts/setup_git.sh:
  * Script que pregunta interactivamente los datos y configura el repositorio Git.
  * Debe verificar si gh esta instalado. Si no, ofrecer la opcion de crear el repositorio localmente y mostrar los pasos para el remoto.

======================================================================
CREACION DEL REPOSITORIO GIT DESDE SHELL
======================================================================

El proceso de generacion del proyecto debe incluir la creacion de un repositorio Git. El script o el asistente debe interactuar con el usuario y preguntar:

- Nombre de usuario en la plataforma GitHub, GitLab, etc.
- Credenciales, token de acceso o pedir que ya esten configuradas globalmente.
- Nombre del repositorio, que coincidira con el nombre del proyecto.
- Visibilidad: publico o privado.

Con estos datos, el sistema debe ejecutar los siguientes comandos desde la shell, por ejemplo al final del script de generacion:

1. git init
2. git add .
3. git commit -m "Initial commit"
4. gh repo create NOMBRE --public o --private --source=. --remote=origin --push
   Si se usa GitHub CLI, o alternativamente:
   - Crear el repositorio via API con curl y luego agregar el remote.
5. git push -u origin main o master

Si no se dispone de GitHub CLI, se debe proporcionar instrucciones claras para que el usuario cree el repositorio manualmente y luego ejecute los comandos git remote add y git push. El asistente debe generar un script, por ejemplo setup_git.sh, que automatice todo el proceso y que pueda ejecutarse despues de la generacion de archivos. El script debe verificar si gh esta instalado; si no, debe ofrecer la opcion de crear el repositorio localmente y mostrar los pasos para el remoto.

Preguntar el nombre del proyecto en Git y el usuario de Git, y donde estan las credenciales para crearlo con la AI.

======================================================================
DOCUMENTACION: ARCHIVOS .MD
======================================================================

- Leer, si existen, los archivos docs/LEARNINGS.md y docs/WORKFLOW.md y completarlos con informacion relevante al proyecto: aprendizajes, flujo de trabajo, etc. Si no existen, crearlos con contenido util.
- Completar TODOS los archivos .md de docs/ con descripciones coherentes y apropiadas para cada tema: API, arquitectura, instalacion, uso, etc. No dejar ninguno vacio.
- README.md debe incluir:
  * Nombre del proyecto y descripcion general.
  * Requisitos: Raspberry Pi, OpenCV, bcm2835, Git, gh opcional.
  * Instrucciones de compilacion e instalacion usando make y el script de dependencias.
  * Indicacion explicita de que la aplicacion es compatible con Raspberry Pi de 32 bits y 64 bits.
  * Un ejemplo basico de uso.
  * Mencion de que la version se muestra al inicio y con --version.
  * Instrucciones para configurar el repositorio Git: ejecutar setup_git.sh o los pasos manuales.

Puntos clave que deben reflejarse en la documentacion:

- ARQUITECTURA.md y ARCHITECTURE.md: describir el flujo Camara -> OpenCV -> ComponentDetector -> MotionCommander -> bcm2835 -> Maquina.
- HARDWARE.md: explicar la conexion de la camara CSI o USB, el pin de trigger y los pines o bus utilizados para enviar los comandos GPIO o SPI.
- USAGE.md: mostrar un ejemplo de ejecucion: ./bin/App --version y ./bin/App en modo normal. Explicar que la aplicacion espera el trigger para procesar.
- TROUBLESHOOTING.md: incluir problemas comunes como camara no detectada, revisar bcm2835-v4l2; angulo ambiguo, revisar la logica del borde mas largo; o comandos no enviados, revisar pines de bcm2835.

======================================================================
CONTENIDO ADICIONAL
======================================================================

- Los archivos de cabecera y fuente de la pantalla OLED SSD1306 deben estar implementados, aunque sea con funciones basicas o declaraciones, pero que compilen sin errores.
- El archivo VERSION debe contener un numero de version, por ejemplo 0.1.0.
- config/config.cfg debe contener parametros de vision y control, por ejemplo area minima, umbral, pin de trigger, modo GPIO o SPI, pasos por grado, etc.
- config/hardware.cfg debe contener pines GPIO, bus SPI/I2C y otra configuracion de hardware.
- include/nlohmann/json.hpp puede ser vacio o la libreria oficial.

======================================================================
COMENTARIOS Y DOCUMENTACION DEL CODIGO
======================================================================

- Todo el codigo fuente, archivos .cpp y .hpp, debe estar ampliamente comentado en espanol o ingles, de forma consistente, explicando:
  * El proposito de cada clase, metodo y funcion.
  * Los parametros y retornos.
  * La logica importante.
  * Las decisiones de diseno.
- Tambien se deben incluir comentarios de tipo Doxygen si se desea, para facilitar la generacion de documentacion.
- El codigo debe ser legible y seguir buenas practicas de programacion: nombres descriptivos, const-correctness, etc.

======================================================================
ENTREGABLE FINAL
======================================================================

El asistente debe generar todos los archivos y carpetas con el contenido adecuado. El codigo debe compilar sin errores en una Raspberry Pi, simulada o real, usando make, enlazando correctamente OpenCV y bcm2835. La logica de Device_t::run() debe implementar el ciclo completo: espera de trigger, captura, deteccion de componente, calculo de angulo y envio de comando de correccion. La documentacion debe estar completa, bien redactada y orientada a esta funcionalidad de vision para pick-and-place. Todo debe ser funcional, coherente y seguir las especificaciones dadas, incluyendo la configuracion del repositorio Git mediante interaccion con el usuario.
```
