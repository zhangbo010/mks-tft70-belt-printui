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
#pragma once

#include "../inc/MarlinConfigPre.h"
#include "../core/types.h"

#if ENABLED(CONVEYOR_BELT)

/**
 * Conveyor Belt state tracking structure
 */
struct ConveyorBelt {
  float  eject_distance;       // Distance to advance per eject (mm)
  float  eject_feedrate;       // Eject travel speed (mm/s)
  float  eject_accel;          // Eject acceleration (mm/s^2)
  float  eject_z_lift;         // Z-axis lift before eject (mm)
  float  eject_pause;          // Pause time after ejection (seconds)
  float  print_window_y;       // Y print window size (mm)
  float  y_max_travel;         // Maximum cumulative Y travel (mm)
  float  total_y_traveled;     // Cumulative Y travel tracker
  uint16_t batch_count;        // Current batch cycle count
  uint16_t batch_max;          // Max batches (0 = unlimited)
  bool   batch_mode_active;    // Batch production active flag
  bool   ejecting;             // Currently ejecting flag
  bool   batch_complete;       // Batch completed signal
};

extern ConveyorBelt conveyor_belt;

// Initialize the conveyor belt module
void belt_init();

// Execute one belt ejection cycle
void belt_eject();

// Start batch production mode
void belt_start_batch();

// Stop batch production mode
void belt_stop_batch();

// Reset Y cumulative position tracking
void belt_reset_position();

// Report conveyor belt status
void belt_report(const bool forReplay=false);

// Check and handle batch production auto-repeat (call from loop)
void belt_batch_check();

#endif // CONVEYOR_BELT
