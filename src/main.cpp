#include <Wire.h>

// Azure libraries
#include <HTTPClient.h>
#include <ArduinoJson.h>

// MAX30102 Heart Rate
#include <DFRobot_MAX30102.h>

// ENS160 Air Quality
#include <DFRobot_ENS160.h>

// MPU6050 IMU
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// Buzzer info
#define BUZZER_PIN 2
#define BUZZER_CHANNEL 0
bool buzzer_on { false };

// Global constants
#define MPU_TRIGGER 11
#define HEARTRATE_TRIGGER 120
#define AIRQUALITY_AQI_TRIGGER 4
#define AIRQUALITY_TVOC_TRIGGER 660
#define AIRQUALITY_ECO2_TRIGGER 1000

// Global variables
double meanHeartRate = 0;
uint8_t AQI = 0;
int32_t summed_gyro_motion { 0 }, summed_accel_motion { 0 }; 

// Sensor Object Declarations
DFRobot_MAX30102 heartRateSensor;
DFRobot_ENS160_I2C airQualitySensor {&Wire, 0x53};
Adafruit_MPU6050 IMUSensor;


// Function Declarations
void getHeartRateData(DFRobot_MAX30102& hrSensor);
void getAirQualityData(DFRobot_ENS160_I2C& aqSensor);
void getMotionData(Adafruit_MPU6050& mpu);
void writeBuzzer(bool toneBuzzer);
void writeAzure(bool buzzerOn, double mean_heart_rate, uint8_t AQI, int32_t gyro_motion, int32_t accel_motion);

#define WIFI_SSID "xxx" 
#define WIFI_PASSWORD "xxx" 

// Azure Config
#define SAS_TOKEN "SharedAccessSignature sr=Final-CS147-Hub.azure-devices.net%2Fdevices%2F147esp32&sig=YOUR_SIGNATURE&se=1761817536"
const char* root_ca = "-----BEGIN CERTIFICATE-----\n" \
"MIIEtjCCA56gAwIBAgIQCv1eRG9c89YADp5Gwibf9jANBgkqhkiG9w0BAQsFADBh\n" \
"MQswCQYDVQQGEwJVUzEVMBMGA1UEChMMRGlnaUNlcnQgSW5jMRkwFwYDVQQLExB3\n" \
"d3cuZGlnaWNlcnQuY29tMSAwHgYDVQQDExdEaWdpQ2VydCBHbG9iYWwgUm9vdCBH\n" \
"MjAeFw0yMjA0MjgwMDAwMDBaFw0zMjA0MjcyMzU5NTlaMEcxCzAJBgNVBAYTAlVT\n" \
"MR4wHAYDVQQKExVNaWNyb3NvZnQgQ29ycG9yYXRpb24xGDAWBgNVBAMTD01TRlQg\n" \
"UlMyNTYgQ0EtMTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCCAQoCggEBAMiJV34o\n" \
"eVNHI0mZGh1Rj9mdde3zSY7IhQNqAmRaTzOeRye8QsfhYFXSiMW25JddlcqaqGJ9\n" \
"GEMcJPWBIBIEdNVYl1bB5KQOl+3m68p59Pu7npC74lJRY8F+p8PLKZAJjSkDD9Ex\n" \
"mjHBlPcRrasgflPom3D0XB++nB1y+WLn+cB7DWLoj6qZSUDyWwnEDkkjfKee6ybx\n" \
"SAXq7oORPe9o2BKfgi7dTKlOd7eKhotw96yIgMx7yigE3Q3ARS8m+BOFZ/mx150g\n" \
"dKFfMcDNvSkCpxjVWnk//icrrmmEsn2xJbEuDCvtoSNvGIuCXxqhTM352HGfO2JK\n" \
"AF/Kjf5OrPn2QpECAwEAAaOCAYIwggF+MBIGA1UdEwEB/wQIMAYBAf8CAQAwHQYD\n" \
"VR0OBBYEFAyBfpQ5X8d3on8XFnk46DWWjn+UMB8GA1UdIwQYMBaAFE4iVCAYlebj\n" \
"buYP+vq5Eu0GF485MA4GA1UdDwEB/wQEAwIBhjAdBgNVHSUEFjAUBggrBgEFBQcD\n" \
"AQYIKwYBBQUHAwIwdgYIKwYBBQUHAQEEajBoMCQGCCsGAQUFBzABhhhodHRwOi8v\n" \
"b2NzcC5kaWdpY2VydC5jb20wQAYIKwYBBQUHMAKGNGh0dHA6Ly9jYWNlcnRzLmRp\n" \
"Z2ljZXJ0LmNvbS9EaWdpQ2VydEdsb2JhbFJvb3RHMi5jcnQwQgYDVR0fBDswOTA3\n" \
"oDWgM4YxaHR0cDovL2NybDMuZGlnaWNlcnQuY29tL0RpZ2lDZXJ0R2xvYmFsUm9v\n" \
"dEcyLmNybDA9BgNVHSAENjA0MAsGCWCGSAGG/WwCATAHBgVngQwBATAIBgZngQwB\n" \
"AgEwCAYGZ4EMAQICMAgGBmeBDAECAzANBgkqhkiG9w0BAQsFAAOCAQEAdYWmf+AB\n" \
"klEQShTbhGPQmH1c9BfnEgUFMJsNpzo9dvRj1Uek+L9WfI3kBQn97oUtf25BQsfc\n" \
"kIIvTlE3WhA2Cg2yWLTVjH0Ny03dGsqoFYIypnuAwhOWUPHAu++vaUMcPUTUpQCb\n" \
"eC1h4YW4CCSTYN37D2Q555wxnni0elPj9O0pymWS8gZnsfoKjvoYi/qDPZw1/TSR\n" \
"penOgI6XjmlmPLBrk4LIw7P7PPg4uXUpCzzeybvARG/NIIkFv1eRYIbDF+bIkZbJ\n" \
"QFdB9BjjlA4ukAg2YkOyCiB8eXTBi2APaceh3+uBLIgLk8ysy52g2U3gP7Q26Jlg\n" \
"q/xKzj3O9hFh/g==\n" \
"-----END CERTIFICATE-----\n";

String iothubName = "Final-CS147-Hub"; // Your hub name (replace if needed)
String consumerGroupName = "CS-147-Submission";
String connectionString = "HostName=Final-CS147-Hub.azure-devices.net;SharedAccessKeyName=service;SharedAccessKey=YOUR_KEY";
String deviceName = "147esp32"; // Your device name (replace if needed)
String url = "https://" + iothubName + ".azure-devices.net/devices/" +
deviceName + "/messages/events?api-version=2021-04-12";

void setup() {
  // Serial start
  Serial.begin(9600);

  // Buzzer setup
  pinMode(BUZZER_PIN, OUTPUT);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);


  // I2C setup
  Wire.begin(21, 22); // SDA=21, SCL=22

  // Heart Rate
  while (!heartRateSensor.begin()) {
    Serial.println("Failed to find Heart Rate Sensor");
    delay(1000);
  }
  Serial.println("Heart Sensor!");
  heartRateSensor.sensorConfiguration(/*ledBrightness=*/0x1F, /*sampleAverage=*/SAMPLEAVG_4, \
                                  /*ledMode=*/MODE_MULTILED, /*sampleRate=*/SAMPLERATE_400, \
                                  /*pulseWidth=*/PULSEWIDTH_411, /*adcRange=*/ADCRANGE_4096);

  
  // Air Quality
  while( NO_ERR != airQualitySensor.begin() ){
    Serial.println("Failed to find Air Quality Sensor");
    delay(1000);
  }
  Serial.println("Air Quality Sensor!");

  // IMU
  if (!IMUSensor.begin()) {
    Serial.println("Failed to find IMU");
    while (1) {
      delay(10);
    }
  }
  IMUSensor.setHighPassFilter(MPU6050_HIGHPASS_0_63_HZ);
  IMUSensor.setMotionDetectionThreshold(1);
  IMUSensor.setMotionDetectionDuration(20);
  IMUSensor.setInterruptPinLatch(true);	// Keep it latched.  Will turn off when reinitialized.
  IMUSensor.setInterruptPinPolarity(true);
  IMUSensor.setMotionInterrupt(true);

  Serial.println("IMU!");

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    Serial.print(WiFi.status());
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address:");
  Serial.println(WiFi.localIP());
  Serial.println("MAC address:");
  Serial.println(WiFi.macAddress());
}

void loop()
{
  
  getHeartRateData(heartRateSensor);
  getAirQualityData(airQualitySensor);
  getMotionData(IMUSensor);

  writeBuzzer(buzzer_on);

  if ( buzzer_on )
    Serial.print("BUZZER ON\n");

  // What's the goal with azure?
  // 0th: Timestamped! And create visualizations and stuff, based on time of day?
  // Firstly, track the buzzer_on status, which indicates the number of interrupts, and use this to get info about time of day,
  // and the interrupts at specific times. That's enough for now!

  // Secondly track heart rate, air quality, which are supplementary but could be useful to know.
  // Not tracking the IMU data as that's not really useful to know? The numbers are too arbitrary for people to care imo.


  writeAzure(buzzer_on, meanHeartRate, AQI, summed_accel_motion, summed_gyro_motion);

  buzzer_on = false;
  delay(500);
}

void getHeartRateData(DFRobot_MAX30102& hrSensor) {
    static int32_t SPO2 = 0;
    static int8_t SPO2Valid = 0;
    static int32_t heartRate = 0;
    static int8_t heartRateValid = 0;

    static uint32_t detections_count = 0;

    static uint16_t previous_time = millis();

    hrSensor.heartrateAndOxygenSaturation(&SPO2, &SPO2Valid, &heartRate, &heartRateValid);

    if ( heartRateValid && heartRate < 150 ) { 
        // Using heartRate < 150 helps get rid of noisy readings
        // It wouldn't see heart rates that high outside of exercise; but the point isn't to wear while exercising
        ++detections_count;
        meanHeartRate = (meanHeartRate * (detections_count - 1) + heartRate) / detections_count;
        Serial.print("Avg heart rate: "); Serial.println(meanHeartRate);
    }

    if (millis() - previous_time > 1000) {
        previous_time = millis();
        if (meanHeartRate > HEARTRATE_TRIGGER && millis() > 20000) 
            buzzer_on = true; // Only start beeping after 20 seconds; first 20 calibrate
    }
}


void getAirQualityData(DFRobot_ENS160_I2C& aqSensor) {
  uint8_t Status = aqSensor.getENS160Status();
  if ( Status ) {

    AQI = aqSensor.getAQI();
    static uint16_t TVOC; TVOC = aqSensor.getTVOC();
    static uint16_t ECO2; ECO2 = aqSensor.getECO2();

    if ( AQI >= AIRQUALITY_AQI_TRIGGER || TVOC > AIRQUALITY_TVOC_TRIGGER || ECO2 > AIRQUALITY_ECO2_TRIGGER) { 
      // AQI >= 4 is poor; TVOC > 660 is high from the chart; ECO2 > 1000 is poor
      buzzer_on = true;
    }

    Serial.print("AQI: "); Serial.println(AQI);
    Serial.print("TVOC: "); Serial.println(TVOC);
    Serial.print("ECO2: "); Serial.println(ECO2);
  }
  /**
   * AQI
   * Return value: 1-Excellent, 2-Good, 3-Moderate, 4-Poor, 5-Unhealthy
   */
  /**
   * TVOC
   * Return value range: 0–65000, unit: ppb
   */

  /**
   * Get CO2 equivalent concentration calculated according to the detected data of VOCs and hydrogen (eCO2 – Equivalent CO2)
   * Return value range: 400–65000, unit: ppm
   * Five levels: Excellent(400 - 600), Good(600 - 800), Moderate(800 - 1000), 
   *               Poor(1000 - 1500), Unhealthy(> 1500)
   */
}

void getMotionData(Adafruit_MPU6050& mpu) {
  if(mpu.getMotionInterruptStatus()) {
    /* Get new sensor events with the readings */
    sensors_event_t a, g, temp;

    mpu.getEvent(&a, &g, &temp);
    
    summed_accel_motion = abs(a.acceleration.x) + abs(a.acceleration.y) + abs(a.acceleration.z);
    summed_gyro_motion = abs(g.gyro.x) + abs(g.gyro.y) + abs(g.gyro.z);

    Serial.print("SUMMED ACCEL: "); Serial.print(summed_accel_motion);
    Serial.print("SUMMED GYRO: "); Serial.print(summed_gyro_motion);
    if ( summed_gyro_motion > MPU_TRIGGER || summed_accel_motion > MPU_TRIGGER ) { // Simple filtering; might need more testing
      buzzer_on = true;
      /* Print out the values */
      Serial.print("AccelX:");
      Serial.print(a.acceleration.x);
      Serial.print(",");
      Serial.print("AccelY:");
      Serial.print(a.acceleration.y);
      Serial.print(",");
      Serial.print("AccelZ:");
      Serial.print(a.acceleration.z);
      Serial.print(", ");
      Serial.print("GyroX:");
      Serial.print(g.gyro.x);
      Serial.print(",");
      Serial.print("GyroY:");
      Serial.print(g.gyro.y);
      Serial.print(",");
      Serial.print("GyroZ:");
      Serial.print(g.gyro.z);
      Serial.println("");
    }
  }
}

void writeBuzzer(bool toneBuzzer) {
  if ( toneBuzzer ) {
    tone(BUZZER_PIN, 1000, 250);
  }
}

void writeAzure(bool buzzerOn, double mean_heart_rate, uint8_t AQI, int32_t gyro_motion, int32_t accel_motion) {

  ArduinoJson::JsonDocument doc;
  doc["buzzer_triggered"] = static_cast<int>(buzzer_on);
  doc["heart_rate"] = mean_heart_rate;
  // doc["gyro_motion"] = gyro_motion;
  // doc["accel_motion"] = accel_motion;
  doc["AQI"] = AQI;
  // Only tracking AQI out of the three air quality measures, as it's the most pertinent. The other two are more supplementary

  // Required info to send

  char buffer[256];
  serializeJson(doc, buffer, sizeof(buffer));


  WiFiClientSecure client;
  client.setCACert(root_ca); // Set root CA certificate
  HTTPClient http;
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", SAS_TOKEN);
  int httpCode = http.POST(buffer);

  if (httpCode == 204) {
    // IoT Hub returns 204 No Content for successful telemetry
    Serial.println("Telemetry sent: " + String(buffer));
  } else {
    Serial.println("Failed to send telemetry. HTTP code: " + String(httpCode));
  }
  http.end();
}
