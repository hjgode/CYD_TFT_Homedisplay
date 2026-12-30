#include "driver/ledc.h"

#include <ArduinoOTA.h>

#include <ArduinoLog.h>

#define myDEBUG
#undef myDEBUG
#ifdef myDEBUG
#define LOG_LEVEL LOG_LEVEL_INFO
#else
#define LOG_LEVEL LOG_LEVEL_ERROR
#endif

#include <XPT2046_Touchscreen.h>
#include "SPI.h"
#include "TFT_eSPI.h"
//#include <TFT_eWidget.h>
//#include "Extensions/Button.h"

#include <SPIFFS.h>
//File file = SPIFFS.open("/test.txt");
//#include <LittleFS.h>

#include "deep_sleep.h"

#include <WiFi.h>
#include <PubSubClient.h>

//some graphics
// see https://palsayantan.github.io/Image-to-RGB565/
// converted from svg using inkscape, save as 30x30 pixel png and uploaded, use 32bit RGBA
#include "window30green.h"
#include "window30red.h"
String FensterSchlafzimmer="Schlafz. ist ";
String FensterBad="Bad ist ";

#define MAX_BENZIN_PREISE 9
std::string benzintexte[MAX_BENZIN_PREISE];
std::string benzintopics[MAX_BENZIN_PREISE]={"benzin0_1","benzin0_2","benzin0_3",
  "benzin1_1","benzin1_2","benzin1_3",
  "benzin2_1","benzin2_2","benzin2_3"};

std::string stromtexte[3];
std::string stromtopics[3]={"Power","DayAktuell","DayLast"};

std::string wassertexte[2];
std::string wassertopics[2]={"WasserAktuell","WasserLast"};

const char *shellyRGBW_setTopic = "shellies/shellyrgbw2_E4CB31/color/0/set";
const char *shellyRGBW_on="{'mode': 'color', 'red': 0, 'green': 0, 'blue': 0, 'gain': 100, 'white': 127, 'effect': 0, 'turn': 'on', 'transition': 500}";
const char *shellyRGBW_off="{'mode': 'color', 'red': 0, 'green': 0, 'blue': 0, 'gain': 100, 'white': 127, 'effect': 0, 'turn': 'off', 'transition': 500}";

void fhemSendCustomCMD(String sDevice, String sCMD);
void fhemSendCustomCMDReading(String sDevice, String sCMD);

// Use hardware SPI
TFT_eSPI tft = TFT_eSPI();

SPIClass mySpi = SPIClass(VSPI);
XPT2046_Touchscreen xpt(XPT2046_CS, XPT2046_IRQ);

uint16_t xptX, xptY, tftX, tftY; 
uint8_t xptZ;

#include "zigbee_thermo.h"
#include "ProgressBar.h"

#include "meter_ring.h"
#include "myCircle.h"
    myCircle circle1;
    myCircle circle2;
    myCircle circle3;
    myCircle circle4;
myCircle circles[4];

int shellyrgbw2_terasse2DimValue=40;

#include "toggle_switch.h"
toggle_switch tSwitch;
toggle_switch tSwitch2;
toggle_switch tSwitch3;

#include "mybutton.h"
myButton button1;
myButton button2;
myButton button3;
myButton button4;
#include "text_value.h"
#include "text_TempHumi.h"

// Licht Terasse1
bool stateLichtTerasse1 = false;
// Licht Terasse2
bool stateLichtTerasse2 = false;
bool stateLichtVitrine=false;

#include "utils.h"

// Touch
#define CS_PIN XPT2046_CS
// The TIRQ interrupt signal must be used for this example.
#define TIRQ_PIN    XPT2046_IRQ
XPT2046_Touchscreen ts(CS_PIN, TIRQ_PIN);  // Param 2 - Touch IRQ Pin - interrupt enabled polling

  // load custom 8bit Fonts created with fontconvert
  //#include "FreeMonoBold20pt8b.h"
  //#include "FreeMonoBold18pt8b.h"
  #include "FreeMonoBold8pt8b.h"
  #include "FreeMonoBold10pt8b.h"
  #include "FreeMonoBold12pt8b.h"
  #include "FreeMono10pt8b.h"
  #include "FreeMono12pt8b.h"
  #include "FreeMonoBold14pt8b.h"
  #include "FreeMono14pt8b.h"
  #include "FreeMonoBold16pt8b.h"

//TODO: do we need thes 7bit Fonts or just use our custom 8bit fonts only?
//see also platformio.ini -D 
//the predefined loaded 7bit fonts do not use much flash memory
// see /home/hgode/git/cyd_platformio/cyd_tft_display_test/.pio/libdeps/esp32-2432S028Rv3/TFT_eSPI/Fonts/GFXFF/gfxfont.h
// disabled 7bit font loading by undefined LOAD_ADAFRUIT_GFX_7BIT
// disabled by ;-D GFXFF_LOAD_FONTS
/*
#ifndef LOAD_GFXFF
#define LOAD_GFXFF
#endif
*/
/*
undefined in platformio.ini to free up space
;	-D LOAD_GLCD
; -D GFXFF_LOAD_FONTS //do not load default fonts (7bit only)
	-D LOAD_GFXFF
;	-D SMOOTH_FONT
*/
#ifdef LOAD_GFXFF // Only include the fonts if LOAD_GFXFF is defined in User_Setup.h

    // Use these when printing or drawing text in GLCD and high rendering speed fonts
    #define GFXFF 1
/*
    #define GLCD  0
    #define FONT2 2
    #define FONT4 4
    #define FONT6 6
    #define FONT7 7
    #define FONT8 8
    #define FF7 &FreeMonoBold18pt7b
    #define FF1 &FreeMonoBold14pt8b
    #define sFF7 "Mono bold 18"
*/    
    #define FF08b &FreeMonoBold8pt8b
    #define FF10b &FreeMonoBold10pt8b
    #define FF10  &FreeMono10pt8b
    #define FF12b &FreeMonoBold12pt8b
    #define FF12  &FreeMono12pt8b
    #define FF14b &FreeMonoBold14pt8b
    #define FF14n &FreeMono14pt8b
    #define FF16b &FreeMonoBold16pt8b
#else

  typedef struct { // Data stored PER GLYPH
    uint32_t bitmapOffset;     // Pointer into GFXfont->bitmap
    uint8_t  width, height;    // Bitmap dimensions in pixels
    uint8_t  xAdvance;         // Distance to advance cursor (x axis)
    int8_t   xOffset, yOffset; // Dist from cursor pos to UL corner
  } GFXglyph;

  typedef struct { // Data stored for FONT AS A WHOLE:
    uint8_t  *bitmap;      // Glyph bitmaps, concatenated
    GFXglyph *glyph;       // Glyph array
    uint16_t  first, last; // ASCII extents
    uint8_t   yAdvance;    // Newline distance (y axis)
  } GFXfont;

  #define FF08b &FreeMonoBold8pt8b
  #define FF10b &FreeMonoBold10pt8b
  #define FF10  &FreeMono10pt8b
  #define FF12b &FreeMonoBold12pt8b
  #define FF12  &FreeMono12pt8b
  #define FF14b &FreeMonoBold14pt8b
  #define FF14n &FreeMono14pt8b
  #define FF16b &FreeMonoBold16pt8b

#endif

/*
VLW fonts in SPIFFS
FreeMono10.vlw
FreeMono12.vlw
FreeMono14.vlw
FreeMono16.vlw
FreeMono18.vlw
FreeMono20.vlw
FreeMono8.vlw
FreeMonoBold10.vlw
FreeMonoBold12.vlw
FreeMonoBold14.vlw
FreeMonoBold16.vlw
FreeMonoBold18.vlw
FreeMonoBold20.vlw
FreeMonoBold8.vlw

IBMPlexMono10.vlw
IBMPlexMono12.vlw
IBMPlexMono14.vlw
IBMPlexMono16.vlw
IBMPlexMono18.vlw
IBMPlexMono20.vlw
IBMPlexMono24.vlw
IBMPlexMono8.vlw

IBMPlexMonoBold8.vlw
IBMPlexMonoBold10.vlw
IBMPlexMonoBold12.vlw
IBMPlexMonoBold14.vlw
IBMPlexMonoBold16.vlw
IBMPlexMonoBold18.vlw
IBMPlexMonoBold20.vlw
IBMPlexMonoBold24.vlw
*/

const char *ssid="Horst1";
const char *passwd = "1234567890123";

String myText1=""; //Aussen
String myText2=""; //Schlaf
String myText3=""; //Wohnz.
String myText4=""; //Terrasse
String myText5=""; //Andreas
String myText6=""; //Bad
String myClockText="clock";
String myIPText="ip";

String tempStrings[]={"myText1","myText2","myText3","myText4","myText5","myText6"};

int currentRow=0;
int currentScreen=0;

/*
/// @brief Draw String with spcified vlw font to load from SPIFFS
/// @param txt text to draw
/// @param poX position x of upper left 
/// @param poY position y upper left
/// @param fontName vlw font name file without extension
/// @return 
int16_t drawString(const char *txt , int32_t poX, int32_t poY, char *fontName){
  std::stringstream ss;
  ss << "/" << fontName << ".vlw";
  std::string vlwName=ss.str();
  if (SPIFFS.begin(true)) {
    
    if (SPIFFS.exists(vlwName.c_str()) == false){ 
      Serial.print("\nfont_missing\n");
    }
    else{
      tft.loadFont( fontName);  // Load font from file system no .vlw extension, supports flash and SPIFFS
      if (tft.fontLoaded)
        Serial.print("\nFont loaded\n");
      else
        Serial.print("\nFont NOT loaded\n");
    }
  }else{
    Serial.print("\nSPIFFS failed\n");
  }
  tft.loadFont(fontName, SPIFFS);
  if (tft.fontLoaded){
    Serial.print("\nFont loaded\n");
  }
  else{
    Serial.print("\nFont NOT loaded\n");
  }
  int16_t width =  tft.drawString(txt, poX, poY);
  return width;
}
*/

// read position of XPT digitizer and corresponding TFT position
void xptPosition (uint16_t *xptX, uint16_t *xptY, uint8_t *xptZ, uint16_t *tftX, uint16_t *tftY) {
  uint16_t x, y; uint8_t z;  // XPT
  uint16_t tx, ty;           // TFT

  float xx = (XPT2046_XMAX - XPT2046_XMIN); // width XPT-Points
  float yy = (XPT2046_YMAX - XPT2046_YMIN); // height XPT-Points

  xpt.readData(&x, &y, &z);

  // calc position for TFT display from digitizer position
  tx = (x / xx * TFT_HEIGHT) - (XPT2046_XMIN / xx * TFT_HEIGHT); // TFT_HEIGHT=320
  ty = (y / yy * TFT_WIDTH) - (XPT2046_YMIN / yy * TFT_WIDTH);   // TFT_WIDTH=240

  // avoid invalid values
  if (tx < 0) tx = 0;
  if (ty < 0) ty = 0;
  if (tx > TFT_HEIGHT-1) tx = TFT_HEIGHT-1;
  if (ty > TFT_WIDTH-1) ty = TFT_WIDTH-1;

	*xptX = x;
  *xptY = y;
  *xptZ = z;
  *tftX = tx;
  *tftY = ty;
}

void printMsg(String msg){
    Log.infoln("printMsg: '%s'", msg.c_str());
  tft.drawString(msg, 10, 10 + currentRow * 30, GFXFF);// Print the string name of the font
  currentRow++;
  if (currentRow>6)
    currentRow=0;
  //tft.setCursor(0,15);
  //tft.print(msg);
//  tft.println(42);
}

void printMsg(String msg, int line){
    Log.infoln("printMsg: '%s' : msg");
  tft.drawString(msg, 10, 10 + line * 30, GFXFF);// Print the string name of the font
  //tft.setCursor(0,15);
  //tft.print(msg);
//  tft.println(42);
}

void setFontNormal(){
  tft.setFreeFont(FF16b); // &FreeMonoBold16pt8b);
}
void setFontMedium(){
  tft.setFreeFont(&FreeMonoBold10pt8b);
}
void setFont12(){
  tft.setFreeFont(&FreeMonoBold12pt8b);
}
void setFontBold14(){
  tft.setFreeFont(&FreeMonoBold14pt8b);
}
void setFont14(){
  tft.setFreeFont(&FreeMono14pt8b);
}
void setFont10(){
  tft.setFreeFont(FF10);
}

void setFontSmall(){
  tft.setFreeFont(&FreeMonoBold8pt8b);
}

void updateScreen1Line(int line){

  tft.setFreeFont(&FreeMonoBold16pt8b);
  tft.drawString(tempStrings[line], 10, 10 + line * 30, GFXFF);// Print the string name of the font
}

void updateClockLine(){

  setFontSmall();
  int i=7;
  tft.drawString(myIPText, 10, 10 + i * 30, GFXFF);// Print the string name of the font
  
  tft.drawString(myClockText, 160, 10 + i * 30, GFXFF);// Print the string name of the font

}

void drawFooter(){
  setFontSmall();
  int i=7;
  tft.drawRect(10, 10+i*30, 240-10, 30,TFT_BLACK); //clear background
//  char *fName=(char *)"FreeMono12";
//  drawString(myIPText.c_str(), 10, 10 + i * 30, fName);
//  drawString(myClockText.c_str(), 160, 10 + i * 30, fName);
  tft.drawString(myIPText, 10, 10 + i * 30, GFXFF);// Print the string name of the font
  tft.drawString(myClockText, 160, 10 + i * 30, GFXFF);// Print the string name of the font
}

void drawScreen0(){
//  if (currentScreen==0)
//    return;
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);

  int xOffset=0;
  int yOffset=0;
  int linespace=30;
  int linenumber=0;
  tft.setFreeFont(&FreeMonoBold16pt8b);
  for (int i=0;i<6;i++){
    tft.drawString(tempStrings[i], 10, 10 + i * 30, GFXFF);// Print the string name of the font
  }
  drawFooter();
  currentScreen=0;
}

void drawDimOptions(int16_t iLine, int16_t iLineSpace, int16_t iOffsetY){
  Log.infoln("drawDimOptions...");

  int16_t xPositions[4]={100, 130, 160, 190};
  int dimValues[4]={40,60,80,100};

  circle1.initCircle(&tft, xPositions[0],iLine*iLineSpace+iOffsetY+iLineSpace/2, 14, TFT_BLUE, TFT_WHITE, TFT_WHITE);
  circle1.drawCircle(dimValues[0]);

  circle2.initCircle(&tft, xPositions[1],iLine*iLineSpace+iOffsetY+iLineSpace/2, 14, TFT_BLUE, TFT_WHITE, TFT_WHITE);
  circle2.drawCircle(dimValues[1]);

  circle3.initCircle(&tft, xPositions[2],iLine*iLineSpace+iOffsetY+iLineSpace/2, 14, TFT_BLUE, TFT_WHITE, TFT_WHITE);
  //circle3.setState(true);
  circle3.drawCircle(dimValues[2]);

  circle4.initCircle(&tft, xPositions[3],iLine*iLineSpace+iOffsetY+iLineSpace/2, 14, TFT_BLUE, TFT_WHITE, TFT_WHITE);
  circle4.drawCircle(dimValues[3]);

  int dim=dim;

  circles[0]=circle1;
  circles[1]=circle2;
  circles[2]=circle3;
  circles[3]=circle4;

  if(circle1.getValue()==shellyrgbw2_terasse2DimValue)
    circle1.setState(true);
  if(circle2.getValue()==shellyrgbw2_terasse2DimValue)
    circle2.setState(true);
  if(circle3.getValue()==shellyrgbw2_terasse2DimValue)
    circle3.setState(true);
  if(circle4.getValue()==shellyrgbw2_terasse2DimValue)
    circle4.setState(true);

  for(int i=0;i++;i<4){
    Log.infoln ("###### circles %i value = %i", i, circles[i].getValue());
  }
  
/*
  for(int c=0; c++; c<4){
    circles[c].initCircle(&tft, xPositions[c],iLine*iLineSpace+iOffsetY+iLineSpace/2, 14, TFT_BLUE, TFT_WHITE, TFT_WHITE);
    circles[c].drawCircle(dimValues[c]);
    circles[c].setState(false);
    if(shellyrgbw2_terasse2DimValue == dimValues[c])
      circles[c].setState(true);
  }
*/
    // mqttGenericBridge/shellyrgbw2_terasse2/state
    // mqttGenericBridge/shellyrgbw2_terasse2/white
    // set shellyrgbw2_terasse2 off
    // set shellyrgbw2_terasse2 on

}

bool dimHitTest(uint16_t x, uint16_t y){
  bool flag=false;
  int dimValues[4]={40,60,80,100};
  Log.infoln("dimHitTest");

  circle1.setState(false);
  circle2.setState(false);
  circle3.setState(false);
  circle4.setState(false);

  if (circle1.contains(x,y)){
    circle1.setState(true);
    fhemSendCustomCMD("shellyrgbw2_terasse2", "dim040");
    flag=true;
  }
  else if (circle2.contains(x,y)){
    circle2.setState(true);
    fhemSendCustomCMD("shellyrgbw2_terasse2", "dim060");
    flag=true;
  }
  else if (circle3.contains(x,y)){
    circle3.setState(true);
    fhemSendCustomCMD("shellyrgbw2_terasse2", "dim080");
    flag=true;
  }
  else if (circle4.contains(x,y)){
    flag=true;
    fhemSendCustomCMD("shellyrgbw2_terasse2", "dim100");
    circle4.setState(true);
  }

  
  return flag;
}

void drawScreen1(){
  int iLine=0, iLineSpace=40, iOffsetY=12;
//  if (currentScreen==1)
//    return;
  tft.fillScreen(TFT_BLACK);
  setFontNormal();
  tft.setTextColor(TFT_WHITE);

//  tft.setCursor(10, 30);
//  tft.print("Terrasse 1");
  tft.drawString("Terasse 1", 10, iLine*iLineSpace+iOffsetY);
//  toggle_switch tSwitch;
  tSwitch.initSwitch(&tft, 260, iLine*iLineSpace+iOffsetY, 50, 20, TFT_WHITE, TFT_WHITE, TFT_BLUE);
  tSwitch.setFHEMdevice("shelly1_Terasse");
  tSwitch.setState(stateLichtTerasse1);
  tSwitch.drawButton(stateLichtTerasse1);

  //TODO: add buttons for dim 25, 50, 75, 100
  iLine++;
//  tft.setCursor(10, 30+30);
//  tft.print("Terrasse 2");
  //x and y are top left of text corner
  tft.drawString("T.2", 10, iLine*iLineSpace+iOffsetY);

  drawDimOptions(iLine, iLineSpace, iOffsetY);

  tSwitch2.initSwitch(&tft, 260, iLine*iLineSpace+iOffsetY, 50, 20, TFT_WHITE, TFT_WHITE, TFT_BLUE);
  tSwitch2.setFHEMdevice("shellyrgbw2_terasse2"); //("shellyrgbw2_terasse2");
  // we dont use shelly mqtt interface to publish, shellyRGBW_off, shellyRGBW_on and shellyRGBW_setTopic
  tSwitch2.setState(stateLichtTerasse2);
  tSwitch2.drawButton(stateLichtTerasse2);
  tSwitch2.setFhemOnCmd("dim100");

iLine++;
  tft.drawString("Vitrine", 10, iLine*iLineSpace+iOffsetY);
  tSwitch3.initSwitch(&tft, 260, iLine*iLineSpace+iOffsetY, 50, 20, TFT_WHITE, TFT_WHITE, TFT_BLUE);
  tSwitch3.setFHEMdevice("lichtvitrine");
  tSwitch3.setState(stateLichtVitrine);
  tSwitch3.drawButton(stateLichtVitrine);

iLine++;
//  setFontSmall();
  tft.drawString(FensterSchlafzimmer, 10, iLine*iLineSpace+iOffsetY);
  if(FensterSchlafzimmer.endsWith("ZU"))
    tft.pushImage(270,iLine*iLineSpace+iOffsetY,30,30,window30green); //draw 16Bit Image from Progmem
  else
    tft.pushImage(270,iLine*iLineSpace+iOffsetY,30,30,window30red); //draw 16Bit Image from Progmem

iLine++;
  tft.drawString(FensterBad, 10, iLine*iLineSpace+iOffsetY);
  if (FensterBad.endsWith("ZU"))
    tft.pushImage(270,iLine*iLineSpace+iOffsetY,30,30,window30green); //draw 16Bit Image from Progmem
  else
    tft.pushImage(270,iLine*iLineSpace+iOffsetY,30,30,window30red); //draw 16Bit Image from Progmem

  //tft.pushImage(x,y,w,h,data) //draw 16Bit Image from Progmem
  drawFooter();
  currentScreen=1;
}

//Benzinpreise
void drawScreen2(){
  if (currentScreen==2)
    return;
  tft.fillScreen(TFT_BLACK);
  setFontBold14();
  tft.setTextColor(TFT_WHITE);
  int iLine=0, iLineSpace=15, iOffsetY=12;

/*
line 
0  0 Name       0
1   1 strasse   1
2   2 preis     2
3
4  0 Name       3
5   1 strasse   4
6   2 preis     5
7
8  0 Name       6
9  1 strasse    7
10  2 preis     8

*/
  for (int z=0; z<MAX_BENZIN_PREISE; z++){
    //for z=0 or 3 use yellow bold, else use white normal
    if(z==0 || z==3 || z==6){
      setFontBold14();
      tft.setTextColor(TFT_YELLOW);
    }
    else{
      setFont10();
      tft.setTextColor(TFT_WHITE);
    }
    tft.drawString(benzintexte[z].c_str(), 10, iLine*iLineSpace+iOffsetY);
    iLine++;
    //add one more line before new block
    if(z==0 || z==3 || z==6){
      iLine++;
    } 
  }
  tft.setTextColor(TFT_WHITE);
  setFontNormal();
  drawFooter();
  currentScreen=2;
}

void updateStromLine(String newStr, int line){
    int iLine=0, iLineSpace=30, iOffsetY=12;
    iLine=line;
    setFontNormal();
    tft.setTextColor(TFT_YELLOW);
    tft.setTextPadding(150);
    tft.drawString(newStr, 170, iLine*iLineSpace+iOffsetY);
    tft.setTextColor(TFT_WHITE);
    drawFooter();
}

//STROM  Wasser
void drawScreen3(){
  if (currentScreen==3)
    return;
  tft.fillScreen(TFT_BLACK);
  setFontNormal();
  tft.setTextColor(TFT_WHITE);
  int iLine=0, iLineSpace=30, iOffsetY=12;

  tft.drawString("Aktuell: ", 10, iLine*iLineSpace+iOffsetY);
  iLine++;
  tft.drawString("Heute: ", 10, iLine*iLineSpace+iOffsetY);
  iLine++;
  tft.drawString("Gestern: ", 10, iLine*iLineSpace+iOffsetY);

//   tft.drawRightString("Hello, World!", 240, 20, 2); // Draw string aligned to the right at x=240, y=20 with font type 2
  iLine=0;
  tft.setTextColor(TFT_YELLOW);
  for (int z=0; z<3; z++){
//      tft.drawRightString((char*)stromtexte[z].c_str(),150,iLine*iLineSpace+iOffsetY);
      tft.drawString(stromtexte[z].c_str(), 170, iLine*iLineSpace+iOffsetY);
    iLine++;
  }

  int startLine=++iLine;
  tft.setTextColor(TFT_WHITE);
  tft.drawString("Wasser: ", 10, iLine*iLineSpace+iOffsetY);
  iLine++;
  tft.drawString("Gestern: ", 10, iLine*iLineSpace+iOffsetY);
  iLine=startLine;
  tft.setTextColor(TFT_YELLOW);
  for (int z=0; z<2; z++){
//      tft.drawRightString((char*)stromtexte[z].c_str(),150,iLine*iLineSpace+iOffsetY);
      tft.drawString(wassertexte[z].c_str(), 170, iLine*iLineSpace+iOffsetY);
    iLine++;
  }


  tft.setTextColor(TFT_WHITE);
  drawFooter();
  currentScreen=3;
}

void drawScreen4(){
  //GFXfont *f;
  if (currentScreen==4)
    return;
  tft.fillScreen(TFT_BLACK);
  setFont12();
  tft.setTextColor(TFT_WHITE);
  uint16_t buttonH=28;
  button1.initButton(&tft, 12, 12, 120, 24, 0xC5F7, 0x1B9B, TFT_WHITE);
  button1.drawButton("Hell 1");

  button2.initButton(&tft, 12, 12+buttonH*1+2, 120, 24, 0xC5F7, 0x1B9B, TFT_WHITE);
  button2.drawButton("Hell 2");

  button3.initButton(&tft, 12, 12+buttonH*2+2, 120, 24, 0xC5F7, 0x1B9B, TFT_WHITE);
  button3.drawButton("Hell 3");
  button4.initButton(&tft, 12, 12+buttonH*3+2, 120, 24, 0xC5F7, 0x1B9B, TFT_WHITE);
  button4.drawButton("Hell 4");

  // tft, x1, y1 , x2, y2
  ProgressBar bar(tft, 12, 12+buttonH*4+2, 120, 24);
  bar.draw();
  bar.setProgressPercentage(50.0);

//  text_value tValue(tft, 12, 180, 80, 30, "TEST", 35.0, TFT_BLACK, TFT_WHITE, FF14n, FF14b);
//  tValue.drawText();
  text_TempHumi thValue(tft, 12, 180, 80, 30, "TEST", 35.0, 55, TFT_BLACK, TFT_WHITE, FF10, FF14b);
  thValue.drawText();

  meterRing ringM=meterRing(&tft, FF12b);
  ringM.drawRing(24, 0, 40, 170, 10, 40, "°C", (byte)BLUE2RED);

  drawFooter();
  currentScreen=4;
  setFontNormal();
}

/// @brief zigbee screen
void drawScreen5(){
  //GFXfont *f;
  if (currentScreen==5)
    return;
  int iLine=0;
  tft.fillScreen(TFT_BLACK);
  setFont12();
  tft.setTextColor(TFT_WHITE);
  uint16_t buttonH=28;
  
  std::map<string, zigbee_thermo> zbListe = zigbee_thermo::getListe();
  for (auto item : zbListe ){
    string sKey=item.first;
    zigbee_thermo zbx = item.second;
    //TODO add text_TempHumi
    string sTemp=zbx.getTempStr();
    string sHumi=zbx.getHumiStr();
    text_TempHumi tTH=text_TempHumi(tft, 10, iLine, 190, 24, zbx.getText().c_str(), zbx.getTemp(), zbx.getHumi(), 
      TFT_WHITE, TFT_BLACK, FF10, FF14b);
    tTH.drawText();
    iLine+=26;
  }

  drawFooter();
  currentScreen=5;
  setFontNormal();
}

/// @brief process mqtt messages
/// @param topic the topic of the mqtt message
/// @param payload (byte*) the payload of the mqtt message
/// @param length the length of the payload message
void mqttCallback(char *topic, byte *payload, unsigned int length) {
    Log.infoln ("Message arrived on Topic: : %s", topic);
    //Log.infoln (topic);

    String payloadStr;
    for(int i=0;i<length;i++){
        payloadStr += (char)payload[i];
    }

    //Benzin
    bool benzinupdate=false;
    std::string cTopic=topic;
    //char[] of payload(byte*)
    char chPayload[length+1]; 
    for (int a=0; a<length+1; a++){chPayload[a]='\0';}
    strncpy(chPayload, (char*)payload, length);
    //std::string of payload
    std::string cPayload(chPayload);
    
    for (int y=0;y<MAX_BENZIN_PREISE;y++){
      int pos = cTopic.find(benzintopics[y]);
      if(pos > -1){
        benzinupdate=true;
        benzintexte[y]=cPayload;
      }
    }
    if(currentScreen==2 && benzinupdate){
        //force draw
        currentScreen=1;
      drawScreen2();
      return;
    }

    //Strom
    bool stromupdate=false;
    if(cTopic.find("Strom")){
      for (int y=0;y<3;y++){
        int pos = cTopic.find(stromtopics[y]);
        if(pos > -1){
          stromupdate=true;
          std::string padded = utils::padLeft(cPayload, 7, ' ');
          stromtexte[y]=padded;// cPayload;
//          if(currentScreen==3){
//            updateStromLine(padded.c_str(), y);
//          }
        }
      }
      if(currentScreen==3 && stromupdate){
        //force draw
        currentScreen=2;
        drawScreen3();
        return;
      }
    }
    //wasser
    bool wasserupdate=false;
    if(cTopic.find("Wasser")){
      for (int y=0;y<2;y++){
        int pos = cTopic.find(wassertopics[y]);
        if(pos > -1){
          wasserupdate=true;
          std::string padded = utils::padLeft(cPayload, 7, ' ');
          wassertexte[y]=padded;// cPayload;
        }
      }
      if(currentScreen==3 && wasserupdate){
        //force draw
        currentScreen=2;
        drawScreen3();
        return;
      }
    }

    Log.infoln("mqttcallback: : %s", payloadStr.c_str());
//    Serial1.print(msgStr);
//    Serial1.println();

    //assign text lines?
    String topicS="";
    topicS+=topic;

    //zigbee
    if (topicS.indexOf("zigbee")>0){
      //process zigbee comment, temperature, humidity
      //ie mqttGenericBridge/zigbee/zigbee_0xa4c1389ca963dfc0/humidity temperature, comment
      zigbeeType zType = zigbee_thermo::getType(topicS.c_str(), payloadStr.c_str());
      
      string n=zigbee_thermo::getName(cTopic);
      Log.infoln("Zigbee mesg '%s' received, type=%i, name='%s'\n", payloadStr.c_str(), zType, n.c_str());
      //Serial.printf("\nZigbee mesg '%s' received, type=%i, name='%s'\n", msgStr.c_str(), zType, n.c_str());
      zigbee_thermo zb= zb.getItem(n); //zigbee_thermo(n);
      
      switch (zType){
        case temperature:
          zb.setTemp(atof(payloadStr.c_str()));
          break;
        case humidity:
          zb.setHumi(atoi(payloadStr.c_str()));
          break;
        case comment:
          zb.setText(payloadStr.c_str());
          break;
      }
      zb.putItem(n, zb);
      Log.infoln("Zigbee= : %s", zb.dumpList().c_str());
    }

    //shellyRGBW state and Dim
    if(topicS.indexOf("shellyrgbw2_terasse2/white")>0){
      //payloadStr is dim vallue)
      shellyrgbw2_terasse2DimValue=atoi(payloadStr.c_str());
      Log.infoln("lichtTerasse2 DIM value : %s", payloadStr.c_str());
    }
    //TODO: Does nt reflect state of shelly1
    // shellies/shelly1-ABF975/relay/0    lichtterasse1
    //neu: mqttGenericBridge/display1/licht_terasse
    if (topicS.indexOf("licht_terasse")>0){
      Log.infoln("lichtTerasse1 : %s", payloadStr.c_str());
      if (payloadStr.endsWith("off")){
        Log.infoln("lichtTerasse1 ist OFF");
        stateLichtTerasse1=false;
      }else{
        Log.infoln("lichtTerasse1 ist ON");
        stateLichtTerasse1=true;
      }
      try
      {
        /* code */
        tSwitch.setState(stateLichtTerasse1);
      }
      catch(const std::exception& e)
      {
        Log.errorln("tSwitch.setState : %s", e.what());
      }
      
      return;
    }

    // shellies/shellyrgbw2_E4CB31/color/0 Terasse2 RGBW
    if (topicS.indexOf("shellyrgbw2_E4CB31")>0){
      Log.infoln("lichtTerasse2 %s", payloadStr.c_str());
      if (payloadStr.endsWith("off")){
        Log.infoln("lichtTerasse2 ist OFF");
        stateLichtTerasse2=false;
      }else{
        Log.infoln("lichtTerasse2 ist ON");
        stateLichtTerasse2=true;
      }
      try
      {
        /* code */
        tSwitch2.setState(stateLichtTerasse2);
      }
      catch(const std::exception& e)
      {
        Log.errorln("tSwitch2.setState : %s", e.what());
      }
      
      return;
    }

    // mqttGenericBridge/Licht/lichtVitrine
    //neu: mqttGenericBridge/Licht/licht_vitrine
    if (topicS.indexOf("licht_vitrine")>0){
      if (payloadStr.endsWith("off")){
        Log.infoln("lichtVitrine ist OFF");
        stateLichtVitrine=false;
      }else{
        Log.infoln("lichtVitrine ist ON");
        stateLichtVitrine=true;
      }
      try
      {
        /* code */
        tSwitch3.setState(stateLichtVitrine);
      }
      catch(const std::exception& e)
      {
        Log.errorln("tSwitch3.setState : %s", e.what());
      }
      
      return;
    }

    //fenster schlafzimmer: mqttGenericBridge/HM_5F5A68/state
    //fenster Bad: mqttGenericBridge/HM_58AD5B/state
    if (topicS.indexOf("HM_5F5A68") > 0){
      if(payloadStr.endsWith("open")){
        //Fenster ist offen
        FensterSchlafzimmer="Schlafz. AUF";
      }
      else{
        //Fenster ist zu
        FensterSchlafzimmer="Schlafz. ZU";
      }
      return;
    }

    //fenster Bad: mqttGenericBridge/HM_58AD5B/state
    if (topicS.indexOf("HM_58AD5B") > 0){
      if(payloadStr.endsWith("open")){
        //Fenster ist offen
        FensterBad="Bad AUF";
      }
      else{
        //Fenster ist zu
        FensterBad="Bad ZU";
      }
      return;
    }

    if(topicS.indexOf( "clock" )>0){
        myClockText=payloadStr;
        myIPText=WiFi.localIP().toString();
        updateClockLine();
    }

    //get last char
//    topicS.toInt();
  if(topicS.indexOf("text")>0){
    char lastChar=topicS[strlen(topic) - 1];
    int tIndex = String(lastChar).toInt();
    //store string in list
    if (tIndex<=6 && tIndex>0){
      tempStrings[tIndex-1]=payloadStr;
      //update text on Screen 1?
    }
    if(currentScreen==0){
      //drawScreen0();
      updateScreen1Line(tIndex-1);
    }
  }
}

WiFiClient wlanclient;
PubSubClient mqttClient(wlanclient);

void connectWiFi(){
    Log.infoln("Connecting to Wifi");

    WiFi.begin(ssid,passwd);

    while(WiFi.status()!=WL_CONNECTED) {
        Log.info (".");
        delay(100);
    }
    Log.info ("Connected to WiFi AP, Got an IP address : %p", WiFi.localIP());
    //Serial.print (WiFi.localIP());

    mqttClient.setServer ("192.168.0.40",1883);
    mqttClient.setCallback(mqttCallback);

    if (mqttClient.connect ("CYD-Client",NULL,NULL))
    {
        Log.infoln ("Connected to MQTT Broker");
    } else {
        Log.info("MQTT Broker connection failed");
        Log.infoln ("mqtt state %i :", mqttClient.state());
        delay(200);
    }
    mqttClient.subscribe("display1/#");
    //mqttClient.subscribe("shellies/shelly1-ABF975/relay/0"); ////licht_terasse1
    mqttClient.subscribe("shellies/shellyrgbw2_E4CB31/color/0"); //shellyrgbw2_terasse2
    //fenster schlafzimmer
    mqttClient.subscribe("mqttGenericBridge/HM_5F5A68/state");
    //fenster bad mqttGenericBridge/HM_58AD5B
    mqttClient.subscribe("mqttGenericBridge/HM_58AD5B/state");
    //shellyrgbw2_E4CB31/color/0 [on|off]
//    mqttClient.subscribe("mqttGenericBridge/BenzinPreise/#");
    // #zigbee devices
    // mqttGenericBridge/zigbee/zigbee_0xa4c1386fbb4a56db temperature, humidity, comment
    mqttClient.subscribe("mqttGenericBridge/zigbee/#");
    mqttClient.subscribe("mqttGenericBridge/Licht/#");
    //licht terasse2 dim and state
    mqttClient.subscribe("mqttGenericBridge/shellyrgbw2_terasse2/white");
}

void mqttSendFHEMcmnd(String cmnd){
  //state in mqtt fhem/licht_terasse1
  bool bRetain = false; //do not reatin cmns, or they will be executed again and again!
  Log.infoln("mqttSendFHEMcmnd : '%s'",cmnd.c_str());
  if (mqttClient.connected()){
    Log.infoln("mqttClient connected send FHEM cmnd");
    mqttClient.publish("fhem/cmnd", cmnd.c_str(), bRetain);
  }
  else{
    bool bRes = mqttClient.connect("cyd");
    if(bRes){
      Log.infoln("mqttClient connected2 send FHEM cmnd");
      mqttClient.publish("fhem/cmnd", cmnd.c_str(), bRetain);
    }else{
      Log.infoln("mqttClient connect failed");
    }
  }
}

void fhemSwitchOnOff(String sDevice, bool OnOff){
  //String msg="set shelly1_Terasse on";
  String sOnOff=OnOff?" on":" off";
  String msg="set " + sDevice + sOnOff;
  Log.infoln("fhemSwitchOnOff : %s", msg.c_str());
  mqttSendFHEMcmnd(msg);
}
    
void fhemSendCustomCMD(String sDevice, String sCMD){
  //String msg="set shelly1_Terasse sCMD";
  String msg="set " + sDevice + " " + sCMD;
  Log.infoln("fhemSendCustomCMD : %s", msg.c_str());
  mqttSendFHEMcmnd(msg);
}
void fhemSendCustomCMDReading(String sDevice, String sCMD){
  //String msg="set shelly1_Terasse sCMD";
  String msg="setreading " + sDevice + " " + sCMD;
  Log.infoln("fhemSendCustomCMD : %s", msg.c_str());
  mqttSendFHEMcmnd(msg);
}
    
int get_LDR(){
  pinMode(LDR_PIN, INPUT);
  analogSetAttenuation(ADC_0db);
  int value=analogRead(LDR_PIN);
  Log.infoln("LDR is : %i", value);
  return value;
}

uint16_t _brightness=50;
int old_millis=millis();

void setup(void) {
  // Start Preferences
  _brightness=utils::loadPrefs();
  utils::set_BL(_brightness);

  Serial.begin (115200);

  Log.begin(LOG_LEVEL, &Serial);
  //Log.begin(LOG_LEVEL_ERROR, &Serial);

  tft.begin();
  
  utils::set_BL(50);

  utils::led(0,25,0,false);

  tft.setRotation(1);

  // Set text colour to white with black background
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  
  tft.fillScreen(TFT_BLACK);            // Clear screen

  //tft.setFreeFont(&FreeMonoBold20pt8b);                 // Select the font
  //tft.setFreeFont(&FreeMonoBold18pt8b);
  tft.setFreeFont(&FreeMonoBold16pt8b);
  
  // Change the text padding to 320 pixels
  tft.setTextPadding(320);


  printMsg("ESP32 MQTT Mon");
  //  tft.setFreeFont(NULL);

  connectWiFi();

  ArduinoOTA.begin();

  mySpi.begin(XPT2046_CLK, XPT2046_MISO, XPT2046_MOSI, XPT2046_CS);
  xpt.begin(mySpi);
  xpt.setRotation(1);

  currentScreen=0;
  drawScreen0();
  old_millis=millis();

}

unsigned long lastMillis=millis();
//UNUSED bool terasse1_last_state=false;
//UNUSED bool terasse1_curr_state=false;
const int DEBOUNCE_DELAY = 500;
unsigned long lastDebounceTime = 0;

bool toggleSwitch(toggle_switch* tsw){
  if (tsw == nullptr)
    return false;
  //only toggle if time elapsed...
  bool currState=tsw->getState();

  //TODO rewrite serial.print to Log.info...etc  
  Log.info("\ntoggleSwitch: state=%i" CR, currState);
  //Serial.printf("\ntoggleSwitch: state=%i\n", currState);

  if((millis()-lastDebounceTime)> DEBOUNCE_DELAY){
    Log.infoln("toggleSwitch: time OK : %i", lastDebounceTime);
//    Serial.printf("\ntoggleSwitch: time OK: %i\n", lastDebounceTime);
    lastDebounceTime=millis();
    bool newState = tsw->toggle();
    if(newState){
      //special handling of RGB device on with dim100
      if(tsw->getFhemOnCmd() != "on"){
        fhemSendCustomCMD(tsw->getFHEMdevice(), tsw->getFhemOnCmd());
      }else{
        fhemSwitchOnOff(tsw->getFHEMdevice(), true);
      }
    }
    else
    {
      fhemSwitchOnOff(tsw->getFHEMdevice(), false);
    } 
  }
  else{
    Log.infoln("toggleSwitch: time not OK! : %i",lastDebounceTime);
    //Serial.printf("\ntoggleSwitch: time not OK!: %i\n", lastDebounceTime);
  }
  return currState;

}

//an array of drawScreen functions
void (*draw_screen[])(void) = {
  drawScreen0,
  drawScreen1,
  drawScreen2,
  drawScreen3,
  drawScreen4,
  drawScreen5
};
const int MAX_SCREEN=6;

int cnt=0;

void loop() {
  if(WiFi.status()!=WL_CONNECTED){
    mqttClient.disconnect();
    connectWiFi();
  }
  ArduinoOTA.handle();
  mqttClient.loop();
  delay(5);
  cnt+=5;
  if(cnt > 500){
    cnt=0;
//    std::string s=utils::printHeap();
//    Serial.print(s.c_str());
  }
  //get_LDR(); always 6
  if(xpt.touched()){
    old_millis=millis(); //reset idle switch
    // get position for XPT digitizer and TFT
    xptPosition (&xptX, &xptY, &xptZ, &tftX, &tftY);
    Log.infoln("currenScreen= : %i", currentScreen);
    //Serial.printf("currenScreen=%i\n", currentScreen);
    if(currentScreen==1){
        if (tSwitch.contains(tftX, tftY)){
          Log.infoln("Toggle Switch hit");
          toggleSwitch(&tSwitch);          
        }
        if (tSwitch2.contains(tftX, tftY)){
          Log.infoln("Toggle Switch2 hit");
          toggleSwitch(&tSwitch2);          
        }
        //RGB LED shelly rgbw Terasse2
        if (tSwitch3.contains(tftX, tftY)){
          Log.infoln("Toggle Switch3 hit");
          toggleSwitch(&tSwitch3);          
        }
        if (dimHitTest(tftX, tftY)){
          Log.infoln("Dim opion hit");
          if(currentScreen==1){
            drawScreen1();
          }
        }
    }
    if(currentScreen==4){
      if(button1.contains(tftX,tftY)){
        Log.infoln("Button1 hit");
        utils::set_BL(25);
      }
      if(button2.contains(tftX,tftY)){
        Log.infoln("Button2 hit");
        utils::set_BL(50);
      }
      if(button3.contains(tftX,tftY)){
        Log.infoln("Button2 hit");
        utils::set_BL(75);
      }
      if(button4.contains(tftX,tftY)){
        Log.infoln("Button2 hit");
        utils::set_BL(100);
      }
    }
    if(tftY>210)
    {
      if((millis()-lastDebounceTime)> DEBOUNCE_DELAY){
        lastDebounceTime=millis();

        int i=currentScreen; // is 1 or 2
        if (tftX>TFT_WIDTH/2) //go right
        {
          i++;
          if(i > MAX_SCREEN-1){  // number of elements
            i--;
          }
        }else{  // go left
          i--;
          if (i < 0)
            i=0;
        }
        Log.infoln("screen switch to : %i", i);
        //Serial.printf("\nscreen switch to %i\n",i);
        (*draw_screen[i])();  // screens 1 to x, i is 0 to x-1
      }
  }
  Log.verboseln("touch at %i / %i with pressure %i", tftX, tftY,xptZ); 
  }

#ifndef myDEBUG
  //go to sleep after 30 seconds
  if(millis() >= old_millis + 30000){
    enter_deep_sleep();
  }
#endif
}
