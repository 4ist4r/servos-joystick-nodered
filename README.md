# Control de servos con joystick desde el móvil (Raspberry Pi + Node-RED + Arduino)

Control de servos conectados a un Arduino desde una interfaz web (sliders y joystick táctil) servida por **Node-RED** en una **Raspberry Pi**. Node-RED envía comandos de texto por USB-serie al Arduino, que mueve los servos de forma suave y con límites de seguridad.

```
Móvil / PC (navegador)
        │  http://IP_PI:1880/ui
        ▼
 Node-RED (Raspberry Pi) ──(opcional: MQTT / Mosquitto)──┐
        │  USB-serie 115200                              │
        ▼                                                ▼
     Arduino  ────────────►  Servos (alimentación externa 5-6 V)
```

## Contenido

| Ruta | Descripción |
|---|---|
| `arduino/servos_serie/servos_serie.ino` | Sketch: recibe `M <pin> <grados>`, mueve con rampa y límites |
| `nodered/flujo_servo_directo.json` | Flujo con sliders y botones (sin MQTT ni internet) |
| `nodered/flujo_joystick_mqtt.json` | Flujo con joystick táctil (nipplejs) vía MQTT |
| `python/mover_servo.py` | Prueba del servo sin Node-RED |

## Hardware

- Raspberry Pi (probado con Raspberry Pi OS, Node-RED 5.0.9)
- Arduino UNO/Nano (o clon con chip CH340)
- 2 servos (pan en pin **9**, tilt en pin **10**)
- Fuente externa de 5-6 V para los servos
- Fuente de calidad para la Pi (5 V / 3 A o más)

### Conexión

| Cable del servo | Conexión |
|---|---|
| Señal (naranja/amarillo) | Pin 9 (pan) / pin 10 (tilt) |
| + (rojo) | Fuente externa 5-6 V |
| − (marrón/negro) | GND de la fuente **y** GND del Arduino (GND común) |

> **Atención:** nunca conectes 3,3 V y 5 V a la vez ni alimentes los servos desde el 5 V del Arduino o de la Pi. Puede dañar la placa y provoca caídas de tensión (`Undervoltage detected` en `dmesg`).

## Instalación

### 1. Arduino

Abre `arduino/servos_serie/servos_serie.ino` en el Arduino IDE y súbelo (con un clon CH340 elige placa *Arduino Uno*). Ajusta `MINA`/`MAXA` a los límites mecánicos reales. Para comprobarlo, el monitor serie a 115200 debe responder `PROYECTO2` al enviar `?`.

### 2. Raspberry Pi

```bash
sudo apt install mosquitto mosquitto-clients     # solo si usas el flujo MQTT
sudo systemctl enable --now mosquitto
sudo usermod -a -G dialout $USER                 # permiso para el puerto serie (reinicia sesión)
bash <(curl -sL https://raw.githubusercontent.com/node-red/linux-installers/master/deb/update-nodejs-and-nodered)
```

En Node-RED: ☰ → *Administrar paleta* → instalar:

- `node-red-dashboard`
- `node-red-node-serialport`

### 3. Puerto serie

```bash
ls /dev/ttyUSB* /dev/ttyACM*
ls -l /dev/serial/by-id/      # ruta fija que no cambia entre reinicios
```

- Arduino original → `/dev/ttyACM0`
- Clon CH340 → `/dev/ttyUSB0` (o `ttyUSB1`)

Para saber cuál es, envía `?` a cada puerto: el Arduino responde `PROYECTO2`.

### 4. Importar el flujo

☰ → *Importar* → pega el contenido de `nodered/flujo_servo_directo.json` (o `flujo_joystick_mqtt.json`) → *Importar*. Edita el nodo serie con tu puerto y pulsa *Instanciar* (Deploy). El nodo **Arduino** debe mostrar *conectado*.

Interfaz web: `http://IP_DE_LA_PI:1880/ui`

## Protocolo serie

Líneas de texto terminadas en `\n`, a 115200 baudios:

| Comando | Efecto |
|---|---|
| `M <pin> <grados>` | Mueve el servo del pin indicado (0-180, limitado por el sketch) |
| `?` | El Arduino responde `PROYECTO2` |

El nodo serie de Node-RED añade el `\n` solo (*Add character to output = \n*), por eso los payloads de los flujos no lo incluyen.

## Prueba sin Node-RED

```bash
node-red-stop                     # solo un programa puede usar el puerto
sudo apt install python3-serial
python3 python/mover_servo.py     # barrido continuo
python3 python/mover_servo.py 120 # ir a 120°
node-red-start
```

## Seguridad

- Los límites de cada servo están **en el Arduino**: es la última barrera si falla lo de arriba.
- El joystick controla la **velocidad**, no la posición: al soltarlo, el servo se queda donde está.
- El flujo MQTT incluye *watchdog*: si no llegan datos del joystick en 600 ms, se detiene.

## Problemas frecuentes

| Síntoma | Causa y solución |
|---|---|
| `npm error EAI_AGAIN` al instalar paletas | La Pi no tiene internet/DNS. Revisa la red (por ejemplo dos IPs en `eth0` con una sin salida) |
| `serial port /dev/ttyACM0: No such file` | El puerto es otro (clones CH340 → `ttyUSB*`). Mira `ls /dev/tty*` y `dmesg \| tail` |
| `Permission denied` en el puerto | Añade tu usuario a `dialout` y vuelve a iniciar sesión |
| `Input/output error`, el USB se cae | Subtensión de la Pi: mejor fuente, servos con alimentación aparte |
| `stty: Inappropriate ioctl for device` | El dispositivo USB se reinició; reconecta y revisa `ls /dev/ttyUSB*` |
| Los comandos se pierden al abrir el puerto | El Arduino se reinicia al abrir el puerto: espera ~2-3 s |
| El servo no se mueve con Node-RED pero sí con Python | Falta el `\n` final del comando: activa *Add character = \n* en la configuración del puerto |
| El servo no se mueve nada | Señal en pin 9, fuente externa 5-6 V y GND común (un fallo típico es conectar 3,3 V y 5 V a la vez) |
| El joystick no aparece | `nipplejs` se descarga de un CDN: necesita internet en el navegador. Alternativa: usa el flujo de sliders o aloja `nipplejs.min.js` en local (`httpStatic` en `settings.js`) |
| Dos programas pelean por el puerto | Cierra Python / monitor serie y desactiva los flujos que no uses |

## Estado del proyecto

- Arduino + cableado + comunicación serie: verificado con `mover_servo.py`.
- Flujo de sliders/botones y flujo de joystick MQTT: incluidos; la versión con `\n` automático en el nodo serie está pendiente de confirmar en el montaje real.

## Ideas futuras

- Joystick servido en local (sin CDN)
- Más servos y un segundo joystick
- Botón de parada de emergencia en el dashboard
- Ruta serie fija con `/dev/serial/by-id/`

## Licencia

Elige una licencia (por ejemplo MIT) y añade un archivo `LICENSE` antes de publicar.
