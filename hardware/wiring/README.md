# Wiring

## Player console (LilyGO Mini D1 Plus, ESP32-C3)

| Signal        | GPIO | Notes                              |
|---------------|------|------------------------------------|
| Buzzer button | 5    | to GND, active-low, internal pull-up |
| WS2812 DIN    | 6    | 5 V / GND from the board           |
| Battery sense | 2    | on-board 2:1 divider, no wiring    |

## Quiz master console (LilyGO Mini D1 Plus, ESP32-C3)

| Signal        | GPIO | Notes                              |
|---------------|------|------------------------------------|
| START button  | 5    | to GND, active-low, internal pull-up |
| RESET button  | 7    | to GND, active-low, internal pull-up |
| WS2812 DIN    | 6    | 5 V / GND from the board           |
| Battery sense | 2    | on-board 2:1 divider, no wiring    |

## Base (Waveshare ESP32-C5-Touch-LCD-3.5)

On-board display and touch only; see `base/include/pins.h`.
