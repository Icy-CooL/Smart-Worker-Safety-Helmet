#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"
#include <ESP8266WiFi.h>
#define WIFI_SSID "realme GT 2 25f5"
#define WIFI_PASSWORD "26january"

#define API_KEY "AIzaSyCWNRYGvbWXZgfKN5LgXcF5VxXk3ZBm_MI" // Your Firebase Web API key
#define DATABASE_URL "https://esp32-data-50162-default-rtdb.firebaseio.com/" // Realtime DB URL

// Define Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

bool signupOK = false;

#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include "DHT.h"

#define DHTPIN D6
#define DHTTYPE DHT11
#define buzzer D5
#define led D4
#define gas_sensor D7
int thresh = 0;
DHT dht(DHTPIN, DHTTYPE);
Adafruit_MPU6050 mpu;
void setup(void) {
  Serial.begin(115200);
  while (!Serial)
    delay(10); // will pause Zero, Leonardo, etc until serial console opens

  Serial.println("Adafruit MPU6050 test!");

  // Try to initialize!
  if (!mpu.begin()) {
    Serial.println("Failed to find MPU6050 chip");
    while (1) {
      delay(10);
    }
  }
  Serial.println("MPU6050 Found!");

  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  Serial.print("Accelerometer range set to: ");
  switch (mpu.getAccelerometerRange()) {
  case MPU6050_RANGE_2_G:
    Serial.println("+-2G");
    break;
  case MPU6050_RANGE_4_G:
    Serial.println("+-4G");
    break;
  case MPU6050_RANGE_8_G:
    Serial.println("+-8G");
    break;
  case MPU6050_RANGE_16_G:
    Serial.println("+-16G");
    break;
  }
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  Serial.print("Gyro range set to: ");
  switch (mpu.getGyroRange()) {
  case MPU6050_RANGE_250_DEG:
    Serial.println("+- 250 deg/s");
    break;
  case MPU6050_RANGE_500_DEG:
    Serial.println("+- 500 deg/s");
    break;
  case MPU6050_RANGE_1000_DEG:
    Serial.println("+- 1000 deg/s");
    break;
  case MPU6050_RANGE_2000_DEG:
    Serial.println("+- 2000 deg/s");
    break;
  }

  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  Serial.print("Filter bandwidth set to: ");
  switch (mpu.getFilterBandwidth()) {
  case MPU6050_BAND_260_HZ:
    Serial.println("260 Hz");
    break;
  case MPU6050_BAND_184_HZ:
    Serial.println("184 Hz");
    break;
  case MPU6050_BAND_94_HZ:
    Serial.println("94 Hz");
    break;
  case MPU6050_BAND_44_HZ:
    Serial.println("44 Hz");
    break;
  case MPU6050_BAND_21_HZ:
    Serial.println("21 Hz");
    break;
  case MPU6050_BAND_10_HZ:
    Serial.println("10 Hz");
    break;
  case MPU6050_BAND_5_HZ:
    Serial.println("5 Hz");
    break;
  }
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println();
  Serial.println("Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // Firebase configuration
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;

  // Anonymous sign-in
  if (Firebase.signUp(&config, &auth, "", "")) {
    Serial.println("Firebase sign-up OK");
    signupOK = true;
  } else {
    Serial.printf("Firebase sign-up failed: %s\n", config.signer.signupError.message.c_str());
  }

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  
  Serial.println("");
  Serial.println("DHTxx test!");
  dht.begin();
  pinMode(buzzer, OUTPUT);
  pinMode(led, OUTPUT);
  pinMode(gas_sensor, INPUT);
  digitalWrite(buzzer, LOW);
  digitalWrite(led, LOW);
  delay(100);
}

void loop() {

  /* Get new sensor events with the readings */
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);  
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    Serial.println("Failed to read from DHT sensor!");
    return;
  }
  int gas = digitalRead(gas_sensor);
  if (t > 28){
    digitalWrite(led, HIGH);
    digitalWrite(buzzer, HIGH);
    sendAlert("Temperature_above_28°C!");
    delay(5000);
  }
  if (g.gyro.x > 6 || g.gyro.y > 6 || g.gyro.x < -6 || g.gyro.y < -6 ) {
  digitalWrite(led, HIGH);
  digitalWrite(buzzer, HIGH);
  sendAlert("Fall_detected!");
  thresh = 1;
  }
  if(gas == 1){
    digitalWrite(led, HIGH);
    digitalWrite(buzzer, HIGH);
    sendAlert("Gas_leak_detected!");
    thresh = 1;
  }
  else{
    if(thresh == 0){
      digitalWrite(led, LOW);
      digitalWrite(buzzer, LOW);
      sendAlert("All_Safe");
    }
    else{
      delay(5000);
      thresh = 0;
    }
  }
  delay(50);
}

void sendAlert(String message) {
  if (Firebase.ready()) {
    if (Firebase.RTDB.setString(&fbdo, "/alerts/last_alert", String(message.c_str()))) {
      Serial.println("Alert sent: " + message);
    } else {
      Serial.println("Firebase error: " + fbdo.errorReason());
    }
  }
}
  //Serial.print("Rotation X: ");
  //Serial.print(g.gyro.x);
  //Serial.print(", Y: ");
  //Serial.print(g.gyro.y);
  //Serial.print(", Z: ");
  //Serial.print(g.gyro.z);
  //Serial.println(" rad/s");

  //delay(50);
  //Serial.println("");
  //Serial.print("Temperature: ");
  //Serial.print(t);
  //Serial.println(" *C");
