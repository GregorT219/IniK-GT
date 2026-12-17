#include <Wire.h>
#include <U8g2lib.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <WiFi.h>
#include <WebServer.h>
#include "zugangsdaten.h"

U8G2_SSD1306_64X48_ER_F_HW_I2C display(U8G2_R0, U8X8_PIN_NONE);
Adafruit_AHTX0  aht;
Adafruit_BMP280 bmp;
WebServer server(80);        // 80 ist der uebliche Port fuer Webseiten

float temperatur = 0;        // Grad Celsius
float feuchte    = 0;        // Prozent relative Luftfeuchte
float druck      = 0;        // Hektopascal

unsigned long letzteMessung = 0;
const unsigned long MESS_ABSTAND = 2000;   // alle 2 Sekunden messen

// ---------- Menue ----------
const int PIN_SCHW = 5;      // schwarzer Taster - weiter (vertauscht verbaut, wie in meinem Sketch aus Zettel 05)
const int PIN_ROT  = 4;      // roter Taster - zurueck zur ersten Seite
int menuIndex    = 0;        // 0 = Temperatur, 1 = Luftfeuchte, 2 = Luftdruck
int letzterIndex = -1;       // zuletzt gezeigte Seite, -1 = noch nichts gezeigt
String nachricht = "soweit nichts schlimmes passiert";

// ---------- Eingabe ----------
void messen() {
  // BMP280 wird mit bmp. und AHT wird mit aht. erreicht. Fuer AHT muss vorher ein Event erstellt werden
  sensors_event_t feuchtEvent, tempEvent;
  aht.getEvent(&feuchtEvent, &tempEvent);
  feuchte = feuchtEvent.relative_humidity; // in %
  temperatur = ((bmp.readTemperature() + tempEvent.temperature) / 2); // Eigenstaendiger Zusatz: Mittelwert der beiden Sensoren errechnet
  druck = (bmp.readPressure() / 100); // Pascal zu Hektopascal = 100 zu 1
}

// ---------- Ausgabe 1: Display ----------
// Zeigt die Menueseite i: oben der Name des Werts, darunter der Wert, unten die IP-Adresse
void zeigeWert(int i) {
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 10);
  if (i == 0) {
    display.print("Temp.");
    display.setCursor(0, 26);
    display.print(temperatur, 1);
    display.print(" C");
  } else if (i == 1) {
    display.print("Feuchte");
    display.setCursor(0, 26);
    display.print(feuchte, 1);
    display.print(" %");
  } else if (i == 2) {
    display.print("Druck");
    display.setCursor(0, 26);
    display.print(druck, 1);
    display.print(" hPa");
  } else if (i == 3) {
    // Nachricht Zeichen für Zeichen auf Zeilen von höchstens 64 Pixel verteilen
    String zeile = "";
    int y = 10;
    for (int k = 0; k < nachricht.length(); ) {
      int laenge = 1;
      if ((nachricht[k] & 0xE0) == 0xC0) laenge = 2;
      else if ((nachricht[k] & 0xF0) == 0xE0) laenge = 3;
      else if ((nachricht[k] & 0xF8) == 0xF0) laenge = 4;
      String zeichen = nachricht.substring(k, k + laenge);
      k += laenge;
      if (display.getUTF8Width((zeile + zeichen).c_str()) > 64) {
        display.setCursor(0, y);
        display.print(zeile);
        y += 10;
        zeile = "";
      }
      zeile += zeichen;
    }
    display.setCursor(0, y);
    display.print(zeile);
  }

  display.setFont(u8g2_font_4x6_tf);   // kleine Schrift, damit die Adresse passt
  display.setCursor(0, 46);
  display.print(WiFi.softAPIP());      // 192.168.4.1
  display.sendBuffer();
}

// ---------- Ausgabe 2: Webseite ----------
// Wird jedes Mal aufgerufen, wenn ein Browser die Adresse der Box oeffnet.
void sendeSeite() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>IniK-Box</title></head><body>";
  seite += "<h1>Meine IniK-Box</h1>";
  seite += "<p>Temperatur: " + String(temperatur, 1) + " &deg;C</p>";
  seite += "<p>Feuchtigkeit: " + String(feuchte, 1) + " %</p>";
  seite += "<p>Druck: " + String(druck, 1) + " hPa</p>";
  if (feuchte > 60) {
    seite += "<h1 style='color:#b22222'>WARNUNG! Luftfeuchtigkeit ist zu HOCH.</h1>";
  } else if (feuchte < 30) {
    seite += "<h1 style='color:#b22222'>WARNUNG! Luftfeuchtigkeit ist zu NIEDRIG.</h1>";
  }
  seite += "<h2>Nachricht</h2><p>" + nachricht + "</p>";
  seite += "<form action='/nachricht' method='post'><input name='text' maxlength='40' placeholder='Hier könnte dein Text stehen'><button>Senden</button></form>";  
  seite += "<p><a href='/weiter'>Weiter</a> | <a href='/start'>Zur ersten Seite</a> | <a href='/ueber'>Über diese Box</a></p>";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}
// ---------- Seite /ueber ----------
void sendeUeber() {
  String seite = "<!DOCTYPE html><html><head>";
  seite += "<meta charset='utf-8'>";
  seite += "<meta name='viewport' content='width=device-width'>";
  seite += "<title>Über diese Box</title></head><body>";
  seite += R"(<h1>Über diese Box</h1>
<p>Die Wetterstation aus dem Kaufhaus bietet keine smarten Features, wie die Automatisierung gegen Schimmelbefall. Dieser entsteht bei einer erhöhten Luftfeuchtigkeit. Die Box soll dies vorbeugen, indem sie eine automatisierte Warnung an den Nutzer ausgibt. Insbesondere junge Leute mit wenig Feingefühl für bevorstehenden Schimmelbefall profitieren von dieser Eigenschaft.</p>
<h2>Ziele</h2>
<ul>
<li>Meldung bei Schimmelgefahr</li>
<li>WLAN Anbindung zur Wetterabfrage</li>
<li>spezifischer Lüftungsvorschlag</li>
</ul>
<p><a href="/">Zurück zu den Messwerten</a></p>)";
  seite += "</body></html>";
  server.send(200, "text/html", seite);
}
// Danach zurueck auf "/", damit der Refresh nicht nochmal /weiter aufruft
void naechsteSeite() {
  menuIndex = (menuIndex + 1) % 4;   // wie der schwarze Taster
  server.sendHeader("Location", "/");
  server.send(303);
}

void ersteSeite() {
  menuIndex = 0;                     // wie der rote Taster
  server.sendHeader("Location", "/");
  server.send(303);
}

void nimmNachricht() {
  nachricht = server.arg("text");
  menuIndex = 3;
  letzterIndex = -1;
  server.sendHeader("Location", "/");
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  Wire.begin(8, 10);

  pinMode(PIN_SCHW, INPUT_PULLUP);
  pinMode(PIN_ROT,  INPUT_PULLUP);

  display.begin();
  display.enableUTF8Print();
  display.clearBuffer();
  display.setFont(u8g2_font_6x10_tf);
  display.setCursor(0, 20);
  display.print("Verbinde");
  display.sendBuffer();

  if (!aht.begin())     Serial.println("AHT20 meldet sich nicht (0x38)");
  if (!bmp.begin(0x77)) Serial.println("BMP280 meldet sich nicht (0x77)");

  // ---------- eigenes WLAN der Box ----------
  WiFi.mode(WIFI_AP);
  WiFi.softAP(BOX_WLAN_NAME, BOX_WLAN_PASSWORT);
  Serial.print("Eigenes WLAN offen, Adresse: http://");
  Serial.println(WiFi.softAPIP());

  // ---------- Webserver starten ----------
  server.on("/", sendeSeite);          // Adresse "/" -> Funktion sendeSeite
  server.on("/weiter", naechsteSeite);
  server.on("/start", ersteSeite);
  server.on("/nachricht", HTTP_POST, nimmNachricht);
  server.on("/ueber", sendeUeber);
  server.begin();

  messen();
}

void loop() {
  server.handleClient();        // Hat ein Browser angefragt? Dann antworten.

  // ---------- Taster ----------
  if (digitalRead(PIN_SCHW) == LOW) {   // LOW = gedrueckt (INPUT_PULLUP)
    menuIndex = (menuIndex + 1) % 4;
    delay(200);                         // entprellen
  }
  if (digitalRead(PIN_ROT) == LOW) {
    menuIndex = 0;
    delay(200);
  }

  // Neue Seite nur zeichnen, wenn sie sich geaendert hat
  if (menuIndex != letzterIndex) {
    zeigeWert(menuIndex);
    letzterIndex = menuIndex;
  }

  // ---------- Messwerte aktualisieren ----------
  if (millis() - letzteMessung >= MESS_ABSTAND) {
    letzteMessung = millis();
    messen();
    zeigeWert(menuIndex);
  }
}
