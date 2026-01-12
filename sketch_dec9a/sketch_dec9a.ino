#include <ESP8266WebServer.h>
#include "ESP8266WiFi.h"
#include <time.h>
#include "ESP8266HTTPClient.h"
#include <MySQL_Connection.h>
#include <MySQL_Cursor.h>

// Power Mode
int power_mode = 14;
int energy_saving = 16;

// Mobile Variables
int mobilePin = 5;
ESP8266WebServer webServer(80);

// Local Server Variables
const char* host = "192.168.137.1";
const uint16_t port = 8080;
WiFiClient client;

// Database Variables
IPAddress server(192,168,137,1);
char db_user[] = "embedded";
char db_pass[] = "embeddedAdmin";
MySQL_Connection conn(&client);

// Wi-Fi Variables
const char* SSID = "JevSpace";
const char* PASS = "pakideva";

// Millis
unsigned long prevMillis = 0;
const long interval = 100;

// Physcial Pin Variables
int pir_in = 12;
int led_out = 16;

void handleWebClient() {
  webServer.handleClient();
}

void handleRoot() {
  String state = webServer.arg("state");
  if(state == "on"){
    digitalWrite(mobilePin, HIGH);
    webServer.send(200, "text/plain", "LED is ON");
  } else if(state == "off") {
    digitalWrite(mobilePin, LOW);
    webServer.send(200, "text/plain", "LED is OFF");
  } else {
    webServer.send(400, "text/plain", "use ?state=on or ?state=off");
  }
}

void startWebServer() {
  pinMode(mobilePin, OUTPUT);
  digitalWrite(mobilePin, LOW);

  webServer.on("/led", handleRoot);
  webServer.begin();
  Serial.print("HTTP server on http://");
  Serial.print(WiFi.localIP());
  Serial.println("/led");
}

void insertMotion(char value[30]){
  char query[128];
  const char *table = "motion_records";
  
  char data[30];
  strncpy(data, value, sizeof(data)-1);
  data[sizeof(data)-1] = '\0';

  sprintf(query, "INSERT INTO %s (motion_date) VALUES ('%s')", table, value);

  MySQL_Cursor *cur = new MySQL_Cursor(&conn);
  if(cur -> execute(query)){
    Serial.println("Data recorded");
  } else {
    Serial.println("Data is not recorded");
  }

  delete cur;
}

void connectDB(){
  Serial.print("Connecting to MariaDB");
  while(!conn.connect(server, 3306, db_user, db_pass, "smart_lighting")){
    Serial.print(".");
    delay(500);

    if (conn.connect(server, 3306, db_user, db_pass, "smart_lighting")) {
      Serial.println("TCP + handshake OK");
    } else {
      Serial.println("Connect failed (check 2-5 above)");
    }
  }

  Serial.println("Database Connected!");

  // Testing Database
  MySQL_Cursor *cur = new MySQL_Cursor(&conn);
  cur -> execute("SELECT VERSION()");
  cur -> get_columns();
  row_values *row;

  if((row = cur -> get_next_row())){
    Serial.print("Server version: ");
    Serial.println(row -> values[0]);
  }

  delete cur;
}

void connectServer(){
  if(client.connect(host, port)){
    client.println("GET /test HTTP/1.1");
    client.println("Host: 192.168.1.8");
  } else {
    client.println("Connection Failed");
  }
}

void connectWifi(){
  WiFi.mode(WIFI_STA);
  WiFi.begin(SSID, PASS);

  Serial.print("Connecting");
  while(WiFi.status() != WL_CONNECTED){
    Serial.print(".");
    // digitalWrite(testPin, HIGH);
    delay(500);

    Serial.print(".");
    // digitalWrite(testPin, LOW);
    delay(500);
  }

  if(WiFi.status() == WL_CONNECTED){
    // digitalWrite(testPin, HIGH);
    Serial.println("Connection Success!");
    Serial.print("Address: ");
    Serial.println(WiFi.localIP());
    delay(5000);
    Serial.print("MySQL IP: "); 
    Serial.println(server);
  }
}

void setup() {
  // Physical Pin Initialization
  pinMode(power_mode, INPUT);
  pinMode(pir_in, INPUT);
  pinMode(led_out, OUTPUT);

  // Terminal
  Serial.begin(9600);

  // Wi-Fi
  connectWifi();

  // Mobile
  startWebServer();

  // Time
  configTime(0, 0, "id.pool.ntp.org");
  while(time(nullptr) < 100000){
    delay(100);
  }
  
  Serial.println("Time Synchronized!");

  // Server Connection
  connectServer();

  // Database Connection
  connectDB();
}

void loop() {

  // Initial variables
  uint32_t curMillis = millis();
  static bool ledActive = false;
  time_t now = time(nullptr);
  struct tm* tm = localtime(&now);
  int power = 1023;

  // Variable to construct the time format
  char buffer[30];
  sprintf(buffer, "%02d-%02d %02d:%02d",
    tm -> tm_mon + 1,
    tm -> tm_mday,
    tm -> tm_hour,
    tm -> tm_min
  );

  // Connect client to the server
  while(client.available()) Serial.write(client.read());
  if(!client.connected()) client.stop();
  handleWebClient();

  // Check the energy mode
  if(digitalRead(power_mode) == HIGH){
    Serial.println("Power mode on");
    int power = energy_saving;

    if(digitalRead(pir_in) == HIGH){
      Serial.println("Motion detected");
      analogWrite(led_out, power);
      delay(5000);
    }
  } else {
    if(digitalRead(pir_in) == HIGH){
      Serial.println("Motion detected");
      analogWrite(led_out, power);
      delay(5000);
    }
  }

  analogWrite(led_out, 0);
}