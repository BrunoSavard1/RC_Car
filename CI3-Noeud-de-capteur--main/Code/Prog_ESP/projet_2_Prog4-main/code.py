
# file code.py
# author Samuel Faucher
# date septembre 2026
# brief Code generique, envoie des boutons de la manette en JSON sur espnow
# Compatibilite: PCB V3

import time
import busio
import board
import digitalio
import analogio
import wifi
import espnow
import json
from adafruit_simplemath import map_range

DELAY = 0.25     # sec

POT_MIN = -100.0
POT_MAX = 100.0
ANALOG_MIN = 0.0
ANALOG_MAX = 65535.0


# ESPnow ------------------------------------------

e = espnow.ESPNow()

peer = espnow.Peer(mac=b'\x44\x1B\xF6\xC3\xDB\xFC')
e.peers.append(peer)

print(f"My MAC address: {[hex(i) for i in wifi.radio.mac_address]}")


# Buttons -----------------------------------------

# Note: pull_up are external

button_pins = {
    "A": board.A5,
    "B": board.A4,
    "X": board.A2,
    "Y": board.A3,
    "RB": board.A0,
    "LB": board.D13,
    "RT": board.SCK,
    "LT": board.MOSI,
    "Se": board.D12,
    "St": board.A1,
    "LJB": board.RX,
    "RJB": board.TX,
    "U": board.D11,
    "D": board.D9,
    "L": board.MISO,
    "R": board.D10
}

buttons = {}

for button_name in button_pins:
    button_temp = digitalio.DigitalInOut(button_pins[button_name])
    button_temp.direction = digitalio.Direction.INPUT
    buttons.update({button_name: button_temp})


# Joysticks -----------------------------------------

# Joystick gauche :
# jLX = gauche / droite
# jLY = avant / arriere

# Joystick droit :
# jRY = puissance avant / arriere
# jRX = inutilise

pot_pins = {
    "jLX": board.SDA,
    "jLY": board.SCL,
    "jRY": board.D6
}

pots = {}

for pot_name in pot_pins:
    pot_temp = analogio.AnalogIn(pot_pins[pot_name])
    pots.update({pot_name: pot_temp})


# Main ---------------------------------------------

while True:

    # Envoyer tous les boutons
    msg = {}

    for button_name in buttons:
        msg.update({
            button_name: buttons[button_name].value
        })

    # Joystick gauche : direction
    msg.update({
        "jLX": int(map_range(
            pots["jLX"].value,
            ANALOG_MIN, ANALOG_MAX,
            POT_MIN, POT_MAX
        )),

        "jLY": int(map_range(
            pots["jLY"].value,
            ANALOG_MIN, ANALOG_MAX,
            POT_MIN, POT_MAX
        ))
    })

    # Joystick droit : puissance
    msg.update({
        "jRY": int(map_range(
            pots["jRY"].value,
            ANALOG_MIN, ANALOG_MAX,
            POT_MIN, POT_MAX
        ))
    })

    # Envoyer les donnees en JSON
    e.send(json.dumps(msg))

    time.sleep(DELAY)
