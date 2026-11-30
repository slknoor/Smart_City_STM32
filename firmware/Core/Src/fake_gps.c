/**
 * @file    fake_gps.c
 * @brief   Simulated GPS: a looped route through central Gothenburg.
 */
#include "fake_gps.h"
#include <stddef.h>

/* Route points (approximate), in micro-degrees. */
static const GeoPoint s_route[] = {
  { 57697000, 11979000 },  /* Götaplatsen        */
  { 57699000, 11977000 },  /* Avenyn             */
  { 57701500, 11974500 },  /* Avenyn             */
  { 57704000, 11970000 },  /* Kungsportsplatsen  */
  { 57706800, 11968000 },  /* Brunnsparken       */
  { 57708000, 11969000 },  /* Nordstan           */
  { 57709000, 11973000 },  /* Centralstationen   */
  { 57713000, 11967000 },  /* Lilla Bommen       */
};
#define ROUTE_LEN  (sizeof(s_route) / sizeof(s_route[0]))

static uint32_t s_index = 0;   /* next point to return */

int FakeGps_GetFix(GeoPoint *out)
{
  if (out == NULL) {
    return -1;
  }
  *out = s_route[s_index];
  s_index = (s_index + 1U) % ROUTE_LEN;   /* loop the route forever */
  return 0;
}
