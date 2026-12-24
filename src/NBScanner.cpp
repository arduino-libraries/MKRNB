/*
  This file is part of the MKR NB library.
  Copyright (C) 2018 Arduino SA (http://www.arduino.cc/)

  This library is free software; you can redistribute it and/or
  modify it under the terms of the GNU Lesser General Public
  License as published by the Free Software Foundation; either
  version 2.1 of the License, or (at your option) any later version.

  This library is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
  Lesser General Public License for more details.

  You should have received a copy of the GNU Lesser General Public
  License along with this library; if not, write to the Free Software
  Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
*/

#include "Modem.h"

#include "NBScanner.h"

NBScanner::NBScanner(bool trace)
{
  if (trace) {
    MODEM.debug();
  }
}

NB_NetworkStatus_t NBScanner::begin()
{
  MODEM.begin();

  return IDLE;
}

String NBScanner::getCurrentCarrier()
{
  String response;

  MODEM.send("AT+COPS?");
  if (MODEM.waitForResponse(180000, &response) == 1) {
    int firstQuoteIndex = response.indexOf('"');
    int lastQuoteIndex = response.lastIndexOf('"');

    if (firstQuoteIndex != -1 && lastQuoteIndex != -1 && firstQuoteIndex != lastQuoteIndex) {
      return response.substring(firstQuoteIndex + 1, lastQuoteIndex);
    }
  }

  return "";
}

String NBScanner::getSignalStrength()
{
  String response;

  MODEM.send("AT+CSQ");
  if (MODEM.waitForResponse(100, &response) == 1) {
    int firstSpaceIndex = response.indexOf(' ');
    int lastCommaIndex = response.lastIndexOf(',');

    if (firstSpaceIndex != -1 && lastCommaIndex != -1) {
      return response.substring(firstSpaceIndex + 1, lastCommaIndex);
    }
  }

  return "";
}

bool NBScanner::getRSRP(int& dbm)
{
  String response;

  MODEM.send("AT+CESQ");
  if (MODEM.waitForResponse(1000, &response) != 1) {
    return false;
  }

  response.trim();
  if (!response.startsWith("+CESQ:")) {
    return false;
  }

  // 3GPP TS 27.007 section 8.69. RSRP is the sixth field. A missing
  // field must not turn RSRQ or an empty string into a power reading.
  const char* p = response.c_str() + 6;
  int value = 0;
  for (int field = 0; field < 6; field++) {
    if (field > 0 && *p++ != ',') {
      return false;
    }
    while (*p == ' ' || *p == '\t') {
      p++;
    }
    if (*p < '0' || *p > '9') {
      return false;
    }
    value = 0;
    do {
      value = value * 10 + (*p++ - '0');
      if (value > 255) {
        return false;
      }
    } while (*p >= '0' && *p <= '9');
    while (*p == ' ' || *p == '\t') {
      p++;
    }
  }

  if (p != response.c_str() + response.length() || value > 97) {
    return false; // Includes 255 (unknown or undetectable).
  }

  // Codes 0 and 97 denote the two open-ended ranges.
  dbm = value - 141;
  return true;
}

String NBScanner::readNetworks()
{
  String response;

  MODEM.send("AT+COPS=?");
  if (MODEM.waitForResponse(180000, &response) == 1) {
    String result;
    unsigned int responseLength = response.length();

    for(unsigned int i = 0; i < responseLength; i++) {
      for (; i < responseLength; i++) {
        if (response[i] == '"') {
          result += "> ";
          break;
        }
      }

      for (i++; i < responseLength; i++) {
        if (response[i] == '"') {
          result += '\n';
          break;
        }

        result += response[i];
      }

      for (i++; i < responseLength; i++) {
        if (response[i] == ')') {
          break;
        }
      }
    }

    return result;
  }

  return "";
}
