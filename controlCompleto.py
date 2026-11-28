
import cv2
import socket
import struct
import threading
import ctypes
import time
import urllib.request
import numpy as np

# ==========================================
# CONFIGURACION
# ==========================================

CAMERA_URL = "http://192.168.137.239/240x240.mjpeg"


# IP del ESP32 que controla motores y servo
ESP32_IP = "192.168.137.114"
UDP_PORT = 4210

WINDOW_NAME = "ESP32-CAM FPV"
WINDOW_WIDTH = 400
WINDOW_HEIGHT = 400

SPEED_NORMAL = 200
SPEED_BOOST = 255

SEND_INTERVAL = 0.020  # 50 Hz

# Bits de flags compatibles con el ESP32
FLAG_BOOST = 0x01
FLAG_REVERSE = 0x02

# Angulos de direccion
STEERING_CENTER = 85
STEERING_LEFT = STEERING_CENTER-30
STEERING_RIGHT = STEERING_CENTER+30

# ==========================================
# TECLADO WINDOWS
# ==========================================

user32 = ctypes.windll.user32

VK_W = 0x57
VK_A = 0x41
VK_S = 0x53
VK_D = 0x44
VK_SPACE = 0x20
VK_Q = 0x51


def key_pressed(vk):
    return bool(user32.GetAsyncKeyState(vk) & 0x8000)


# ==========================================
# COMUNICACION UDP
# ==========================================

udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sequence = 0


def send_command(speed, steering, boost=False, reverse=False):
    global sequence

    flags = 0

    if boost:
        flags |= FLAG_BOOST

    if reverse:
        flags |= FLAG_REVERSE

    packet = struct.pack(
        "BBBB",
        max(0, min(255, int(speed))),
        max(0, min(180, int(steering))),
        flags,
        sequence
    )

    udp.sendto(packet, (ESP32_IP, UDP_PORT))
    sequence = (sequence + 1) & 0xFF


# ==========================================
# VIDEO ESP32-CAM
# ==========================================

# ==========================================
# VIDEO ESP32-CAM - LECTOR HTTP MJPEG
# ==========================================

lock = threading.Lock()
latest_frame = None
running = True


def read_stream():
    global latest_frame, running

    while running:
        try:
            print("Conectando al flujo de la ESP32-CAM...")

            request = urllib.request.Request(
                CAMERA_URL,
                headers={"User-Agent": "Mozilla/5.0"}
            )

            with urllib.request.urlopen(request, timeout=10) as response:
                print("HTTP:", response.status)
                print("Content-Type:",
                      response.headers.get("Content-Type"))
                print("Flujo de video conectado.")

                buffer = bytearray()

                while running:
                    chunk = response.read1(4096)

                    if not chunk:
                        break

                    buffer.extend(chunk)

                    # Buscar inicio y final de cada imagen JPEG
                    while True:
                        start = buffer.find(b"\xff\xd8")

                        if start < 0:
                            # Conservar un byte por si el marcador
                            # JPEG está dividido entre dos bloques.
                            if len(buffer) > 1:
                                del buffer[:-1]
                            break

                        end = buffer.find(b"\xff\xd9", start + 2)

                        if end < 0:
                            # Esperar a recibir el resto de la imagen.
                            if start > 0:
                                del buffer[:start]
                            break

                        jpg = bytes(buffer[start:end + 2])
                        del buffer[:end + 2]

                        frame = cv2.imdecode(
                            np.frombuffer(jpg, dtype=np.uint8),
                            cv2.IMREAD_COLOR
                        )

                        if frame is not None:
                            # Voltear horizontalmente, como en tu código
                            frame = cv2.flip(frame, 1)
                            frame = cv2.rotate(frame, 1)

                            with lock:
                                latest_frame = frame

        except Exception as error:
            if running:
                print("Error de video:", error)
                time.sleep(1)

    print("Lector de video detenido.")


reader = threading.Thread(target=read_stream, daemon=True)
reader.start()


# ==========================================
# VENTANA FPV
# ==========================================

cv2.namedWindow(WINDOW_NAME, cv2.WINDOW_NORMAL)
cv2.resizeWindow(WINDOW_NAME, WINDOW_WIDTH, WINDOW_HEIGHT)

print("===================================")
print("          CONTROL FPV")
print("===================================")
print("W       : Avanzar")
print("S       : Retroceder")
print("A       : Girar izquierda")
print("D       : Girar derecha")
print("ESPACIO : Boost")
print("Soltar W/S: Detener motor")
print("Q / ESC : Salir")
print("UDP     :", ESP32_IP, UDP_PORT)
print("===================================")

previous_state = None
last_tx = 0.0

try:
    while True:

        # Mostrar ultimo fotograma disponible
        with lock:
            frame = latest_frame

        if frame is not None:
            cv2.imshow(WINDOW_NAME, frame)

        # Consultar las teclas
        w = key_pressed(VK_W)
        a = key_pressed(VK_A)
        s = key_pressed(VK_S)
        d = key_pressed(VK_D)
        space = key_pressed(VK_SPACE)
        q = key_pressed(VK_Q)

        if q:
            break

        # ----------------------------------
        # LOGICA DE CONDUCCION
        # ----------------------------------

        # Si W y S se pulsan simultaneamente,
        # se detiene el vehiculo por seguridad.
        if w and s:
            speed = 0
            steering = STEERING_CENTER
            boost_active = False
            reverse_active = False
            direction = "PARADO - W Y S SIMULTANEAS"

        elif w or s:

            speed = SPEED_BOOST if space else SPEED_NORMAL
            boost_active = space
            reverse_active = s

            if reverse_active:
                direction_text = "REVERSA"
            else:
                direction_text = "ADELANTE"

            if a and not d:
                steering = STEERING_LEFT
                direction = f"{direction_text} - IZQUIERDA"

            elif d and not a:
                steering = STEERING_RIGHT
                direction = f"{direction_text} - DERECHA"

            else:
                steering = STEERING_CENTER
                direction = direction_text

        else:
            speed = 0
            steering = STEERING_CENTER
            boost_active = False
            reverse_active = False
            direction = "PARADO"

        # ----------------------------------
        # ENVIO PERIODICO UDP
        # ----------------------------------

        now = time.monotonic()

        if now - last_tx >= SEND_INTERVAL:
            try:
                send_command(
                    speed,
                    steering,
                    boost_active,
                    reverse_active
                )
            except OSError as error:
                print("Error UDP:", error)

            last_tx = now

        # ----------------------------------
        # MOSTRAR CAMBIOS DE ESTADO
        # ----------------------------------

        state = (
            direction,
            speed,
            steering,
            boost_active,
            reverse_active
        )

        if state != previous_state:
            print(
                f"{direction} | PWM: {speed} | "
                f"Direccion: {steering} grados | "
                f"Boost: {boost_active} | "
                f"Reversa: {reverse_active}"
            )
            previous_state = state

        # ESC cierra la ventana
        if cv2.waitKey(1) & 0xFF == 27:
            break

finally:
    # Enviar varias ordenes de parada antes de salir
    for _ in range(5):
        try:
            send_command(0, STEERING_CENTER, False, False)
            time.sleep(0.01)
        except OSError:
            pass

    running = False
    cap.release()
   