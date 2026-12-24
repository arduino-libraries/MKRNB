/*
  This file is part of the MKR NB library.
  Copyright (c) 2018 Arduino SA. All rights reserved.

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

#include "GPRS.h"
#include <string.h>

enum {
  GPRS_STATE_IDLE,

  GPRS_STATE_ATTACH,
  GPRS_STATE_WAIT_ATTACH_RESPONSE,
  GPRS_STATE_CHECK_ATTACHED,
  GPRS_STATE_WAIT_CHECK_ATTACHED_RESPONSE,

  GPRS_STATE_DEATTACH,
  GPRS_STATE_WAIT_DEATTACH_RESPONSE
};

// NB::begin configures CID 1. CGACT? can report several contexts, including
// CID 11, so match both fields on the same line rather than a substring.
static bool contextOneActive(const char* line)
{
  bool active = false;
  while (line && *line) {
    const char* field = line + strspn(line, " \t");
    line += strcspn(line, "\r\n");
    line += strspn(line, "\r\n");
    if (strncmp(field, "+CGACT:", 7) != 0) continue;

    field += 7;
    field += strspn(field, " \t");
    if (*field++ != '1') continue;
    field += strspn(field, " \t");
    if (*field++ != ',') continue;
    field += strspn(field, " \t");
    if (*field++ != '1') return false;
    field += strspn(field, " \t");
    if (*field && *field != '\r' && *field != '\n') return false;
    active = true;
  }
  return active;
}

GPRS::GPRS() :
  _state(GPRS_STATE_IDLE),
  _status(IDLE),
  _timeout(0)
{
}

GPRS::~GPRS()
{
}

NB_NetworkStatus_t GPRS::attachGPRS(bool synchronous)
{
  _state = GPRS_STATE_ATTACH;
  _status = CONNECTING;

  if (synchronous) {
    unsigned long start = millis();

    while (ready() == 0) {
      if (_timeout && millis() - start >= _timeout) {
        if (_state == GPRS_STATE_WAIT_CHECK_ATTACHED_RESPONSE) {
          MODEM.setResponseDataStorage(NULL);
        }
        _state = GPRS_STATE_IDLE;
        _status = NB_ERROR;
        break;
      }
      delay(500);
    }
  } else {
    ready();
  }

  return _status;
}

NB_NetworkStatus_t GPRS::detachGPRS(bool synchronous)
{
  _state = GPRS_STATE_DEATTACH;

  if (synchronous) {
    while (ready() == 0) {
      delay(100);
    }
  } else {
    ready();
  }

  return _status;
}

int GPRS::ready()
{
  const int modemResult = MODEM.ready();

  if (modemResult == 0) {
    return 0;
  }

  MODEM.poll();

  int ready = 0;

  switch (_state) {
    case GPRS_STATE_IDLE:
    default: {
      break;
    }

    case GPRS_STATE_ATTACH: {
      MODEM.send("AT+CGATT=1");
      _state = GPRS_STATE_WAIT_ATTACH_RESPONSE;
      ready = 0;
      break;
    }

    case GPRS_STATE_WAIT_ATTACH_RESPONSE: {
      if (modemResult > 1) {
        _state = GPRS_STATE_IDLE;
        _status = NB_ERROR;
        ready = 2;
      } else {
        _state = GPRS_STATE_CHECK_ATTACHED;
        ready = 0;
      }
      break;
    }

    case GPRS_STATE_CHECK_ATTACHED: {
      MODEM.setResponseDataStorage(&_response);
      MODEM.send("AT+CGACT?");
      _state = GPRS_STATE_WAIT_CHECK_ATTACHED_RESPONSE;
      ready = 0;
      break;
    }

    case GPRS_STATE_WAIT_CHECK_ATTACHED_RESPONSE: {
      if (modemResult > 1) {
        _state = GPRS_STATE_IDLE;
        _status = NB_ERROR;
        ready = 2;
      } else {
        if (contextOneActive(_response.c_str())) {
          _state = GPRS_STATE_IDLE;
          _status = GPRS_READY;
          ready = 1;
        } else {
          _state = GPRS_STATE_WAIT_ATTACH_RESPONSE;
          ready = 0;
        }
      }
      break;
    }

    case GPRS_STATE_DEATTACH: {
      MODEM.send("AT+CGATT=0");
      _state = GPRS_STATE_WAIT_DEATTACH_RESPONSE;
      ready = 0;
      break;
    }

    case GPRS_STATE_WAIT_DEATTACH_RESPONSE: {
      if (modemResult > 1) {
        _state = GPRS_STATE_IDLE;
        _status = NB_ERROR;
        ready = 2;
      } else {
        _state = GPRS_STATE_IDLE;
        _status = IDLE;
        ready = 1;
      }
      break;
    }
  }

  return ready;
}

IPAddress GPRS::getIPAddress()
{
  String response;

  MODEM.send("AT+CGPADDR=1");
  if (MODEM.waitForResponse(100, &response) == 1) {
    if (response.startsWith("+CGPADDR: 1,")) {
      response.remove(0, 12);
      response.remove(response.length());

      IPAddress ip;

      if (ip.fromString(response)) {
        return ip;
      }
    }
  }

  return IPAddress(0, 0, 0, 0);
}

void GPRS::setTimeout(unsigned long timeout)
{
  _timeout = timeout;
}

NB_NetworkStatus_t GPRS::status()
{
  MODEM.poll();
  return _status;
}
