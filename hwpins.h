#ifndef HWPINS_H_
#define HWPINS_H_

// --- Arduino Pin Definitions ---
// LDR Sensors (Analog)
#define DETECT_WEST     (A0)
#define DETECT_EAST     (A1)

// Streetlights (Digital LEDs)
#define LIGHT_WEST      (4)
#define LIGHT_EAST      (5)

// Servo Motors (PWM)
#define SERVO_WEST      (6)
#define SERVO_EAST      (7)

// LCD HD44780 Pins
#define RS              (8)
#define EN              (9)
#define D4              (10)
#define D5              (11)
#define D6              (12)
#define D7              (13)

// --- System Thresholds & Constants ---
#define MAX_ADC_READING   (1023.0)
#define ADC_REF_VOLTAGE   (5.0)
#define REF_RESISTANCE    (5000.0)
#define LUX_CALC_SCALAR   (889985.88)
#define LUX_CALC_EXPONENT (-1.16552)

#define NIGHT_THRESHOLD   (200)
#define DAY_THRESHOLD     (500)

// Servo limits based on ServoTimer2.h
#define SERVO_0           (750)   // Contracted
#define SERVO_180         (2250)  // Expanded

#define BUTTON            (2)     /* Input-Active-High - Button Pin - Edge LOW */

#endif /* HWPINS_H_ */
