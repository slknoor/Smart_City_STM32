/**
 * @file    fake_gps.h
 * @brief   Simulated GPS receiver: replays a fixed route in Gothenburg.
 *
 * The application only uses this interface. A real GPS driver
 * (UART + NMEA parser) could replace it later without changing main.c.
 */
#ifndef INC_FAKE_GPS_H_
#define INC_FAKE_GPS_H_

#include <stdint.h>

/** Position in micro-degrees (degrees x 1,000,000).
 *  Integers avoid float printf, which newlib-nano doesn't support by default. */
typedef struct {
  int32_t lat_e6;
  int32_t lon_e6;
} GeoPoint;

/** Get the current position and move to the next route point.
 *  @return 0 on success (a real GPS could return -1 = "no fix yet"). */
int FakeGps_GetFix(GeoPoint *out);

#endif /* INC_FAKE_GPS_H_ */
