/* 
Name: Joseph Oddi Obong
Student ID: B00165928
Email: B00165928@mytudublin.ie

Programme: TU807
Module: Project

Purpose:
Environment Controller Main File
*/

// Component libraries
#include <OneWire.h> 
#include <DallasTemperature.h>
#include "rgb_lcd.h"
#include <Wire.h>
#include <SoftwareSerial.h>
#include "DHT20.h"
#include <avr/wdt.h>

// Hardware configuration
#define DS18B20_PIN  7  // Soil temperature sensor
#define TEMP_POT_PIN  A0 // Temperature threshold control
#define LDR_PIN       A1 // Light sensor
#define ESP_RX        10 // ESP8266 RX
#define ESP_TX        11 // ESP8266 TX
#define FAN_PIN       8  // Fan output
#define LED_PIN       13 // Status indicator
#define WDT_TIMEOUT WDTO_8S  // 8 second hardware watchdog



// Network configuration
#define API_KEY "YRKC1LXYHD7IYSRI"
#define HOST "api.thingspeak.com"
#define PORT "80"
#define WIFI_SSID "Asus"
#define WIFI_PASSWORD "apple.moon"

// System state variables
int wifiConnection = 0;
int thingSpeakConnected = 0;
unsigned long lastConnectionAttempt = 0;
int watchdogCounter = 0;


// Hardware instances
OneWire oneWire(DS18B20_PIN);
DallasTemperature tempSensors(&oneWire);
SoftwareSerial esp8266(ESP_RX, ESP_TX);
rgb_lcd lcd;
DHT20 dht;

// Sensor readings storage
int soilTemp = 0;
int airTemp = 0;
int humidity = 0;
int savedSoilTemp = 0;
int savedAirTemp = 0;
int savedHumidity = 0;
int savedLux = 0;
int savedFanState = 0;
unsigned long lastOnlineUpdate = 0;
unsigned long lastDisplayUpdate = 0;

// Function declarations
void resetLCD();
void initMain();
void actuatorPinModes();
int readLux();
int readPot();
void readAllSensors();
void clearBuffer();
int setupWifi();
int setupThingSpeakConnection();
int checkFan();
void blinkLed();
void updateDisplay();
void updateThingSpeak();


// Watchdog interrupt service routine
ISR(WDT_vect) {
    // Increment counter when watchdog times out but before system reset
    watchdogCounter++;
    
    // If we've reached 5 cycles (approx 32 seconds), let the system reset
    // Otherwise, reset the watchdog to prevent reset
    if (watchdogCounter < 5) {
        wdt_reset();
    }
}


// Initialize hardware and connections
void setup()
{
    initMain();
    actuatorPinModes();
    initWatchdog();

    CONNECT:
    wifiConnection = setupWifi();
    resetWatchdog();

    if (wifiConnection != 1)
    {
        goto CONNECT;
    }
    
    thingSpeakConnected = setupThingSpeakConnection();
    resetWatchdog();
}

// Main program execution
void loop() 
{
    // Collect sensor data
    readAllSensors();
    savedSoilTemp = soilTemp;
    savedAirTemp = airTemp;
    savedHumidity = humidity;
    savedLux = readLux();
    savedFanState = checkFan();
    resetWatchdog();


    // Update display every 2 seconds
    unsigned long currentTime = millis();
    if (currentTime - lastDisplayUpdate >= 1000) 
    {
        updateDisplay();
        lastDisplayUpdate = currentTime;
    }

    // Send data to ThingSpeak every minute
    if (currentTime - lastOnlineUpdate >= 60000) 
    {
        updateThingSpeak();
        lastOnlineUpdate = currentTime;
        resetWatchdog();
    }

    // Blink status indicator
    blinkLed();
    delay(500);
    resetWatchdog();
}


// Initialize watchdog timer
void initWatchdog()
{
    Serial.println("Watchdog initialization started");
    
    // Clear any previous watchdog resets
    MCUSR = 0;
    
    // Critical timing sequence for watchdog setup
    cli();  // Disable interrupts
    wdt_reset();  // Reset watchdog timer
    
    // Enter configuration mode
    WDTCSR |= (1<<WDCE) | (1<<WDE);
    
    // Set for both interrupt and system reset modes
    // With WDP3 and WDP0 bits set for 8 seconds
    WDTCSR = (1<<WDIE) | (1<<WDE) | (1<<WDP3) | (1<<WDP0);
    
    // Reset counter
    watchdogCounter = 0;
    
    sei();  // Re-enable interrupts
    
    Serial.println("Watchdog timer enabled with 30-second hang protection");
}



// Reset watchdog timer
void resetWatchdog()
{
    // Reset both the timer and the counter
    cli();  // Disable interrupts briefly
    watchdogCounter = 0;  // Reset counter
    wdt_reset();          // Reset timer
    sei();  // Re-enable interrupts
}



// Reset LCD display
void resetLCD() 
{
  // Restart I²C bus
  Wire.end();
  delay(100);
  Wire.begin();
  delay(50);
  
  // Flush LCD buffer
  Wire.beginTransmission(0x62);
  Wire.write(0x00);
  Wire.write(0x00);
  Wire.endTransmission();
  delay(50);
  
  // Init LCD (16×2) and set backlight to blue
  lcd.begin(16, 2);
  delay(100);
  lcd.setRGB(0, 0, 255);
}


// Initialize communication and sensors
void initMain()
{
    Serial.begin(115200);
    esp8266.begin(115200);
    resetLCD();
    tempSensors.begin();
    dht.begin();
}

// Set output pin modes
void actuatorPinModes()
{
    pinMode(FAN_PIN, OUTPUT);
    digitalWrite(FAN_PIN, LOW);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, HIGH);
}

// Convert LDR reading to lux value
int readLux()
{
    // Convert raw reading to voltage
    int ldrValue = analogRead(LDR_PIN);
    float voltage = ldrValue * (5.0 / 1023.0);
    float lightLevel = 0;
    
    // Apply conversion formula
    if(voltage < 0.01) 
    {
        lightLevel = 0;
    } 
    else 
    {    
        float resistance = (5.0 - voltage) / voltage * 10160.0;
        lightLevel = 2355175.0 * pow(resistance, -1.2109);
    }
    
    return lightLevel;
}

// Read temperature threshold from potentiometer
int readPot()
{
    int potValue = analogRead(TEMP_POT_PIN);
    return map(potValue, 0, 1023, 40, 0); 
}

// Read all sensor values
void readAllSensors()
{
    // Soil temperature
    tempSensors.requestTemperatures();
    if (tempSensors.getTempCByIndex(0) >= -10 && tempSensors.getTempCByIndex(0) <= 60)
    {
        soilTemp = tempSensors.getTempCByIndex(0);
    }
    
    // Air temperature and humidity, read if enough time passed
    if (millis() - dht.lastRead() >= 1000) 
    {
        int status = dht.read();
        if (status == DHT20_OK) 
        {
            airTemp = dht.getTemperature();
            humidity = dht.getHumidity();
        }
    }
}

// Determine fan state based on sensor readings
int checkFan()
{
    int On = 0;

    // Check threshold conditions
    if (soilTemp > readPot() || airTemp > readPot() || humidity > 75 || readLux() > 1000) 
    {
        On = 1;
    }
    
    // Apply hysteresis
    if (On == 0)
    {
        if (soilTemp > (readPot() - 1.0) || airTemp > (readPot() - 1.0) || humidity > 70 || readLux() > 1000) 
        {
            On = 1;
        }
    }
    
    // Control fan output based on threshold evaluation
    if (On == 1) 
    {
        digitalWrite(FAN_PIN, HIGH);
        return 1;
    } 
    else 
    {
        digitalWrite(FAN_PIN, LOW);
        return 0;
    }
}

// Toggle status LED
void blinkLed()
{
    if (digitalRead(LED_PIN) == HIGH) 
    {
        digitalWrite(LED_PIN, LOW);
    } 
    else 
    {
        digitalWrite(LED_PIN, HIGH);
    }
}

// Update LCD with current readings
void updateDisplay()
{
    lcd.clear();
    
    // Display temperatures and fan status on first line
    lcd.setCursor(0, 0);
    lcd.print("S:");
    lcd.print(soilTemp,1);
    lcd.print(" A:");
    lcd.print(airTemp,1);
    if(savedFanState == 1) 
    {
        lcd.print(" FAN ON");
    }
    
    // Display humidity and light level
    lcd.setCursor(0, 1);
    lcd.print("H:");
    lcd.print(humidity, 1);
    lcd.print(" L:");
    lcd.print(savedLux);
}

// Clear ESP8266 buffer
void clearBuffer() 
{
    while (esp8266.available()) 
    {
    esp8266.read();
    }
    delay(50);
}

// Establish WiFi connection
int setupWifi() 
{
    // Check existing connection
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Checking Wifi");
    esp8266.println("AT+CIPSTATUS");
    delay(500);
    
    if (esp8266.find("STATUS:")) 
    {
        if (esp8266.find("2") || esp8266.find("3")) 
        {
            lcd.setCursor(0, 1);
            lcd.print("Already connected");
            return 1;
        }
    }
  
    // Test ESP8266 communication, try 5 times for response
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sending AT");
    
    boolean atOK = false;
    for(int attempt = 0; attempt < 10; attempt++) 
    {
        esp8266.println("AT");
        delay(100);
        
        if(esp8266.find("OK")) 
        {
            atOK = true;
            break;
        }
    }
    
    if (!atOK) 
    {
        return 0;
    }
    
    // Reset ESP8266, check for ready response
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Resetting Wifi");
    
    boolean resetOK = false;
    for(int attempt = 0; attempt < 5; attempt++) 
    {
        esp8266.println("AT+RST");
        delay(100);
        
        if(esp8266.find("ready")) 
        {
            resetOK = true;
            break;
        }
        delay(500);
    }
    
    if (!resetOK) 
    {
        delay(2000);
    }
    
    // Set station mode, try command 5 times
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Setting Wifi mode");
    
    boolean modeOK = false;
    for(int attempt = 0; attempt < 5; attempt++) 
    {
        esp8266.println("AT+CWMODE=1");
        delay(100);
        
        if(esp8266.find("OK")) 
        {
            modeOK = true;
            break;
        }
    }
    
    if (!modeOK) 
    {
        return 0;
    }
    
    // Connect to WiFi network using credentials
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connecting to");
    lcd.setCursor(0, 1);
    lcd.print(WIFI_SSID);
    
    String wifiCmd = "AT+CWJAP=\"" + String(WIFI_SSID) + "\",\"" + String(WIFI_PASSWORD) + "\"";
    
    esp8266.println(wifiCmd);
    boolean connected = false;
    for(int attempt = 0; attempt < 150; attempt++) 
    {
        if(esp8266.find("OK") || esp8266.find("WIFI CONNECTED")) 
        {
            connected = true;
            break;
        }
        delay(100);
    }
    
    // Display connection result and return status
    if (connected) 
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Wifi Connected!");
        delay(1000);
        return 1;
    } 
    else 
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Wifi Failed!");
        delay(1000);
        return 0;
    }
}

// Initialize ThingSpeak connection
int setupThingSpeakConnection() 
{
CIPMUX:
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sending CIPMUX");
    
    // Set multiple connection mode, try 10 times
    boolean cipmuxOK = false;
    for(int attempt = 0; attempt < 10; attempt++) 
    {
        esp8266.println("AT+CIPMUX=1");
        delay(100);
        
        if(esp8266.find("OK")) 
        {
            cipmuxOK = true;
            break;
        }
    }
    
    if (!cipmuxOK) 
    {
        lcd.setCursor(0, 1);
        lcd.print("Retrying CIPMUX");
        delay(500);
        goto CIPMUX;
    }
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("CIPMUX Good");
    delay(200);

CIPSTART:
    // Establish TCP connection
    clearBuffer();
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connecting TCP");
    
    String command = "AT+CIPSTART=0,\"TCP\",\"";
    command += HOST;
    command += "\",";
    command += PORT;
    
    // Try to establish connection, attempt 15 times
    boolean tcpOK = false;
    for(int attempt = 0; attempt < 15; attempt++) 
    {
        esp8266.println(command);
        delay(100);
        
        if(esp8266.find("OK") || esp8266.find("ALREADY CONNECT")) 
        {
            tcpOK = true;
            break;
        }
    }
    
    if (!tcpOK) 
    {
        lcd.setCursor(0, 1);
        lcd.print("Retrying TCP...");
        delay(500);
        goto CIPSTART;
    }
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("TCP Connected");
    delay(200);
    
    return 1;
}

// Send data to ThingSpeak
void updateThingSpeak()
{
    // Verify WiFi connection
    if (wifiConnection != 1) 
    {
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("WiFi N/A");
        delay(500);
        return;
    }
    
    
    // Skip if no connection
    if (thingSpeakConnected == 0) 
    {
        return;
    }
    
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Sending Data...");
    
    // Format API request
    String getData = "GET /update?api_key=";
    getData += API_KEY;
    getData += "&field1=" + String(savedSoilTemp);
    getData += "&field2=" + String(savedAirTemp);
    getData += "&field3=" + String(savedHumidity);
    getData += "&field4=" + String(savedLux);
    getData += "&field5=" + String(savedFanState);
    getData += "\r\n\r\n";
    
    // Enter data transmission mode, try up to 20 times
    clearBuffer();
    String sendCmd = "AT+CIPSEND=0," + String(getData.length()+4);
    boolean sendOK = false;
    
    for(int attempt = 0; attempt < 20; attempt++) 
    {
        esp8266.println(sendCmd);
        delay(100);
        
        if(esp8266.find(">")) 
        {
            sendOK = true;
            break;
        }
    }
    
    if (!sendOK) 
    {
        thingSpeakConnected = 0;
        lcd.clear();
        lcd.print("Send failed");
        delay(500);
        return;
    }
    
    // Transmit data
    esp8266.print(getData);
    delay(1500); 
    
    // Close connection, send command 5 times and check response
    clearBuffer();
    boolean closeOK = false;
    for(int attempt = 0; attempt < 5; attempt++) 
    {
        esp8266.println("AT+CIPCLOSE=0");
        delay(200);
        
        if(esp8266.find("OK")) 
        {
            closeOK = true;
            break;
        }
    }
    
    lcd.clear();
    lcd.print("Data Sent");
    delay(1000);
}
