// Runs the real firmware.hex on a simulated ATmega328P (simavr), with the paddles, their 1 nF capacitors, the 1k they
// share and the 65C02's side of the port modeled around it. See the README two folders up.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avr_acomp.h"
#include "avr_ioport.h"
#include "sim_avr.h"
#include "sim_hex.h"

#define MHZ 16
enum { DDRB = 0x24, PORTB = 0x25, DDRC = 0x27, PORTC = 0x28, DDRD = 0x2A, PORTD = 0x2B };

static avr_t *avr;
static avr_irq_t *request, *adc[2];
static double ohms[2], farads = 1e-9, volts[2], supply = 1000;   // ohms < 0: unplugged
static int failures, checks;
static long drivenHigh, readyDriven;

static void check(int ok, const char *what) {
  checks++;
  if (!ok) { failures++; }
  printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
}

// One instruction, and what the capacitors do meanwhile
static void step(void) {
  static uint16_t shown[2] = { 0xFFFF, 0xFFFF };
  avr_cycle_count_t before = avr->cycle;
  int state = avr_run(avr);
  if (state == cpu_Done || state == cpu_Crashed) { printf("FAIL  the firmware crashed\n"); exit(1); }
  double dt = (avr->cycle - before) / (MHZ * 1e6);

  // The paddles' 5 V, after the shared 1k
  double g = 1 / supply, i = 5 / supply;
  for (int p = 0; p < 2; p++) {
    if (ohms[p] >= 0) { double r = ohms[p] + 0.01; g += 1 / r; i += volts[p] / r; }
  }
  double rail = i / g;

  for (int p = 0; p < 2; p++) {
    if (avr->data[DDRC] & (1 << p)) {
      volts[p] *= exp(-dt / (30 * farads));                      // About 30 ohms to ground through the pin
    } else if (ohms[p] >= 0) {
      double r = ohms[p] + (ohms[p] < 1000 ? supply : 0);        // Near zero the 1k is what charges it
      volts[p] += ((ohms[p] < 1000 ? 5 : rail) - volts[p]) * (1 - exp(-dt / (r * farads)));
    }
    uint16_t mv = (uint16_t)(volts[p] * 1000);
    if (mv != shown[p]) { shown[p] = mv; avr_raise_irq(adc[p], mv); }
  }

  if (avr->data[DDRD] & avr->data[PORTD]) { drivenHigh++; }
  if (avr->data[DDRB] & 0x01) { readyDriven++; }
}

static void runUs(double us) {
  avr_cycle_count_t end = avr->cycle + (avr_cycle_count_t)(us * MHZ);
  while (avr->cycle < end) { step(); }
}
// A button is a switch to ground, which beats the pull-up. simavr puts a pull-up back whenever the port is written,
// unless it is told what is outside the pin.
static void press(int x, int y) {
  avr_ioport_external_t outside = { .name = 'C', .mask = 0x0C, .value = (x ? 0 : 0x04) | (y ? 0 : 0x08) };
  avr_ioctl(avr, AVR_IOCTL_IOPORT_SET_EXTERNAL('C'), &outside);
  avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('C'), 2), !x);
  avr_raise_irq(avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('C'), 3), !y);
}
static void setRequest(int level) { avr_raise_irq(request, level); }
static uint8_t port(void) { return (uint8_t)~avr->data[DDRD]; }  // A line let go reads 1
static int released(void) { return avr->data[DDRD] == 0 && avr->data[PORTD] == 0xFF; }

static uint8_t ask(double lowUs, double waitUs) {
  setRequest(0); runUs(lowUs); setRequest(1); runUs(waitUs);
  return port();
}
static int readSet(double cycleUs, uint8_t v[3]) {               // As the 65C02 does it: 6 cycles low, 250 to wait
  for (int i = 0; i < 3; i++) { v[i] = ask(6 * cycleUs, 250 * cycleUs); }
  return (v[2] & 0xF0) == 0xA0;
}
static void backToBios(void) { setRequest(0); runUs(2000); setRequest(1); runUs(300); }
static void turn(double x, double y) { ohms[0] = x; ohms[1] = y; runUs(120000); }

int main(int argc, char **argv) {
  if (argc < 2) { printf("usage: test_paddles firmware.hex\n"); return 2; }
  uint32_t size, start;
  uint8_t *code = read_ihex_file(argv[1], &size, &start);
  if (!code) { return 2; }
  avr = avr_make_mcu_by_name("atmega328p");
  avr_init(avr);
  avr->frequency = MHZ * 1000000;
  avr->log = LOG_ERROR;
  avr_loadcode(avr, code, size, start);
  avr->codeend = avr->flashend;
  request = avr_io_getirq(avr, AVR_IOCTL_IOPORT_GETIRQ('B'), 1);
  adc[0] = avr_io_getirq(avr, AVR_IOCTL_ACOMP_GETIRQ, ACOMP_IRQ_ADC0);
  adc[1] = avr_io_getirq(avr, AVR_IOCTL_ACOMP_GETIRQ, ACOMP_IRQ_ADC0 + 1);
  press(0, 0);
  uint8_t v[3]; char s[200];

  // --- Power on, and the BIOS taking its keyboard lines
  ohms[0] = 470000; ohms[1] = 235000;
  setRequest(1); runUs(50000);
  check(released(), "the port is let go after power-on");
  setRequest(0); runUs(50000);
  check(released(), "and while the BIOS rests with REQUEST low");

  // --- The BIOS reading joysticks: REQUEST high 250 cycles or more, low as briefly as 35 us
  int touched = 0;
  srand(1);
  for (int i = 0; i < 2000; i++) {
    setRequest(1); for (int k = 0; k < 14; k++) { runUs(10 + rand() % 3); touched += !released(); }
    setRequest(0); for (int k = 0; k < 7; k++) { runUs(5 + (rand() % 10) / 5.0); touched += !released(); }
  }
  setRequest(1); runUs(300);
  check(!touched, "2,000 joystick reads by the BIOS never make it touch the port");

  // --- A set at 1 MHz and at 2 MHz
  turn(470000, 235000);
  check(readSet(1.0, v), "a set of three at 1 MHz is in step");
  check(v[0] == 255, "X at its end reads 255");
  backToBios();
  check(released(), "the port is let go when the BIOS lowers REQUEST");
  check(readSet(0.5, v) && v[0] == 255, "a set at 2 MHz is in step");
  check(readSet(0.5, v) && v[0] == 255, "a second straight after it, too");

  // --- How soon the answer is there, whatever the firmware is doing when it is asked
  double worst = 0; int bad = 0;
  backToBios(); ohms[0] = 100000; ohms[1] = 300000; runUs(60000);
  readSet(1.0, v); uint8_t want[3] = { v[0], v[1], v[2] };
  for (int i = 0; i < 3000; i++) {
    runUs(300 + (rand() % 16000) / 16.0);
    for (int b = 0; b < 3; b++) {
      setRequest(0); runUs(i & 1 ? 3 : 6); setRequest(1);
      avr_cycle_count_t t = avr->cycle, last = t; uint8_t seen = port();
      while (avr->cycle < t + 60 * MHZ) { step(); if (port() != seen) { seen = port(); last = avr->cycle; } }
      if (abs(seen - want[b]) > (b < 2 ? 1 : 0)) { bad++; }
      if ((last - t) / (double)MHZ > worst) { worst = (last - t) / (double)MHZ; }
    }
  }
  sprintf(s, "9,000 bytes asked for at random moments, %d wrong", bad); check(bad == 0, s);
  sprintf(s, "the byte is on the lines at most %.1f us after the pulse", worst); check(worst < 10, s);

  // --- Out of step, and left hanging
  backToBios();
  ask(6, 100); runUs(9000);
  check(!released(), "a set left unfinished is still held after 9 ms");
  runUs(4000);
  check(released(), "and dropped by 13 ms");
  check(readSet(1.0, v), "the next pulse starts a new set");
  runUs(15000);

  // --- Each paddle, end to end, alone and against the other
  double err = 0;
  turn(470000, 470000);
  for (int i = 0; i <= 20; i++) {
    double x = i / 20.0;
    turn(470000 * x, 470000 * (1 - x));
    if (!readSet(1.0, v)) { err = 99; }
    if (fabs(v[0] - 255 * x) > err) { err = fabs(v[0] - 255 * x); }
    if (fabs(v[1] - 255 * (1 - x)) > err) { err = fabs(v[1] - 255 * (1 - x)); }
    if ((i == 0 && (v[0] != 0 || v[1] != 255)) || (i == 20 && (v[0] != 255 || v[1] != 0))) { err = 99; }
  }
  sprintf(s, "both paddles read evenly from 0 to 255, at most %.1f from a straight line", err); check(err < 5, s);

  // --- At rest it doesn't flicker
  int changes = 0;
  turn(200000, 111000); readSet(1.0, v); uint8_t r0 = v[0], r1 = v[1];
  for (int i = 0; i < 300; i++) {
    ohms[0] = 200000 * (1 + (rand() % 21 - 10) / 10000.0); ohms[1] = 111000 * (1 + (rand() % 21 - 10) / 10000.0);
    runUs(1000); readSet(1.0, v); changes += (v[0] != r0) + (v[1] != r1);
  }
  sprintf(s, "a paddle at rest, with 0.1%% noise, changes %d times in 300 readings", changes); check(changes <= 1, s);

  // --- Buttons and a paddle pulled out
  readSet(1.0, v); check(v[2] == 0xAC, "both paddles in, no button: $AC");
  press(1, 0); runUs(20000); readSet(1.0, v); check(v[2] == 0xAD, "X's button: $AD");
  press(0, 1); runUs(20000); readSet(1.0, v); check(v[2] == 0xAE, "Y's button: $AE");
  press(1, 1); runUs(20000); readSet(1.0, v); check(v[2] == 0xAF, "both buttons: $AF");
  press(0, 0); runUs(1000); readSet(1.0, v); check(v[2] == 0xAF, "a button let go for 1 ms, a bounce, changes nothing");
  runUs(20000);
  ohms[1] = -1; runUs(60000); readSet(1.0, v); check(v[2] == 0xA4 && v[1] == 255, "Y unplugged: $A4, and Y reads 255");
  turn(200000, 111000); readSet(1.0, v); 
  sprintf(s, "and back: $%02X, X %d (was %d), Y %d (was %d)", v[2], v[0], r0, v[1], r1); check(v[2] == 0xAC && abs(v[1] - r1) <= 1, s);

  // --- Pulled out and pushed in at any moment, and a contact that drops out
  bad = 0;
  for (int i = 0; i < 200; i++) {
    double y = ohms[1];
    ohms[1] = -1; runUs(200 + rand() % 20000); ohms[1] = y; runUs(rand() % 3000);
    ohms[1] = -1; runUs(rand() % 900); ohms[1] = y; runUs(60000);
    readSet(1.0, v); if (v[2] != 0xAC || abs(v[1] - r1) > 1 || abs(v[0] - r0) > 1) { bad++; }
  }
  sprintf(s, "200 bad contacts, %d of them change what the paddles read afterward", bad); check(bad == 0, s);

  // --- Paddles, capacitors and the reference that are off their marks
  avr_reset(avr); setRequest(1); farads = 0.9e-9;
  turn(376000, 376000); readSet(1.0, v);
  sprintf(s, "a 470k paddle 20%% low with a capacitor 10%% low reaches 255 (%d)", v[0]); check(v[0] == 255, s);
  avr_reset(avr); farads = 1.1e-9;
  turn(1200000, 1200000); turn(600000, 600000); readSet(1.0, v);
  sprintf(s, "a 1M paddle 20%% high, turned once to its end, reads half at half (%d)", v[0]); check(abs(v[0] - 127) <= 4, s);

  check(drivenHigh == 0, "no data line was ever driven high");
  check(readyDriven == 0, "READY was never driven");
  printf("\n%d checks, %d failed\n", checks, failures);
  return failures != 0;
}
