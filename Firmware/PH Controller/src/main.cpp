// ============================================================================
// PH Controller: the Paddle Helper's ATmega328
// ============================================================================
// Reads a pair of paddles and their buttons, and hands them to the 65C02 as
// three bytes on a GPIO port. The README has the protocol and an example.
//
// The 65C02 asks for each byte with a short low pulse on REQUEST (CA2 or CB2),
// and the byte is on the port within 10 us of the pulse's end:
//
//   1st pulse   paddle X, 0-255
//   2nd pulse   paddle Y, 0-255
//   3rd pulse   the buttons: 1010 yxYX
//                 X, Y (bits 0, 1)  that paddle's button is down
//                 x, y (bits 2, 3)  that paddle is plugged in
//                 1010              always, so a program knows it is in step
//
// A 4th pulse is the 1st of the next set. The port is let go when REQUEST goes
// low and stays low, which is how the BIOS leaves it, or after IDLE_MS with no
// pulse. The next pulse after that is a 1st.
//
// How this shares a port with the BIOS and the keyboard controllers:
//
// - The BIOS holds REQUEST low, and raises it while it reads the joysticks.
//   The shortest low it makes is about 35 us (at 2 MHz), so a low of
//   PULSE_MAX_US or less can only be a program asking for a paddle. Nothing
//   else ever makes this firmware touch the port.
// - The data lines are only ever pulled low, never driven high: a 1 is the
//   line let go, with the pull-up on. A joystick's switch or a keyboard
//   controller on the same port then can't fight this chip.
// - READY (CA1 or CB1) is never driven. On the ACE Board the AB Controller
//   drives that line high all the time, and pulling it low would set the two
//   chips against each other. The answer comes in a fixed time instead, and
//   with no edge on CA1 the BIOS can't take a reading for a key.
// ============================================================================

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>

// The port's eight data lines are PORTD, bit for bit.

#define READY   PB0   // To CA1 or CB1: an input here, never driven
#define REQUEST PB1   // From CA2 or CB2

#define PADDLE_X PC0  // ADC0
#define PADDLE_Y PC1  // ADC1
#define BUTTON_X PC2  // Low when pressed
#define BUTTON_Y PC3
#define PADDLES  (_BV(PADDLE_X) | _BV(PADDLE_Y))

// The longest low on REQUEST that is still a pulse. A program's is 6 cycles,
// 6 us at 1 MHz. See the top of the file for the other end.
#define PULSE_MAX_US 16

// A set left unfinished, or a port not given back, is dropped after this long
#define IDLE_MS 10

// ---- Reading a paddle ------------------------------------------------------
// A paddle is a variable resistor from 5 V to its pin, with 1 nF to ground.
// The pin empties the capacitor, lets it go, and Timer1 counts (at 16 MHz)
// until the analog comparator sees it pass the chip's 1.1 V reference. The
// count is proportional to the resistance: about 4 for each 1k, so 1870 for a
// 470k paddle and 3975 for a 1M one.

// At or below this a paddle reads 0. It covers R2 (1k), the end resistance of a
// worn paddle and the comparator's delay.
#define COUNT_ZERO 16

// What reads 255 until a paddle has shown it goes further. This is the lowest
// full turn a 470k paddle can have, with it, its capacitor and the reference
// all at the low end of their tolerances, so that any 470k paddle reaches 255.
#define COUNT_FULL_MIN 1200

// No paddle, or one past about 2M
#define COUNT_LIMIT 9000
#define COUNT_OPEN  0xFFFF

// A paddle plugged in partway through a reading, or a loose contact, gives a
// count that is far too long. So the first readings of a paddle are dropped,
// and it has gone further than before only once it has stayed there a while.
#define READINGS_DROPPED 3
#define READINGS_FURTHER 32

struct Paddle {
  uint8_t channel;
  uint16_t smooth;   // The count, times 4, smoothed over about 4 readings
  uint16_t held;     // The count the value comes from
  uint16_t full;     // The count that reads 255: the furthest it has turned
  uint16_t further;  // The least it has read since it went past that
  uint8_t past;      // and for how many readings
  uint8_t dropped;   // Readings dropped since it was plugged in
  bool present;
};

static Paddle paddleX = { PADDLE_X, 0, 0, COUNT_FULL_MIN, 0, 0, 0, false };
static Paddle paddleY = { PADDLE_Y, 0, 0, COUNT_FULL_MIN, 0, 0, 0, false };

// What the next set of three will say. One byte each, so the interrupt never
// sees half a change.
static volatile uint8_t valueX = 0;
static volatile uint8_t valueY = 0;
static volatile uint8_t valueButtons = 0xA0;

// ---- The port --------------------------------------------------------------

static volatile uint8_t nextByte = 0;     // Which of the three a pulse asks for
static volatile bool portTaken = false;
static volatile bool restingLow = false;  // REQUEST went low and stayed there

// Every line let go, with its pull-up: what an untouched joystick reads as
static inline void releasePort() {
  DDRD = 0x00;
  PORTD = 0xFF;
  nextByte = 0;
  portTaken = false;
}

// Let every line go before changing any, so none passes through driven high
static inline void putByte(uint8_t value) {
  DDRD = 0x00;
  PORTD = value;
  DDRD = (uint8_t)~value;
}

// REQUEST changed. This is the only interrupt, and nothing in the main loop
// holds it off for more than a microsecond.
ISR(PCINT0_vect) {
  uint8_t start = TCNT2;                  // 0.5 us a count

  if (!(PINB & _BV(REQUEST))) {
    while (!(PINB & _BV(REQUEST))) {
      if ((uint8_t)(TCNT2 - start) > PULSE_MAX_US * 2) {
        restingLow = true;                // The BIOS has the port back
        releasePort();
        return;
      }
    }
  } else if (restingLow) {
    restingLow = false;                   // The end of a long low, not a pulse
    return;
  }
  // A pulse, seen to its end above or already over when this began. Its rising
  // edge isn't another one.
  restingLow = false;
  PCIFR = _BV(PCIF0);

  switch (nextByte) {
    case 0:  putByte(valueX);       nextByte = 1; break;
    case 1:  putByte(valueY);       nextByte = 2; break;
    default: putByte(valueButtons); nextByte = 0; break;
  }
  portTaken = true;
  TCNT0 = 0;                              // Restart the idle time
}

// ----------------------------------------------------------------------------

static uint16_t chargeTime(uint8_t channel) {
  uint16_t start;

  // Empty both capacitors. Both are let go together below, because the paddles
  // share the 1k in their 5 V line: one held at ground would starve the other.
  ADMUX = channel;
  DDRC |= PADDLES;
  _delay_us(20);

  cli();
  TIFR1 = _BV(ICF1);
  DDRC &= (uint8_t)~PADDLES;
  start = TCNT1;
  sei();

  while (!(TIFR1 & _BV(ICF1))) {
    if ((uint16_t)(TCNT1 - start) > COUNT_LIMIT) {
      return COUNT_OPEN;
    }
  }
  return ICR1 - start;
}

static uint8_t readPaddle(Paddle &p) {
  uint16_t count = chargeTime(p.channel);

  if (count == COUNT_OPEN) {
    p.present = false;
    p.dropped = 0;
    return 255;
  }
  if (p.dropped < READINGS_DROPPED) {
    p.dropped++;
    return 255;
  }
  if (!p.present) {
    p.present = true;
    p.smooth = count << 2;
    p.held = count;
  }
  p.smooth += count - (p.smooth >> 2);
  uint16_t smooth = p.smooth >> 2;

  if (smooth <= p.full) {
    p.past = 0;
  } else {
    if (p.past == 0 || smooth < p.further) {
      p.further = smooth;
    }
    if (++p.past == READINGS_FURTHER) {
      p.full = p.further;
      p.past = 0;
    }
  }

  // Follow the paddle only when it has moved by more than half a step, so a
  // paddle at rest doesn't flicker between two values
  uint16_t moved = smooth > p.held ? smooth - p.held : p.held - smooth;
  if (moved > (p.full >> 9)) {
    p.held = smooth;
  }

  // The last 1/64 of the turn reads 255, so the end is always reached
  uint16_t top = p.full - (p.full >> 6);
  if (p.held <= COUNT_ZERO) { return 0; }
  if (p.held >= top) { return 255; }
  return (uint32_t)(p.held - COUNT_ZERO) * 255 / (top - COUNT_ZERO);
}

// A button changes when it has read the same four times, about 4 ms
static uint8_t readButtons() {
  static uint8_t steady = 0;
  static uint8_t last = 0;
  static uint8_t same = 0;

  uint8_t now = (uint8_t)~PINC & (_BV(BUTTON_X) | _BV(BUTTON_Y));
  if (now != last) {
    last = now;
    same = 0;
  } else if (same < 3) {
    same++;
  } else {
    steady = now;
  }
  return steady >> BUTTON_X;
}

int main() {
  releasePort();

  // REQUEST, READY and the pins with nothing on them are inputs with pull-ups
  DDRB = 0x00;
  PORTB = 0x3F;
  DDRC = 0x00;
  PORTC = _BV(BUTTON_X) | _BV(BUTTON_Y) | _BV(PC4) | _BV(PC5);
  DIDR0 = PADDLES;                        // No digital input on the paddles

  TCCR0B = _BV(CS02) | _BV(CS00);         // Idle time: 64 us a count
  TCCR1B = _BV(ICNC1) | _BV(CS10);        // Paddles: 62.5 ns, falling edge
  TCCR2B = _BV(CS21);                     // Pulses and pace: 0.5 us

  // The comparator: 1.1 V on +, the paddle ADMUX picks on -, its output to
  // Timer1's capture. It falls when the paddle passes 1.1 V.
  ADCSRA = 0;
  ADCSRB = _BV(ACME);
  ACSR = _BV(ACBG) | _BV(ACIC);
  _delay_ms(1);                           // The reference takes 70 us to start

  restingLow = !(PINB & _BV(REQUEST));
  PCMSK0 = _BV(PCINT1);
  PCIFR = _BV(PCIF0);
  PCICR = _BV(PCIE0);
  sei();

  for (;;) {
    // One reading of everything each millisecond
    for (uint8_t i = 0; i < 8; i++) {
      TIFR2 = _BV(TOV2);
      while (!(TIFR2 & _BV(TOV2))) { }
    }

    valueX = readPaddle(paddleX);
    valueY = readPaddle(paddleY);
    valueButtons = 0xA0 | readButtons() |
                   (paddleX.present ? 0x04 : 0) | (paddleY.present ? 0x08 : 0);

    cli();
    if (portTaken && TCNT0 >= IDLE_MS * 1000UL / 64) {
      releasePort();
    }
    sei();
  }
}
