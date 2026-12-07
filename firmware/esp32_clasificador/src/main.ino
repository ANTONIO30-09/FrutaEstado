#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP32Servo.h>
#include "secrets.h"

// PINES EXACTOS DE TU TABLA
const int LED_VERDE    = 18;
const int LED_AMARILLO = 19;
const int LED_ROJO     = 21;
const int BUZZER_PIN   = 22;
const int SERVO_PIN    = 23;
const int RELE_PIN     = 27;
const int LCD_SDA      = 25;
const int LCD_SCL      = 26;

LiquidCrystal_I2C lcd(0x27, 16, 2);
Servo desviador;
WebServer server(80);

void escribirLinea(int fila, const char* texto) {
  lcd.setCursor(0, fila);
  int i = 0;
  while (texto[i] != '\0' && i < 16) { lcd.print(texto[i]); i++; }
  while (i < 16) { lcd.print(' '); i++; }
}

void manejarEstado() {
  // Esto es lo más importante: imprimir en el monitor si llegó el mensaje
  Serial.println("¡¡ORDEN RECIBIDA DE PYTHON!!");
  
  if (server.hasArg("valor")) {
    String estado = server.arg("valor");
    Serial.print("Estado: "); Serial.println(estado);
    
    digitalWrite(LED_VERDE, LOW);
    digitalWrite(LED_AMARILLO, LOW);
    digitalWrite(LED_ROJO, LOW);
    
    if (estado == "S") { 
      digitalWrite(LED_VERDE, HIGH); 
      desviador.write(90); 
      escribirLinea(0, "IA Detecto:");
      escribirLinea(1, "MADURA");
    } else if (estado == "A") { 
      digitalWrite(LED_AMARILLO, HIGH); 
      desviador.write(30);
      escribirLinea(0, "IA Detecto:");
      escribirLinea(1, "INMADURA");
    } else if (estado == "R") { 
      digitalWrite(LED_ROJO, HIGH); 
      desviador.write(150); 
      escribirLinea(0, "IA Detecto:");
      escribirLinea(1, "PASADA");
      tone(BUZZER_PIN, 2000); delay(300); noTone(BUZZER_PIN);
    }
    
    server.send(200, "text/plain", "OK");
  } else { 
    server.send(400, "text/plain", "Falta parametro"); 
  }
}

void setup() {
  Serial.begin(115200);
  
  // Relé siempre encendido para que la cinta gire (si está conectada)
  pinMode(RELE_PIN, OUTPUT); digitalWrite(RELE_PIN, HIGH); 
  
  pinMode(LED_VERDE, OUTPUT); pinMode(LED_AMARILLO, OUTPUT); pinMode(LED_ROJO, OUTPUT); pinMode(BUZZER_PIN, OUTPUT);
  
  Wire.begin(LCD_SDA, LCD_SCL); lcd.init(); lcd.backlight();
  escribirLinea(0, "MODO DEMO");
  escribirLinea(1, "Conectando...");
  
  desviador.setPeriodHertz(50); desviador.attach(SERVO_PIN, 1000, 2000); desviador.write(90);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  
  Serial.print("\nIP del ESP32: "); Serial.println(WiFi.localIP());
  escribirLinea(0, "WiFi OK"); escribirLinea(1, WiFi.localIP().toString().c_str());
  
  // Configurar la ruta que Python va a llamar
  server.on("/estado", HTTP_GET, manejarEstado); 
  server.begin();
}

void loop() {
  server.handleClient();
}
