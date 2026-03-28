/* 1. MUST BE THE VERY FIRST LINE */
#include "ee.h"

#include "Arduino.h"
#include <math.h>
#include "hwpins.h"
#include "ServoTimer2.h"
#include "LiquidCrystal.h"
#include "lcd.h"

extern "C" {
DeclareTask(DetectTask); DeclareTask(ControlTask); DeclareTask(DisplayTask);
DeclareResource(SystemData);

ServoTimer2 westServo; ServoTimer2 eastServo;
LiquidCrystal lcd(RS, EN, D4, D5, D6, D7);

static float westLuxGlobal = 0.0, eastLuxGlobal = 0.0, averageLux = 0.0;
static bool isNight = false, isShadeExpanded = false, isClockNight = false;

/* VOLATILE: Ensures the DisplayTask sees the change immediately */
static volatile bool systemPaused = false;
static volatile int hours = 18, minutes = 30, seconds = 0;

float calculateLux(int pin) {
    int raw = analogRead(pin);
    if (raw <= 0) raw = 1;
    if (raw >= MAX_ADC_READING) raw = MAX_ADC_READING - 1;
    float v = (float)raw / MAX_ADC_READING * ADC_REF_VOLTAGE;
    if (v <= 0.0) return 999.0;
    float ldrV = ADC_REF_VOLTAGE - v;
    float r = (ldrV / v) * REF_RESISTANCE;
    float lux = LUX_CALC_SCALAR * pow(r, LUX_CALC_EXPONENT);
    if (lux < 1.0) return 1.0;
    if (lux > 999.0) return 999.0;
    return lux;
}

/* =========================================================
 * THE BUTTON ISR
 * This must match the name in your .oil file exactly.
 * ========================================================= */
ISR(ButtonISR) {
    static int last_press_time = -1;

    /* Simple debounce: only allow one toggle per clock second */
    if (seconds != last_press_time) {
        systemPaused = !systemPaused;
        last_press_time = seconds;
    }
}

TASK(DetectTask) {
    float w = calculateLux(DETECT_WEST);
    float e = calculateLux(DETECT_EAST);
    GetResource(SystemData);
    westLuxGlobal = w; eastLuxGlobal = e; averageLux = (w + e) / 2.0;
    ReleaseResource(SystemData);
    TerminateTask();
}

TASK(ControlTask) {
    GetResource(SystemData);
    bool p = systemPaused;
    if (p) {
        ReleaseResource(SystemData);
        TerminateTask();
        return;
    }

    isNight = (averageLux <= NIGHT_THRESHOLD) || isClockNight;
    isShadeExpanded = (averageLux >= DAY_THRESHOLD);
    bool n = isNight, s = isShadeExpanded;
    ReleaseResource(SystemData);

    digitalWrite(LIGHT_WEST, n ? HIGH : LOW);
    digitalWrite(LIGHT_EAST, n ? HIGH : LOW);

    if (s) { westServo.write(SERVO_180); eastServo.write(SERVO_180); }
    else { westServo.write(SERVO_0); eastServo.write(SERVO_0); }
    TerminateTask();
}

TASK(DisplayTask) {
    GetResource(SystemData);
    seconds++;
    if (seconds >= 60) { seconds = 0; minutes++; if (minutes >= 60) { minutes = 0; hours++; if (hours >= 24) hours = 0; } }

    isClockNight = ((hours > 18 || (hours == 18 && minutes >= 30)) || (hours < 7) || (hours == 7 && minutes < 30));

    float dw = westLuxGlobal, de = eastLuxGlobal, da = averageLux;
    bool n = isNight, s = isShadeExpanded, p = systemPaused;
    ReleaseResource(SystemData);

    /* Line 0: Multi-Lux */
    lcd.setCursor(0, 0);
    char buf[21];
    sprintf(buf, "LUX:%-3dW %-3dA %-3dE ", (int)dw, (int)da, (int)de);
    lcd.print(buf);

    /* Line 1: Shade */
    lcd.setCursor(0, 1);
    lcd.print("Shade: "); lcd.print(s ? "EXPANDED  " : "CONTRACTED");

    /* Line 2: Light */
    lcd.setCursor(0, 2);
    lcd.print("Light: "); lcd.print(n ? "ON " : "OFF");

    /* Line 3: THE PAUSE CHECK */
    lcd.setCursor(0, 3);
    if (p == true) {
        lcd.print("**SYSTEM PAUSED** ");
    } else {
        lcd.print("Clk: "); if (hours < 10) lcd.print("0"); lcd.print(hours); lcd.print(":");
        if (minutes < 10) lcd.print("0"); lcd.print(minutes); lcd.print(":");
        if (seconds < 10) lcd.print("0"); lcd.print(seconds);
        lcd.print(" "); lcd.write(char(CUSTOMCHAR1)); lcd.print("  ");
    }
    TerminateTask();
}
}
