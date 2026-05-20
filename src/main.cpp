#include <Arduino.h>

/*********
  ESP32 + GPS NEO M8N + LCD I2C + WEB GPS TRACKER
*********/

#include <WiFi.h>
#include <WebServer.h>
#include <TinyGPS++.h>
#include <LiquidCrystal_I2C.h>

// ================= WIFI =================

const char* ssid = "TON_WIFI";
const char* password = "MOT_DE_PASSE";

// ================= GPS ==================

#define RXD2 16
#define TXD2 17
#define GPS_BAUD 9600

TinyGPSPlus gps;

HardwareSerial gpsSerial(2);

// ================= LCD ==================

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ================= WEB SERVER =================

WebServer server(80);

// ================= VARIABLES GPS =================

double latitude = 0.0;
double longitude = 0.0;
double speedKmph = 0.0;
double altitude = 0.0;
double hdop = 0.0;

int satellites = 0;

String utcTime = "";

// =================================================
// PAGE HTML
// =================================================

const char webpage[] PROGMEM = R"=====(

<!DOCTYPE html>
<html>

<head>

<meta name="viewport" content="width=device-width, initial-scale=1">

<title>ESP32 GPS TRACKER</title>

<link rel="stylesheet"
href="https://unpkg.com/leaflet/dist/leaflet.css"/>

<style>

body{
  margin:0;
  font-family:Arial;
}

#map{
  height:100vh;
  width:100%;
}

.info{
  position:absolute;
  top:10px;
  left:10px;
  z-index:1000;
  background:white;
  padding:10px;
  border-radius:10px;
  box-shadow:0 0 10px rgba(0,0,0,0.3);
}

</style>

</head>

<body>

<div class="info">

<b>ESP32 GPS TRACKER</b>
<br><br>

LAT:
<span id="lat">0</span>
<br>

LON:
<span id="lon">0</span>
<br>

SPEED:
<span id="speed">0</span>
km/h
<br>

SAT:
<span id="sat">0</span>

</div>

<div id="map"></div>

<script src="https://unpkg.com/leaflet/dist/leaflet.js"></script>

<script>

// ================= MAP =================

var map = L.map('map').setView([0,0],16);

// ================= OPENSTREETMAP =================

L.tileLayer(
'https://{s}.tile.openstreetmap.org/{z}/{x}/{y}.png',
{
attribution:'GPS Tracker'
}).addTo(map);

// ================= VEHICLE ICON =================

var carIcon = L.icon({

iconUrl:
'https://cdn-icons-png.flaticon.com/512/744/744465.png',

iconSize:[40,40],

iconAnchor:[20,20]

});

// ================= VEHICLE MARKER =================

var marker = L.marker([0,0],{
icon: carIcon
}).addTo(map);

// ================= TRAJECTORY =================

var points = [];

var polyline = L.polyline(points,{
color:'red',
weight:4
}).addTo(map);

// ================= UPDATE GPS =================

function updateGPS(){

fetch('/gps')

.then(response => response.json())

.then(data => {

var lat = data.latitude;
var lon = data.longitude;

// UPDATE TEXT

document.getElementById('lat').innerHTML = lat;
document.getElementById('lon').innerHTML = lon;
document.getElementById('speed').innerHTML = data.speed;
document.getElementById('sat').innerHTML = data.satellites;

// MOVE VEHICLE

marker.setLatLng([lat,lon]);

// CENTER MAP

map.setView([lat,lon]);

// SAVE POINT

points.push([lat,lon]);

// DRAW LINE

polyline.setLatLngs(points);

})

.catch(error => console.log(error));

}

// UPDATE EVERY SECOND

setInterval(updateGPS,1000);

// FIRST LOAD

updateGPS();

</script>

</body>
</html>

)=====";

// =================================================
// ROOT PAGE
// =================================================

void handleRoot() {

  server.send(200, "text/html", webpage);

}

// =================================================
// JSON ENDPOINT
// =================================================

void handleGPS() {

  String json = "{";

  json += "\"latitude\":" + String(latitude, 6) + ",";
  json += "\"longitude\":" + String(longitude, 6) + ",";
  json += "\"speed\":" + String(speedKmph) + ",";
  json += "\"altitude\":" + String(altitude) + ",";
  json += "\"hdop\":" + String(hdop) + ",";
  json += "\"satellites\":" + String(satellites) + ",";
  json += "\"utc\":\"" + utcTime + "\"";

  json += "}";

  server.send(200, "application/json", json);
}

// =================================================
// SETUP
// =================================================

void setup() {

  Serial.begin(115200);

  // ================= LCD =================

  lcd.init();
  lcd.backlight();

  lcd.setCursor(0,0);
  lcd.print("Connexion WiFi");

  // ================= GPS =================

  gpsSerial.begin(
    GPS_BAUD,
    SERIAL_8N1,
    RXD2,
    TXD2
  );

  // ================= WIFI =================

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {

    delay(500);
    Serial.print(".");

  }

  Serial.println("");
  Serial.println("WiFi connecte");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // ================= LCD IP =================

  lcd.clear();

  lcd.setCursor(0,0);
  lcd.print("IP:");

  lcd.setCursor(0,1);
  lcd.print(WiFi.localIP());

  delay(3000);

  // ================= ROUTES =================

  server.on("/", handleRoot);

  server.on("/gps", handleGPS);

  // ================= START SERVER =================

  server.begin();

  Serial.println("Web server started");

  Serial.print("Open browser: http://");
  Serial.println(WiFi.localIP());

}

// =================================================
// LOOP
// =================================================

void loop() {

  server.handleClient();

  while (gpsSerial.available() > 0) {

    gps.encode(gpsSerial.read());

    if (gps.location.isUpdated()) {

      latitude = gps.location.lat();

      longitude = gps.location.lng();

      speedKmph = gps.speed.kmph();

      altitude = gps.altitude.meters();

      hdop = gps.hdop.value() / 100.0;

      satellites = gps.satellites.value();

      utcTime =
        String(gps.date.year()) + "/" +
        String(gps.date.month()) + "/" +
        String(gps.date.day()) + " " +
        String(gps.time.hour()) + ":" +
        String(gps.time.minute()) + ":" +
        String(gps.time.second());

      // ================= SERIAL =================

      Serial.println("========== GPS ==========");

      Serial.print("LAT: ");
      Serial.println(latitude, 6);

      Serial.print("LONG: ");
      Serial.println(longitude, 6);

      Serial.print("SPEED (km/h): ");
      Serial.println(speedKmph);

      Serial.print("ALTITUDE: ");
      Serial.println(altitude);

      Serial.print("HDOP: ");
      Serial.println(hdop);

      Serial.print("SATELLITES: ");
      Serial.println(satellites);

      Serial.print("UTC: ");
      Serial.println(utcTime);

      Serial.println("=========================");

      // ================= LCD =================

      lcd.clear();

      lcd.setCursor(0,0);
      lcd.print("LAT:");
      lcd.print(latitude,2);

      lcd.setCursor(0,1);
      lcd.print("LON:");
      lcd.print(longitude,2);

    }

  }

}