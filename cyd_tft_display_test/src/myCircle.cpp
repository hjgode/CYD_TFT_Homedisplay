//myCircle.cpp
#include "myCircle.h"
#include <ArduinoLog.h>

myCircle::myCircle()
{
    _gfx={};
    _state=false;
    _x=0; _y=0;
    _r=10;
    _outlinecolor=TFT_WHITE;
    _fillcolor=TFT_BLUE;
    _forecolor=TFT_WHITE;
    currstate=false;
};

void myCircle::setState(bool b){
  _state=b;
}

// example
// initCircle(tft, 28, 36, r)
void myCircle::initCircle(TFT_eSPI *tft, int16_t x, int16_t y, 
                      uint16_t r, 
                      uint16_t outline = 0xC5F7, 
                      uint16_t fill = 0x1B9B, 
                      uint16_t forecolor = 0xFFFF,
                      int value = 0){
        _gfx=tft;
        _x=x-r; // x and y are r away from center  
        _y=y-r;
        _r=r;
        _outlinecolor=outline;
        _fillcolor=fill;
        _forecolor=forecolor;
        _value=value;

}

bool myCircle::contains(int16_t x, int16_t y){
    //width and height is _r*2
    uint16_t w=2*_r, h=2*_r;
  uint16_t xTest=(x >= _x) && (x < (_x + w));
  uint16_t yTest=(y >= _y) && (y < (_y + h));
  bool bcontains=false;
  if (xTest>0 && yTest>0){
    bcontains=true;
  }
  else{
    bcontains=false;
  }
  _state=bcontains;
  return bcontains;

}

//draw circle and update value of circle
void myCircle::drawCircle(int value){
  Log.infoln("######## drawCircle value=%i, _state=%i", value, _state);
  //_gfx->setFreeFont(NULL);
  //_gfx->setTextFont(1);
  //circle is drawn from center! _x and_y are uppler left corner
  _gfx->drawCircle(_x+_r, _y+_r, _r, _outlinecolor);
  if(_state){
    Log.infoln("+++++++ Drwing inner fillCircle");
    //draw one pixel smaller
    _gfx->fillCircle(_x+_r, _y+_r, _r-2, _fillcolor);
  }
  _value=value;
  /*
  _gfx->fillRoundRect(_x, _y, _w, _h, 6, _fillcolor);
  _gfx->drawRoundRect(_x, _y, _w, _h, 6, _outlinecolor);
  _gfx->setTextColor(_forecolor);
  //_gfx->setTextSize(2);
  //_gfx->setTextDatum(MC_DATUM); //middle center
  //_gfx->drawString(text, 68, 50); //68 = _w/2+_x ; 50 = _y+_h/2
  
  uint16_t tWidth=_gfx->textWidth(text);
  uint16_t tHeight=_gfx->fontHeight();
  uint16_t xTxt, yTxt; // differenz wzischen innen und aussen
  xTxt = (_w-tWidth)/2 + _x;
  yTxt = (_h-tHeight)/2 + _y;
  Log.verbose("\nText width %i\nFont Height %i\n", tWidth, tHeight);
  _gfx->drawString(text, xTxt, yTxt);
  */
}