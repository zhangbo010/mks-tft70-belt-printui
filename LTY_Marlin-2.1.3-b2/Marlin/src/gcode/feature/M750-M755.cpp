/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * Based on Sprinter and grbl.
 * Copyright (c) 2011 Camiel Gubbels / Erik van der Zalm
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 *
 */

#include "../gcode.h"

#if ENABLED(CONVEYOR_BELT)

#include "../../feature/conveyor_belt.h"
#include "../../module/motion.h"
#include "../../module/planner.h"
#include "../../sd/cardreader.h"

/**
 * M750: Conveyor Belt Eject
 *
 * Move the belt forward to eject the finished part.
 *
 * Parameters:
 *   B<mm>  - Override eject distance (mm)
 *   F<mm/s> - Override eject feedrate
 *   Z<mm>  - Override Z lift height (0 = no lift)
 */
void GcodeSuite::M750() {
  // Save and optionally override parameters
  const float saved_dist    = conveyor_belt.eject_distance;
  const float saved_fr      = conveyor_belt.eject_feedrate;
  const float saved_zlift   = conveyor_belt.eject_z_lift;

  if (parser.seenval('B')) conveyor_belt.eject_distance = parser.value_float();
  if (parser.seenval('F')) conveyor_belt.eject_feedrate = parser.value_float();
  if (parser.seenval('Z')) conveyor_belt.eject_z_lift   = parser.value_float();

  belt_eject();

  // Restore defaults (one-time overrides)
  conveyor_belt.eject_distance = saved_dist;
  conveyor_belt.eject_feedrate = saved_fr;
  conveyor_belt.eject_z_lift   = saved_zlift;
}

/**
 * M751: Set Conveyor Belt Parameters
 *
 * Parameters:
 *   D<mm>  - Eject distance (mm)
 *   F<mm/s> - Eject feedrate (mm/s)
 *   A<mm/s2> - Eject acceleration (mm/s^2)
 *   Z<mm>  - Z lift height (mm)
 *   W<mm>  - Print window Y size (mm)
 *   P<sec> - Pause after eject (seconds)
 */
void GcodeSuite::M751() {
  if (parser.seenval('D')) conveyor_belt.eject_distance  = parser.value_float();
  if (parser.seenval('F')) conveyor_belt.eject_feedrate  = parser.value_float();
  if (parser.seenval('A')) conveyor_belt.eject_accel     = parser.value_float();
  if (parser.seenval('Z')) conveyor_belt.eject_z_lift    = parser.value_float();
  if (parser.seenval('W')) conveyor_belt.print_window_y  = parser.value_float();
  if (parser.seenval('P')) conveyor_belt.eject_pause     = parser.value_float();

  SERIAL_ECHOLNPGM("Conveyor belt parameters updated.");
  belt_report();
}

/**
 * M752: Start Batch Production Mode
 *
 * Parameters:
 *   C<n>  - Max batch count (0 = unlimited)
 */
void GcodeSuite::M752() {
  if (parser.seenval('C'))
    conveyor_belt.batch_max = parser.value_ushort();

  belt_start_batch();
}

/**
 * M753: Stop Batch Production Mode
 *
 * Immediately clears batch restart state. Also aborts the current SD print
 * so a late stop cannot finish-and-reopen the file.
 */
void GcodeSuite::M753() {
  belt_stop_batch();
  #if HAS_MEDIA
    if (IS_SD_PRINTING() || IS_SD_FETCHING())
      card.abortFilePrintSoon();
  #endif
}

/**
 * M754: Report Conveyor Belt Status
 */
void GcodeSuite::M754() {
  belt_report();
}

/**
 * M755: Conveyor Belt Reset Position
 *
 * Reset cumulative Y tracking and set Y=0 for a fresh belt surface.
 */
void GcodeSuite::M755() {
  belt_reset_position();
}

#endif // CONVEYOR_BELT
