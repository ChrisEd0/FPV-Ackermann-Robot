
#include <WiFi.h>
#include <WiFiUdp.h>
#include <ESP32Servo.h>

// ==================================================
// 1. CONFIGURACION WIFI
// ==================================================
const char* WIFI_SSID = "redTest";
const char* WIFI_PASS = "qwerty12345";

// ==================================================
// 2. CONFIGURACION UDP
// ==================================================
WiFiUDP udp;
const uint16_t UDP_PORT = 4210;

uint8_t packet[4];

// Monitor UDP
uint32_t packetsReceived = 0;
uint32_t packetsDiscarded = 0;

// ==================================================
// 3. PINES DRV8833
// ==================================================
const int MOTOR_IN1 = 26;
const int MOTOR_IN2 = 25;
const int MOTOR_IN3 = 27;
const int MOTOR_IN4 = 14;

const uint32_t PWM_FREQ = 20000;
const uint8_t PWM_RESOLUTION = 8;

// ==================================================
// 4. SERVO DE DIRECCION
// ==================================================
const uint8_t SERVO_PIN = 33;

const int SERVO_MIN = 45;
const int SERVO_MAX = 135;
const int SERVO_CENTER = 90;

Servo steeringServo;

// ==================================================
// 5. ESTADO DE LOS COMANDOS
// ==================================================
uint8_t speedCmd = 0;
uint8_t steeringCmd = SERVO_CENTER;
uint8_t flagsCmd = 0;
uint8_t sequenceCmd = 0;

uint32_t lastPacketMs = 0;
const uint32_t FAILSAFE_MS = 250;

bool failsafeActive = true;

const uint8_t FLAG_BOOST   = 0x01;
const uint8_t FLAG_REVERSE = 0x02;

// ==================================================
// 6. CONTROL DE MOTORES
// ==================================================
void stopMotors() {
  ledcWrite(MOTOR_IN1, 0);
  ledcWrite(MOTOR_IN2, 0);
  ledcWrite(MOTOR_IN3, 0);
  ledcWrite(MOTOR_IN4, 0);
}

void setMotorSpeed(uint8_t speed, bool reverse) {
  if (speed == 0) {
    stopMotors();
    return;
  }

  if (!reverse) {
    ledcWrite(MOTOR_IN1, speed);
    ledcWrite(MOTOR_IN2, 0);

    ledcWrite(MOTOR_IN3, speed);
    ledcWrite(MOTOR_IN4, 0);
  } else {
    ledcWrite(MOTOR_IN1, 0);
    ledcWrite(MOTOR_IN2, speed);

    ledcWrite(MOTOR_IN3, 0);
    ledcWrite(MOTOR_IN4, speed);
  }
}

// ==================================================
// 7. CONTROL DE DIRECCION
// ==================================================
void applySteering(uint8_t angle) {
  angle = constrain(angle, SERVO_MIN, SERVO_MAX);
  steeringServo.write(angle);
}

// ==================================================
// 8. APLICAR COMANDOS
// ==================================================
void applyCommand() {
  bool reverse = (flagsCmd & FLAG_REVERSE) != 0;

  setMotorSpeed(speedCmd, reverse);
  applySteering(steeringCmd);
}

// ==================================================
// 9. PARADA DE SEGURIDAD
// ==================================================
void stopVehicle() {
  speedCmd = 0;
  flagsCmd = 0;

  stopMotors();
  applySteering(SERVO_CENTER);
}

// ==================================================
// 10. MONITOR DE PAQUETES UDP
// ==================================================
void printPacket(IPAddress remoteIP,
                 uint16_t remotePort,
                 uint8_t speed,
                 uint8_t steering,
                 uint8_t flags,
                 uint8_t sequence) {

  bool boost = (flags & FLAG_BOOST) != 0;
  bool reverse = (flags & FLAG_REVERSE) != 0;

  Serial.printf(
    "[UDP RX] %u.%u.%u.%u:%u | "
    "Bytes: 4 | "
    "PWM: %u | "
    "Direccion: %u | "
    "Boost: %s | "
    "Reversa: %s | "
    "Seq: %u | "
    "Total: %lu\n",

    remoteIP[0],
    remoteIP[1],
    remoteIP[2],
    remoteIP[3],
    remotePort,

    speed,
    steering,

    boost ? "ON" : "OFF",
    reverse ? "ON" : "OFF",

    sequence,
    (unsigned long)packetsReceived
  );
}

// ==================================================
// 11. CONFIGURACION INICIAL
// ==================================================
void setup() {

  Serial.begin(115200);
  delay(500);

  Serial.println("\n==================================");
  Serial.println(" ESP32 - CONTROL FPV UDP");
  Serial.println("==================================");

  // Servo
  steeringServo.setPeriodHertz(50);
  steeringServo.attach(SERVO_PIN, 500, 2400);
  steeringServo.write(SERVO_CENTER);

  // Pines DRV8833
  pinMode(MOTOR_IN1, OUTPUT);
  pinMode(MOTOR_IN2, OUTPUT);
  pinMode(MOTOR_IN3, OUTPUT);
  pinMode(MOTOR_IN4, OUTPUT);

  digitalWrite(MOTOR_IN1, LOW);
  digitalWrite(MOTOR_IN2, LOW);
  digitalWrite(MOTOR_IN3, LOW);
  digitalWrite(MOTOR_IN4, LOW);

  // PWM
  bool pwm1 = ledcAttach(MOTOR_IN1, PWM_FREQ, PWM_RESOLUTION);
  bool pwm2 = ledcAttach(MOTOR_IN2, PWM_FREQ, PWM_RESOLUTION);
  bool pwm3 = ledcAttach(MOTOR_IN3, PWM_FREQ, PWM_RESOLUTION);
  bool pwm4 = ledcAttach(MOTOR_IN4, PWM_FREQ, PWM_RESOLUTION);

  if (!pwm1 || !pwm2 || !pwm3 || !pwm4) {
    Serial.println("[ERROR] Fallo al configurar PWM");

    stopMotors();

    while (true) {
      delay(100);
    }
  }

  stopVehicle();

  // WiFi
  Serial.print("[WIFI] Conectando");

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    stopMotors();
    Serial.print(".");
    delay(300);
  }

  Serial.println("\n[WIFI] Conectado");
  Serial.print("[WIFI] IP: ");
  Serial.println(WiFi.localIP());

  // UDP
  if (udp.begin(UDP_PORT)) {
    Serial.printf("[UDP] Escuchando en puerto %u\n", UDP_PORT);
  } else {
    Serial.println("[ERROR] No se pudo iniciar UDP");
  }

  Serial.println("[SISTEMA] Esperando comandos...");
  Serial.println("----------------------------------");

  lastPacketMs = millis();
}

// ==================================================
// 12. BUCLE PRINCIPAL
// ==================================================
void loop() {

  int packetSize = udp.parsePacket();

  if (packetSize > 0) {

    IPAddress remoteIP = udp.remoteIP();
    uint16_t remotePort = udp.remotePort();

    if (packetSize == 4) {

      int received = udp.read(packet, sizeof(packet));

      if (received == 4) {

        uint8_t newSpeed = packet[0];
        uint8_t newSteering = packet[1];
        uint8_t newFlags = packet[2];
        uint8_t newSequence = packet[3];

        if (newSteering >= SERVO_MIN &&
            newSteering <= SERVO_MAX) {

          speedCmd = newSpeed;
          steeringCmd = newSteering;
          flagsCmd = newFlags;
          sequenceCmd = newSequence;

          lastPacketMs = millis();
          failsafeActive = false;

          packetsReceived++;

          applyCommand();

          // Mostrar paquete recibido
          printPacket(
            remoteIP,
            remotePort,
            speedCmd,
            steeringCmd,
            flagsCmd,
            sequenceCmd
          );

        } else {

          packetsDiscarded++;

          Serial.printf(
            "[UDP ERROR] Angulo invalido: %u | Paquetes descartados: %lu\n",
            newSteering,
            (unsigned long)packetsDiscarded
          );

          stopVehicle();
        }

      } else {

        packetsDiscarded++;

        Serial.println("[UDP ERROR] Lectura incompleta");
      }

    } else {

      packetsDiscarded++;

      Serial.printf(
        "[UDP ERROR] Longitud incorrecta: %d bytes | Descartados: %lu\n",
        packetSize,
        (unsigned long)packetsDiscarded
      );

      while (udp.available()) {
        udp.read();
      }
    }
  }

  // Failsafe
  if (!failsafeActive &&
      (uint32_t)(millis() - lastPacketMs) > FAILSAFE_MS) {

    stopVehicle();
    failsafeActive = true;

    Serial.println("[FAILSAFE] Perdida de comunicacion UDP");
    Serial.println("[FAILSAFE] Motores detenidos y direccion centrada");
  }
}
