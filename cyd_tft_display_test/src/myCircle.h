//myCircle.h
#include <Arduino.h>
#include <TFT_eSPI.h>

/// @brief Draw a circle at top left x,y with radius r
class myCircle{
    private:
        TFT_eSPI *_gfx;
        bool _state;
        int16_t  _x, _y; // Coordinates of top-left corner of circle
        // _x _y are _r to left and top
        uint16_t _r;   // radius
        uint16_t _outlinecolor, _fillcolor, _forecolor;
        bool  currstate; // Circle states
        int _value=100;

    public:
        //default constructor
        myCircle(void);
        //added value arg
        void initCircle(TFT_eSPI *gfx, 
                    int16_t x, int16_t y, 
                    uint16_t r, 
                    uint16_t outline, 
                    uint16_t fill, 
                    uint16_t forecolor,
                    int value);
        void drawCircle(int);
        bool     contains(int16_t x, int16_t y);
        bool getState(){ return _state;};
        void setState(bool);
        void setValue(int v){_value = v;};
        int getValue(){return _value;};
};