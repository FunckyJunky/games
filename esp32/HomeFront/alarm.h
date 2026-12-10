// ALARM: the clock's alarms (set on the phone, clock.alarms), on every board; the sound on the RLCD board's speaker.
// The screen side calls alarmTick() every frame with the local time; it rings, snoozes and stops, and tells error.blue
// (alarmEvent, sent by the network task) so the phones can show it and stop it too.
#pragma once
#include <Arduino.h>
#include <time.h>
#include "screen.h"

void alarmBegin();
// every frame (screen side): starts ringing when an alarm's minute comes; fills av for the clock / the alarm screen
void alarmTick(const ClockSet& k, const struct tm* lt, AlarmView& av);
bool alarmRinging();
bool alarmSnoozing();
bool alarmSnoozesLeft();         // a snooze is still allowed now
void alarmSnooze();                // (when no snoozes are left: stop)
void alarmStop();
// from error.blue (network task): a = "stop", "snooze" or "test" (alarm i, rings for 20 s)
void alarmRemote(const char* a, int i);
// the uploaded sound (HFS1, see src/homefront.js): takes the buffer (ps_malloc'ed); tag = the name the state uses
void alarmSetSound(uint8_t* d, size_t n, const char* tag);
const char* alarmSoundTag();       // the one it has ("" = none)
bool alarmHasSpeaker();
bool alarmPlaysSong();             // RLCD: the alarm plays the SD card's song (clock.amp) through the MP3 player now
// RLCD: the speaker task asks for each block; true = the alarm sounds and lr (stereo, frames, rate Hz) is filled
bool alarmFill(int16_t* lr, int frames, int rate);
// what to tell error.blue: {"t":"alarm",...}; false = nothing new (network task)
bool alarmEvent(char* json, size_t n);
