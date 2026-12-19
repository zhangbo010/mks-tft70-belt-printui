/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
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

#include "../../inc/MarlinConfig.h"

#if ENABLED(EDITABLE_X_BED_SIZE)

#include "../gcode.h"
#include "../../module/motion.h"

/**
 * M756: Set / Report Editable X Bed Size
 *
 *   M756       - Report current X bed size (soft max)
 *   M756 Xnnn  - Set X bed size to nnn mm (clamped to X_BED_SIZE_MIN..X_BED_SIZE_MAX)
 *
 * Persist with M500. Factory default (Configuration.h X_BED_SIZE) with M502.
 * Y is not editable on this machine (conveyor print window).
 */
void GcodeSuite::M756() {
  if (parser.seenval('X'))
    set_x_bed_size(parser.value_linear_units());

  M756_report();
}

void GcodeSuite::M756_report(const bool forReplay/*=true*/) {
  report_heading_etc(forReplay, F("X Bed Size"));
  SERIAL_ECHOLNPGM("  M756 X", x_bed_size);
}

#endif // EDITABLE_X_BED_SIZE
