/* Firmware/host stub — replaces vendored direwolf.h (renamed *.upstream).
 * Pico/newlib: no pthread, no strlcat_debug, no __WIN32__ -Wundef.
 * Must win for #include "direwolf.h" via -I host (vendor copy is .upstream).
 */
#ifndef DIREWOLF_H
#define DIREWOLF_H 1

#ifdef NDEBUG
#undef NDEBUG
#endif

#define MAX_ADEVS 1
#define MAX_RADIO_CHANS 2
#define MAX_TOTAL_CHANS 16
#define MAX_SUBCHANS 9
#define MAX_SLICERS 9

#ifndef G_UNKNOWN
#define G_UNKNOWN (-999999.0)
#endif

#endif
