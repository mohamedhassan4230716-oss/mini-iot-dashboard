#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

// إعدادات الشاشة OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// إعدادات حساس DHT22 والمقاومة والـ LED
#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

#define POT_PIN 34
#define LED_PIN 25

// إعدادات الـ PWM الحديثة للـ ESP32 v3.0+
#define PWM_FREQ 5000
#define PWM_RES 8

// إعدادات شبكة الـ WiFi
const char* ssid = "Wokwi-GUEST";
const char* password = "";

WebServer server(80);

// متغيرات النظام
float temperature = 0.0;
float humidity = 0.0;
int potValue = 0;
int potPercentage = 0;
int ledBrightness = 128; // 50% كقيمة افتراضية

// بناء صفحة الـ HTML Dashboard
String getHTMLPage() {
  String html = "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1.0'>";
  html += "<meta http-equiv='refresh' content='2'>"; 
  html += "<title>Mini IoT Dashboard</title>";
  html += "<style>body{font-family:Arial,sans-serif; text-align:center; background:#f4f4f4; margin:0; padding:20px;}";
  html += ".card{background:white; padding:20px; margin:15px auto; max-width:400px; border-radius:10px; box-shadow:0 4px 8px rgba(0,0,0,0.1);}";
  html += "h1{color:#333;} .val{font-size:24px; font-weight:bold; color:#007bff;}";
  html += ".slider{width:100%; max-width:300px;}</style></head><body>";
  
  html += "<h1>Mini IoT Dashboard</h1>";
  html += "<div class='card'><h3>Temperature</h3><p class='val'>" + String(temperature, 1) + " &deg;C</p></div>";
  html += "<div class='card'><h3>Humidity</h3><p class='val'>" + String(humidity, 0) + " %</p></div>";
  html += "<div class='card'><h3>Potentiometer</h3><p class='val'>" + String(potPercentage) + " %</p></div>";
  
  html += "<div class='card'><h3>LED Brightness Control</h3>";
  html += "<input type='range' min='0' max='255' value='" + String(ledBrightness) + "' class='slider' id='ledSlider' onchange='updateLED(this.value)'>";
  html += "<p><span id='ledVal'>" + String(map(ledBrightness, 0, 255, 0, 100)) + "</span> %</p></div>";
  
  html += "<script>function updateLED(val) {";
  html += "var xhr = new XMLHttpRequest();";
  html += "xhr.open('GET', '/setSlider?value=' + val, true);";
  html += "xhr.send();";
  html += "document.getElementById('ledVal').innerHTML = Math.round((val/255)*100);}</script>";
  
  html += "</body></html>";
  return html;
}

void handleRoot() {
  server.send(200, "text/html", getHTMLPage());
}

void handleSlider() {
  if (server.hasArg("value")) {
    String valStr = server.arg("value");
    ledBrightness = valStr.toInt();
    ledcWrite(0, ledBrightness); // التعديل: نكتب للقناة 0
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  
  // تهيئة الـ PWM بالطريقة المتوافقة مع إصدار PlatformIO الحالي عندك
  ledcSetup(0, 5000, 8);         // تحديد القناة 0، والتردد 5000 هرتز، وبدقة 8 بت
  ledcAttachPin(LED_PIN, 0);     // ربط بنة الليد بالقناة رقم 0
  ledcWrite(0, ledBrightness);   // كتابة قيمة الإضاءة على القناة 0
  // تهيئة شاشة OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // الاتصال بالـ WiFi
  Serial.print("Connecting to WiFi");
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("Connecting to WiFi...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  display.clearDisplay();
  display.setCursor(0,10);
  display.println("WiFi Connected!");
  display.println("\nOpen IP in Browser:");
  display.println(WiFi.localIP().toString());
  display.display();
  delay(3000);

  server.on("/", handleRoot);
  server.on("/setSlider", handleSlider);
  server.begin();
}

void loop() {
  server.handleClient();

  static unsigned long lastMeasure = 0;
  if (millis() - lastMeasure > 1000) {
    lastMeasure = millis();
    
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
    
    potValue = analogRead(POT_PIN);
    potPercentage = map(potValue, 0, 4095, 0, 100);

    // عرض البيانات على شاشة OLED
    display.clearDisplay();
    display.setTextSize(1);
    
    display.setCursor(0, 0);
    display.print("Temp: "); display.print(temperature, 1); display.write(167); display.print("C");
    
    display.setCursor(0, 16);
    display.print("Hum:  "); display.print(humidity, 0); display.print(" %");
    
    display.setCursor(0, 32);
    display.print("Pot:  "); display.print(potPercentage); display.print(" %");
    
    display.setCursor(0, 48);
    display.print("LED:  "); display.print(map(ledBrightness, 0, 255, 0, 100)); display.print(" %");
    
    display.display();
  }
}