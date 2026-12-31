# CYD_TFT_Homedisplay

The code shows different informations and controls for my house automation system (FHEM).
You can switch the screens clicking the lower left and right corner.
Everything is done via MQTT.

## Hardware

A cheap yello display plus LIon battery plus charger and step up converter. The CYD has to USB ports and is accessed via 

    board = esp32-2432S028Rv3

The display will save battery by entering deep sleep after 30 seocnds of no touch action.

## Software

PlatformIO and some libs:

      lib_deps = 
      	bodmer/TFT_eSPI@^2.5.43
      	knolleary/PubSubClient@^2.8
      	cyijun/ESP32MQTTClient @ ^1.1.5
      	https://github.com/PaulStoffregen/XPT2046_Touchscreen
      	thijse/ArduinoLog@^1.1.1

TFT_espi display lib is being used for the display.

I created my own classes for toggle switche and other graphics.

## Images

![screen01](images/screen01.jpg)
![screen02](images/screen02.jpg)
![screen03](images/screen03.jpg)
![screen04](images/screen04.jpg)
![screen05](images/screen05.jpg)
![screen06](images/screen06.jpg)
