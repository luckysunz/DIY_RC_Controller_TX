/*
        DIY Arduino based RC Transmitter
  
  Library: TMRh20/RF24, https://github.com/tmrh20/RF24/
*/

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128     // OLED display width, in pixels
#define SCREEN_HEIGHT 32     // OLED display height, in pixels
#define OLED_RESET -1        // Reset pin # (or -1 if sharing Arduino reset pin)
#define SCREEN_ADDRESS 0x3C  ///< See datasheet for Address; 0x3D for 128x64, 0x3C for 128x32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
// #define LOGO_HEIGHT   16
// #define LOGO_WIDTH    16

// Define the digital inputs
#define jB1 8     // Joystick button 1
#define ACTLED 9  // ACT LED

#define CE_PIN 5
#define CSN_PIN 6

RF24 radio(CE_PIN, CSN_PIN);  // nRF24L01 (CE, CSN)
//const byte address[6] = "00001";  // Address
//const byte thisSlaveAddress[5] = {'R','x','A','A','A'};
const byte slaveAddress[5] = { 'F', 'M', '1', '4', 'c' };
unsigned long currentMillis;
unsigned long prevMillis;
unsigned long txIntervalMillis = 20;   // 50 Pakete/s (vorher 400 ms = 2.5/s) -> feinere Reaktion
unsigned long printIntervalMillis = 500;  // Serial-Ausgabe drosseln, sonst bremst sie den Sendetakt
unsigned long prevPrintMillis;
byte LEDValue = 5;

// Max size of this struct is 32 bytes - NRF24L01 buffer limit
struct Data_Package {
  byte j1PotX;
  byte j1PotY;
  byte j1Button;
  byte pot1;
  byte tSwitch1;
};

Data_Package data;  //Create a variable with the above structure


void setup() {
  // attachInterrupt(A0, rising, );
  Serial.begin(115200);

  Serial.println("TX Starting");
  // Define the radio communication

  if (!radio.begin()) {
    Serial.println(F("radio hardware is not responding!!"));
    while (1) {}  // hold in infinite loop
  }
  delay(300);
  radio.setRetries(3, 5);  // delay, count
  radio.setAutoAck(true);
  radio.setDataRate(RF24_250KBPS);
  //RF24_250KBPS signifies 250 kbps, RF24_1MBPS signifies 1Mbps and RF24_2MBPS
  radio.setPALevel(RF24_PA_LOW);
  //RF24_PA_MIN, RF24_PA_LOW, RF24_PA_HIGH, and RF24_PA_max.
  radio.openWritingPipe(slaveAddress);
  delay(300);
  pinMode(jB1, INPUT_PULLUP);
  pinMode(ACTLED, OUTPUT);


  // Set initial default values
  data.j1PotX = 127;  // Values from 0 to 255. When Joystick is in resting position, the value is in the middle, or 127. We actually map the pot value from 0 to 1023 to 0 to 255 because that's one BYTE value
  data.j1PotY = 127;
  data.j1Button = 1;
  data.pot1 = 130;
  data.tSwitch1 = 1;
  //////DISPLAY START
  // SSD1306_SWITCHCAPVCC = generate display voltage from 3.3V internally

  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;)
      ;  // Don't proceed, loop forever
  }
  //Initialscreen
  testdrawroundrect();
  testscrolltext();
  analogWrite(ACTLED, LEDValue);
  delay(400);
  analogWrite(ACTLED, 0);

  display.clearDisplay();
  display.setTextSize(1);
  char txseparate = '-';
  display.setCursor(10, 0);
  display.print(F("TX: "));
  display.print(slaveAddress[0]);
  display.print(txseparate);
  display.print(slaveAddress[1]);
  display.print(txseparate);
  display.print(slaveAddress[2]);
  display.print(txseparate);
  display.print(slaveAddress[3]);
  display.print(txseparate);
  display.println(slaveAddress[4]);
  display.setCursor(10, 25);
  display.print(F("CH: "));
  display.print(radio.getChannel());
  //display.print(txseparate;)
  display.display();
}
void loop() {
  // byte xbefore;
  // byte ybefore;
  // byte pbefore;
  // byte bbefore;

//LEDValue = data.pot1;

  // Read all analog inputs and map them to one Byte value
  // xbefore = analogRead(A0);
  // ybefore = analogRead(A1);
  // pbefore = analogRead(A3);
  // bbefore = data.j1Button = digitalRead(jB1);

  // delay(200);
  // if (!xbefore == analogRead(A0)) { send(); }
  // if (!ybefore == analogRead(A1)) { send(); }
  // if (!pbefore == analogRead(A3)) { send(); }
  // if (!bbefore == data.j1Button) { send(); }

  currentMillis = millis();
  if (currentMillis - prevMillis >= txIntervalMillis) {
    prevMillis = currentMillis;  // fester Takt, unabhängig von der Dauer von send()
    send();
  }
}

void send() {
  bool rslt;
  data.j1PotX = map(analogRead(A0), 0, 1023, 0, 255);  // Convert the analog read value from 0 to 1023 into a BYTE value from 0 to 255
  data.j1PotY = map(analogRead(A1), 0, 1023, 0, 255);
  data.pot1 = map(analogRead(A3), 0, 1023, 0, 255);  //mein Potentiometer
  data.j1Button = digitalRead(jB1);

  rslt = radio.write(&data, sizeof(Data_Package));
  // Always use sizeof() as it gives the size as the number of bytes.

  analogWrite(ACTLED, rslt ? LEDValue : 0);  // ACT-LED bei jedem Paket aktualisieren

  if (currentMillis - prevPrintMillis < printIntervalMillis) return;
  prevPrintMillis = currentMillis;
  if (rslt) {
    Serial.print("Tx Send ACK");
  } else {
    Serial.print("Tx failed");
  }
  updateMessage();
}

void updateMessage() {
  // Send the whole data from the structure to the receiver
  Serial.print(" X: ");
  Serial.print(data.j1PotX);
  Serial.print(" -Y: ");
  Serial.print(data.j1PotY);
  Serial.print(" -jb1: ");
  Serial.print(data.j1Button);
  Serial.print(" -Poti1: ");
  Serial.println(data.pot1);
}

void testscrolltext(void) {
  display.clearDisplay();
  display.setTextSize(2);  // Draw 2X-scale text
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(10, 0);
  display.println(F("RC-TX"));
  display.display();  // Show initial text
  delay(100);
  display.setCursor(10, 0);
  display.println(F("RC-TX"));  // display.clearDisplay();
  display.display();
  delay(400);
}

void testdrawroundrect(void) {
  display.clearDisplay();

  for (int16_t i = 0; i < display.height() / 2 - 2; i += 2) {
    display.drawRoundRect(i, i, display.width() - 2 * i, display.height() - 2 * i,
                          display.height() / 4, SSD1306_WHITE);
    display.display();
    delay(1);
  }
  delay(1200);
  display.clearDisplay();
  delay(1000);
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+++++++++++++++++ Interrupt service routine +++++++++++++++++++++++++++++
//  Come here if rising edge on D2.
//  If enable flag is true, enter state STOP_NOW
void rising() {
  // if (enabFlag == 1) {
  //   state = STOP_NOW;
  //   enabFlag = 0;
  // }
}