/*

 NB Scan Networks

 This example prints out the IMEI number of the modem,
 then checks to see if it's connected to a carrier.
 It reports the current signal strength and scans for nearby networks.

 Circuit:
 * MKR NB 1500 board
 * Antenna
 * SIM card

 Created 8 Mar 2012
 by Tom Igoe, implemented by Javier Carazo
 Modified 4 Feb 2013
 by Scott Fitzgerald
*/

// libraries
#include <MKRNB.h>

#include "arduino_secrets.h" 
// Please enter your sensitive data in the Secret tab or arduino_secrets.h
// PIN Number
const char PINNUMBER[] = SECRET_PINNUMBER;

// initialize the library instance
NB nbAccess;     // include a 'true' parameter to enable debugging
NBScanner scannerNetworks;
NBModem modemTest;

// Save data variables
String IMEI = "";

// serial monitor result messages
String errortext = "ERROR";

void setup() {
  // initialize serial communications and wait for port to open:
  Serial.begin(9600);
  while (!Serial) {
    ; // wait for serial port to connect. Needed for Leonardo only
  }

  Serial.println("NB IoT/LTE Cat M1 networks scanner");
  scannerNetworks.begin();

  // connection state
  boolean connected = false;

  // Start module
  // If your SIM has PIN, pass it as a parameter of begin() in quotes
  while (!connected) {
    if (nbAccess.begin(PINNUMBER) == NB_READY) {
      connected = true;
    } else {
      Serial.println("Not connected");
      delay(1000);
    }
  }

  // get modem parameters
  // IMEI, modem unique identifier
  Serial.print("Modem IMEI: ");
  IMEI = modemTest.getIMEI();
  IMEI.replace("\n", "");
  if (IMEI != NULL) {
    Serial.println(IMEI);
  }
}

void loop() {
  // currently connected carrier
  Serial.print("Current carrier: ");
  Serial.println(scannerNetworks.getCurrentCarrier());

  // AT+CSQ reports a signal strength code from 0 to 31, or 99 if unknown.
  Serial.print("Signal strength code ");
  Serial.println(scannerNetworks.getSignalStrength());

  // LTE RSRP is a range. The weakest and strongest ranges are open-ended.
  int dbm;
  Serial.print("LTE RSRP ");
  if (!scannerNetworks.getRSRP(dbm)) {
    Serial.println("unavailable");
  } else if (dbm == -141) {
    Serial.println("below -140 dBm");
  } else if (dbm == -44) {
    Serial.println("at least -44 dBm");
  } else {
    Serial.print("at least ");
    Serial.print(dbm);
    Serial.print(" dBm and below ");
    Serial.print(dbm + 1);
    Serial.println(" dBm");
  }

  // scan for existing networks, displays a list of networks
  Serial.println("Scanning available networks. May take some seconds.");
  Serial.println(scannerNetworks.readNetworks());
  // wait ten seconds before scanning again
  delay(10000);
}
