# Melchilenio

# 🚌 Descripcion

Es un carrito diferencial controlado por ESP32, el cual implementa un puente h, sensor de ultrasonido y regulador de voltaje, este permite ser controlado de forma remota, a traves de un control o del teclado, este es alimentado con 3 pilas de 3.7V, este usa un total de 6 nodos. Sin embargo, se activan dependiendo de la forma de uso (teclado o control) este carrito contiene un chasis el cual simula el transporte publico en Bogota, Colombia, Transmilenio 



<!-- Tablas -->
| Nombre  | Cantidad | Descripcion |
|---|---|---|
|ESP32|1|TODO|
|Sensor ultrasonico|1|Sensor que detecta la distancia a la que se encuentra un objeto|
|Regulador de voltaje|1|Regular voltaje|
|Puente H|1|Control de motores|
|Motores|2|Generar movimiento|
|Chasis|1|Soporte de piezas|

#  Archivos

En el repositorio se pueden encontrar las siguientes carpetas:

<!-- emnumerar -->
* topics_activity : Esta carpeta no hace parte de la implementación del proyecto, fue principalmente para el aprendizaje.  
* mechi_melchi: Carpeta raiz de los archivos de arranque de platformio
* pkge_melchi: Carpeta raiz de los archivos de arranque de ROS2

<pre>
├── melchi_melchi
│   ├── include
│   │   ├── carrito.h
│   │   └── README
│   ├── lib
│   │   └── README
│   ├── platformio.ini
│   ├── src
│   │   ├── carrito.cpp
│   │   ├── host
│   │   ├── host.cpp
│   │   └── main.cpp
│   └── test
│       └── README
├── pkge_melchi
│   ├── CMakeLists.txt
│   ├── include
│   │   └── pkge_melchi
│   ├── package.xml
│   └── src
│       ├── esp32_motor_bridge_node.cpp
│       ├── esp32_sensor_bridge_node.cpp
│       ├── gamepad_teleop_node.cpp
│       ├── obstacle_detector_node.cpp
│       ├── safety_controller_node.cpp
│       └── teleop_keyboard_node.cpp
├── README.md
└── topics_activity
    ├── CMakeLists.txt
    ├── include
    │   └── topics_activity
    │       └── pub_string_topic.hpp
    ├── package.xml
    └── src
        ├── main.cpp
        └── pub_string_topic.cpp
</pre>

Aqui podemos visualizar el arbol de archivos en los que se encuentran los paquetes y nodos necesarios para la ejecución.


# Carrito ROS2 + ESP32

Este proyecto permite controlar un carrito de forma inalámbrica usando ROS2, una ESP32 en modo Access Point y un control de Xbox.  
La ESP32 recibe comandos por WiFi para mover los motores y también envía la distancia medida por el sensor ultrasónico.

---

## Estructura del proyecto

```text
ras_ws/
├── src/
│   ├── melchi_melchi/        # Proyecto PlatformIO para la ESP32
│   └── pkge_melchi/          # Paquete ROS2
│       ├── CMakeLists.txt
│       ├── package.xml
│       └── src/
│           ├── gamepad_teleop_node.cpp
│           ├── teleop_keyboard_node.cpp
│           ├── safety_controller_node.cpp
│           ├── obstacle_detector_node.cpp
│           ├── esp32_motor_bridge_node.cpp
│           └── esp32_sensor_bridge_node.cpp
```

---

## Crear workspace

```bash
mkdir -p ~/ras_ws/src
cd ~/ras_ws/src
```

Crear el paquete ROS2:

```bash
ros2 pkg create pkge_melchi --build-type ament_cmake --dependencies rclcpp std_msgs sensor_msgs
```

---

## Compilar

Desde la raíz del workspace:

```bash
cd ~/ras_ws
colcon build --packages-select pkge_melchi
source install/setup.bash
```

Verificar ejecutables:

```bash
ros2 pkg executables pkge_melchi
```

---

## Conexión con la ESP32

Antes de ejecutar los nodos, se debe subir el código de PlatformIO a la ESP32 y conectar el PC a la red WiFi creada por la ESP32.

```text
Red WiFi: Esp32
Contraseña: 12345678
IP ESP32: 192.168.4.1
```

La ESP32 usa dos puertos TCP:

```text
Puerto 80 → comandos de motores
Puerto 81 → lectura del sensor ultrasónico
```

---

## Nodos principales

| Nodo | Función |
|---|---|
| `joy_node` | Lee el control Xbox y publica `/joy` |
| `gamepad_teleop_node` | Convierte las flechas del control en comandos `w`, `a`, `s`, `d`, `x` |
| `safety_controller_node` | Bloquea el avance si hay obstáculo |
| `esp32_motor_bridge_node` | Envía comandos de movimiento a la ESP32 |
| `esp32_sensor_bridge_node` | Lee la distancia desde la ESP32 |
| `obstacle_detector_node` | Publica si hay obstáculo o no |
| `teleop_keyboard_node` | Permite controlar el carro con teclado |

---

## Tópicos usados

```text
/joy
/cmd_manual
/cmd_motor_safe
/distancia_ultrasonico
/obstaculo
```

Flujo de movimiento:

```text
Control Xbox → /joy → /cmd_manual → /cmd_motor_safe → ESP32 → motores
```

Flujo del sensor:

```text
ESP32 → /distancia_ultrasonico → /obstaculo → safety_controller_node
```

---

## Ejecutar con control Xbox

Abrir una terminal por nodo.

### Terminal 1: control Xbox

```bash
source /opt/ros/jazzy/setup.bash
ros2 run joy joy_node --ros-args -p autorepeat_rate:=50.0 -p deadzone:=0.05
```

### Terminal 2: gamepad

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi gamepad_teleop_node
```

### Terminal 3: seguridad

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi safety_controller_node
```

### Terminal 4: puente de motores

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi esp32_motor_bridge_node
```

### Terminal 5: puente del sensor

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi esp32_sensor_bridge_node
```

### Terminal 6: detector de obstáculos

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi obstacle_detector_node
```

---

## Control del carro

```text
Flecha arriba    → avanzar
Flecha abajo     → retroceder
Flecha izquierda → girar izquierda
Flecha derecha   → girar derecha
Soltar flecha    → detener
```

Si el sensor detecta un objeto a menos de 20 cm:

```text
El avance se bloquea.
El carro puede retroceder o girar para salir del obstáculo.
```

---

## Ejecutar con teclado

Para usar teclado en lugar del control Xbox, no ejecutar:

```text
joy_node
gamepad_teleop_node
```

Ejecutar:

```bash
cd ~/ras_ws
source install/setup.bash
ros2 run pkge_melchi teleop_keyboard_node
```

El resto de nodos se mantiene igual:

```bash
ros2 run pkge_melchi safety_controller_node
ros2 run pkge_melchi esp32_motor_bridge_node
ros2 run pkge_melchi esp32_sensor_bridge_node
ros2 run pkge_melchi obstacle_detector_node
```

No se recomienda ejecutar al mismo tiempo `gamepad_teleop_node` y `teleop_keyboard_node`, porque ambos publican en `/cmd_manual`.

---

## Comandos útiles

Ver tópicos activos:

```bash
ros2 topic list
```

Ver nodos activos:

```bash
ros2 node list
```

Ver comandos manuales:

```bash
ros2 topic echo /cmd_manual
```

Ver comandos seguros:

```bash
ros2 topic echo /cmd_motor_safe
```

Ver distancia del sensor:

```bash
ros2 topic echo /distancia_ultrasonico
```

Ver detección de obstáculo:

```bash
ros2 topic echo /obstaculo
```

Ver ejecutables del paquete:

```bash
ros2 pkg executables pkge_melchi
```

---

## Notas importantes

- El código de la ESP32 se sube usando PlatformIO.
- ROS2 corre en el computador.
- El computador debe estar conectado a la red WiFi creada por la ESP32.
- El nodo `esp32_motor_bridge_node` usa el puerto 80.
- El nodo `esp32_sensor_bridge_node` usa el puerto 81.
- El control Xbox funciona por medio de `joy_node`.
- Para evitar conflictos, usar solo un método de control a la vez: control Xbox o teclado.