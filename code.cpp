/* ERIKA Enterprise. */
#include "ee.h"

/* Arduino SDK. */
#include "Arduino.h"

/* Hardware Pins */
#include "hwpins.h"
#include "ServoTimer2.h"
#include "LiquidCrystal.h"
#include "lcd.h"

extern "C" {

/* External Functions */
extern void serial_print(char const * msg);

/* External Object References */
extern ServoTimer2 westServo;
extern ServoTimer2 eastServo;
extern LiquidCrystal lcd;

/* Local Variables */
boolean   volatile stk_wrong = false;
OsEE_addr volatile old_sp;
AppModeType startupmode;

/* Stack Pointers */
OsEE_addr volatile main_sp;

/* Macro for OSEE Debugging only */
#define OSEE_BREAK_POINT()  do {                                    \
    cli();                                                          \
    serial_print("Test Failed!!!, line:" OSEE_S(__LINE__) " \r\n"); \
    while ( 1 ) {                                                   \
      if (serialEventRun) serialEventRun();                         \
    }                                                               \
  } while ( 0 )


void StartupHook(void)
{
	/* Empty Functions */
}


void idle_hook(void)
{
  uint32_t counter = 0;
  OsEE_addr volatile curr_sp = osEE_get_SP();

  if ( main_sp == 0 ) {
    main_sp = curr_sp;
  } else if ( main_sp != curr_sp ) {
    OSEE_BREAK_POINT();
  }

  cli();
  if (serialEventRun) {
    serialEventRun();
  }
  sei();
  counter++;
}

void setup(void)
{
    /* initialize the digital pins using arduino functions */
    pinMode(BUTTON, INPUT_PULLUP); // Using internal pull-up for cleaner circuit!
    pinMode(DETECT_WEST, INPUT);
    pinMode(DETECT_EAST, INPUT);
    pinMode(LIGHT_WEST, OUTPUT);
    pinMode(LIGHT_EAST, OUTPUT);

    digitalWrite(LIGHT_WEST, LOW);
    digitalWrite(LIGHT_EAST, LOW);

    /* Initialize Servos */
    westServo.attach(SERVO_WEST);
    eastServo.attach(SERVO_EAST);
    westServo.write(SERVO_0);
    eastServo.write(SERVO_0);

    /* Initialize LCD Grid and Custom Char */
    lcd.begin(LCD_COL, LCD_ROW);
    lcd.createChar(CUSTOMCHAR1, mapChar1);
    lcd.clear();

    /* Setup hardware interrupt INT0 */
    EICRA |= (1 << ISC01);    /* Trigger INT0 on falling edge */
    EIMSK |= (1 << INT0);     /* Enable external interrupt INT0 */

    Serial.begin(9600);
    Serial.println("Shade Controller Booting...");

    /* --- THE FIX: DISARM ARDUINO'S TIMER 1 OVERRIDE --- */
    TCCR1A = 0;
}

int main(void)
{
    init();
    setup();

#if defined(USBCON)
    USBDevice.attach();
#endif

    StartOS(OSDEFAULTAPPMODE);      /* OSEE - OSEK init */

    return 0;
}

} /* extern "C" */
