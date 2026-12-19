/*
----------------------------------------------------------------------
File        : GUITouch.Conf.h
Purpose     : Configures touch screen module
----------------------------------------------------------------------
*/


#ifndef GUITOUCH_CONF_H
#define GUITOUCH_CONF_H

#define GUI_TOUCH_AD_TOP     100   
#define GUI_TOUCH_AD_BOTTOM  4000
#define GUI_TOUCH_AD_LEFT    360   
#define GUI_TOUCH_AD_RIGHT   3960
    
/*
 * Keep landscape ADS7843 axis swap (proven working on this panel).
 * Portrait UI converts 800x480 -> 480x800 in LCD_TouchTestPoll / PID hook.
 */
#define GUI_TOUCH_SWAP_XY    1
#define GUI_TOUCH_MIRROR_X   0
#define GUI_TOUCH_MIRROR_Y   0

#endif /* GUITOUCH_CONF_H */
