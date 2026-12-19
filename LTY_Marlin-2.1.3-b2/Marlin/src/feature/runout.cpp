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

/**
 * feature/runout.cpp - Runout sensor support
 */

#include "../inc/MarlinConfigPre.h"

#if HAS_FILAMENT_SENSOR

#include "runout.h"

FilamentMonitor runout;

bool FilamentMonitorBase::enabled = true,
     FilamentMonitorBase::filament_ran_out;  // = false

#if ENABLED(HOST_ACTION_COMMANDS)
  bool FilamentMonitorBase::host_handling; // = false
#endif

#if ENABLED(TOOLCHANGE_MIGRATION_FEATURE)
  #include "../module/tool_change.h"
  #define DEBUG_OUT ENABLED(DEBUG_TOOLCHANGE_MIGRATION_FEATURE)
  #include "../core/debug_out.h"
#endif

#if HAS_FILAMENT_RUNOUT_DISTANCE
  float RunoutResponseDelayed::runout_distance_mm = FILAMENT_RUNOUT_DISTANCE_MM;
  countdown_t RunoutResponseDelayed::mm_countdown;
  #if ENABLED(FILAMENT_MOTION_SENSOR)
    uint8_t FilamentSensorEncoder::motion_detected;
  #endif
#else
  int8_t RunoutResponseDebounced::runout_count[NUM_RUNOUT_SENSORS]; // = 0
#endif

//
// Filament Runout event handler
//
#include "../MarlinCore.h"
#include "pause.h"
#include "../gcode/queue.h"
#include "../module/planner.h"
#include "../module/printcounter.h"

#if ENABLED(HOST_ACTION_COMMANDS)
  #include "host_actions.h"
#endif

#if ENABLED(EXTENSIBLE_UI)
  #include "../lcd/extui/ui_api.h"
#endif

#if ENABLED(CONVEYOR_BELT)
  #include "conveyor_belt.h"
#endif

bool filament_tray_empty() {
  return FilamentSensorBase::poll_runout_states() != 0;
}

bool filament_block_if_empty() {
  if (!runout.enabled || !filament_tray_empty())
    return false;
  SERIAL_ERROR_MSG("NO_FILAMENT");
  return true;
}

/**
 * 打印中断料：先停读 SD（不再吃新动作），再等规划器把已排队动作走完，
 * 然后原地暂停（不抬升、不回零、不关批量），通知屏 Error:FILAMENT_PAUSE。
 */
static void filament_pause_in_place() {
  #if HAS_MEDIA
    if (IS_SD_PAUSED())
      return;
    if (IS_SD_PRINTING())
      card.pauseSDPrint();
  #endif
  print_job_timer.pause();
  planner.synchronize();
  SERIAL_ERROR_MSG("FILAMENT_PAUSE");
}

void event_filament_runout(const uint8_t extruder) {

  if (did_pause_print) return;
  #if HAS_MEDIA
    if (IS_SD_PAUSED()) return;
  #endif

  filament_pause_in_place();
  UNUSED(extruder);

  #if ENABLED(TOOLCHANGE_MIGRATION_FEATURE)
    if (migration.in_progress) {
      DEBUG_ECHOLNPGM("Migration Already In Progress");
      return;  // Action already in progress. Purge triggered repeated runout.
    }
    if (migration.automode) {
      DEBUG_ECHOLNPGM("Migration Starting");
      if (extruder_migration()) return;
    }
  #endif

  TERN_(EXTENSIBLE_UI, ExtUI::onFilamentRunout(ExtUI::getTool(extruder)));

  #if ANY(HOST_PROMPT_SUPPORT, HOST_ACTION_COMMANDS, MULTI_FILAMENT_SENSOR)
    const char tool = '0' + TERN0(MULTI_FILAMENT_SENSOR, extruder);
  #endif

  #if ENABLED(HOST_ACTION_COMMANDS)

    const bool run_runout_script = !runout.host_handling;
    const bool park_or_pause = (false
      #ifdef FILAMENT_RUNOUT_SCRIPT
        || strstr(FILAMENT_RUNOUT_SCRIPT, "M600")
        || strstr(FILAMENT_RUNOUT_SCRIPT, "M125")
        || TERN0(ADVANCED_PAUSE_FEATURE, strstr(FILAMENT_RUNOUT_SCRIPT, "M25"))
      #endif
    );

    if (run_runout_script && park_or_pause) {
      hostui.paused(false);
    }
    else {
      // Legacy Repetier command for use until newer version supports standard dialog
      // To be removed later when pause command also triggers dialog
      #ifdef ACTION_ON_FILAMENT_RUNOUT
        hostui.action(F(ACTION_ON_FILAMENT_RUNOUT " T"), false);
        SERIAL_CHAR(tool);
        SERIAL_EOL();
      #endif

      hostui.pause(false);
    }
    SERIAL_ECHOPGM(" " ACTION_REASON_ON_FILAMENT_RUNOUT " ");
    SERIAL_CHAR(tool);
    SERIAL_EOL();

  #endif // HOST_ACTION_COMMANDS

  /* 已在 filament_pause_in_place() 停 SD + 走完规划器，不再 inject 脚本 */
}

#endif // HAS_FILAMENT_SENSOR
