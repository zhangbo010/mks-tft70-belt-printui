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

#include "../inc/MarlinConfigPre.h"

#if ENABLED(CONVEYOR_BELT)

#include "conveyor_belt.h"
#include "../module/motion.h"
#include "../module/planner.h"
#include "../module/stepper.h"
#include "../gcode/queue.h"
#include "../gcode/gcode.h"
#include "../sd/cardreader.h"
#include "../MarlinCore.h"
#include "../module/temperature.h"

#if HAS_FILAMENT_SENSOR
  #include "runout.h"
#endif

ConveyorBelt conveyor_belt;

static char batch_filename[128];  // Saved filename for batch auto-restart (large enough for paths)
static bool batch_was_printing = false;        // SD print state track

/**
 * Initialize the conveyor belt module
 */
void belt_init() {
  conveyor_belt.eject_distance   = BELT_EJECT_DISTANCE;
  conveyor_belt.eject_feedrate   = BELT_EJECT_FEEDRATE;
  conveyor_belt.eject_accel      = BELT_EJECT_ACCELERATION;
  conveyor_belt.eject_z_lift     = BELT_EJECT_Z_LIFT;
  conveyor_belt.eject_pause      = BELT_EJECT_PAUSE;
  conveyor_belt.print_window_y   = BELT_PRINT_WINDOW_Y;
  conveyor_belt.y_max_travel     = BELT_Y_MAX_TRAVEL;
  conveyor_belt.total_y_traveled = 0;
  conveyor_belt.batch_count      = 0;
  conveyor_belt.batch_max        = BATCH_MAX_COUNT;
  conveyor_belt.batch_mode_active = false;
  conveyor_belt.ejecting         = false;
  conveyor_belt.batch_complete   = false;
  batch_filename[0] = '\0';
  batch_was_printing = false;
}

/**
 * Run a G-code string. Handles empty strings gracefully.
 */
static void run_gcode(const char *gcode_str) {
  if (gcode_str && gcode_str[0])
    queue.inject(gcode_str);
}

/* 队列满时 enqueue_one 会丢；inject 走紧急槽，保证批量结束后仍能 M1001 */
static void belt_enqueue_m1001() {
  if (!queue.enqueue_one(F("M1001")))
    queue.inject(F("M1001"));
}

/* 弹出时 loop() 进不来：idle 收串口 + advance 回 ok，避免屏 4s 超时；不要 IN_PROCESS busy（USB CDC 写满会把主板卡死） */
static void belt_pump() {
  idle();
  queue.advance();
}

#if ENABLED(BELT_DEBUG)
  static void belt_log(const char *step) {
    SERIAL_ECHO_START();
    SERIAL_ECHOPGM("BELT t=");
    SERIAL_ECHO(millis());
    SERIAL_CHAR(' ');
    SERIAL_ECHOLN(step);
  }

  static void belt_log_state(const char *step) {
    SERIAL_ECHO_START();
    SERIAL_ECHOPGM("BELT t=");
    SERIAL_ECHO(millis());
    SERIAL_CHAR(' ');
    SERIAL_ECHO(step);
    SERIAL_ECHOPGM(" act="); SERIAL_ECHO(int(conveyor_belt.batch_mode_active));
    SERIAL_ECHOPGM(" ej="); SERIAL_ECHO(int(conveyor_belt.ejecting));
    SERIAL_ECHOPGM(" n="); SERIAL_ECHO(conveyor_belt.batch_count);
    SERIAL_ECHOPGM(" max="); SERIAL_ECHO(conveyor_belt.batch_max);
    SERIAL_ECHOPGM(" was="); SERIAL_ECHO(int(batch_was_printing));
    SERIAL_ECHOPGM(" st="); SERIAL_ECHO(int(marlin_state));
    #if HAS_MEDIA
      SERIAL_ECHOPGM(" sd="); SERIAL_ECHO(int(card.isPrinting()));
      SERIAL_ECHOPGM(" done="); SERIAL_ECHO(int(card.flag.sdprintdone));
      SERIAL_ECHOPGM(" open="); SERIAL_ECHO(int(card.isFileOpen()));
      SERIAL_ECHOPGM(" pause="); SERIAL_ECHO(int(card.isPaused()));
    #endif
    SERIAL_ECHOPGM(" file=");
    SERIAL_ECHOLN(batch_filename[0] ? batch_filename : "-");
  }

  static void belt_heartbeat(const char *stage) {
    SERIAL_ECHO_START();
    SERIAL_ECHOPGM("BELT t=");
    SERIAL_ECHO(millis());
    SERIAL_ECHOPGM(" alive ");
    SERIAL_ECHO(stage);
    SERIAL_ECHOPGM(" q=");
    SERIAL_ECHOLN(planner.movesplanned());
  }
#else
  static void belt_log(const char *) {}
  static void belt_log_state(const char *) {}
  static void belt_heartbeat(const char *) {}
#endif

static void belt_wait_ms(const millis_t wait_ms, const char *stage) {
  belt_log(stage);
  const millis_t start_ms = millis();
  millis_t next_hb = start_ms + 2000UL;
  while (PENDING(millis(), start_ms + wait_ms)) {
    belt_pump();
    const millis_t now = millis();
    if (ELAPSED(now, next_hb)) {
      belt_heartbeat(stage);
      next_hb = now + 2000UL;
    }
  }
}

static void belt_wait_planner(const char *stage) {
  belt_log(stage);
  millis_t next_hb = millis() + 2000UL;
  while (planner.busy()) {
    belt_pump();
    const millis_t now = millis();
    if (ELAPSED(now, next_hb)) {
      belt_heartbeat(stage);
      next_hb = now + 2000UL;
    }
  }
}

/**
 * Execute one belt ejection cycle:
 *  1. Retract filament (optional)
 *  2. Lift Z to clear the finished part
 *  3. Move Y forward by eject_distance to eject the part
 *  4. Pause for part removal
 *  5. Update total travel tracking
 */
void belt_eject() {
  if (conveyor_belt.ejecting) {
    belt_log("eject ignored (already)");
    return;
  }
  conveyor_belt.ejecting = true;
  belt_log_state("eject start");

  /* 弹出约十几秒不挤出，模型风扇还开着会把喷嘴吹掉温，最后一件收尾时会热失控 kill */
  thermalManager.zero_fan_speeds();

  // Warn if approaching max Y travel
  if (conveyor_belt.total_y_traveled + conveyor_belt.eject_distance > conveyor_belt.y_max_travel) {
    SERIAL_ECHO_MSG("Warning: Approaching max Y belt travel.");
  }

  const float saved_feedrate = feedrate_mm_s;
  feedrate_mm_s = conveyor_belt.eject_feedrate;

  // 1. Optional filament retract
  #ifdef BELT_EJECT_RETRACT
    if (BELT_EJECT_RETRACT > 0) {
      const float retract = BELT_EJECT_RETRACT;
      current_position.e -= retract;
      line_to_current_position(planner.settings.retract_acceleration);
      belt_wait_planner("wait E");
    }
  #endif

  // 2. Lift Z to avoid dragging on the printed part
  if (conveyor_belt.eject_z_lift > 0) {
    current_position.z = _MIN(current_position.z + conveyor_belt.eject_z_lift, Z_MAX_POS);
    line_to_current_position(conveyor_belt.eject_feedrate);
    belt_wait_planner("wait Z");
  }

  // 3. Move Y forward to eject the part
  const float saved_accel = planner.settings.travel_acceleration;
  planner.settings.travel_acceleration = conveyor_belt.eject_accel;
  current_position.y += conveyor_belt.eject_distance;
  line_to_current_position(conveyor_belt.eject_feedrate);
  belt_wait_planner("wait Y");
  planner.settings.travel_acceleration = saved_accel;

  // 4. Update cumulative travel
  conveyor_belt.total_y_traveled += conveyor_belt.eject_distance;
  conveyor_belt.batch_count++;

  // 5. Pause for part removal / cooling
  if (conveyor_belt.eject_pause > 0)
    belt_wait_ms((millis_t)(conveyor_belt.eject_pause * 1000.0f), "pause");

  // 6. Restore feedrate
  feedrate_mm_s = saved_feedrate;
  conveyor_belt.ejecting = false;

  /*
   * 弹出后物理窗口已换成新皮带，把当前喷嘴位置重新定义为 Y=0。
   * 不复位的话逻辑 Y 停在 30/200，下一份 G-code 按 Y=0 会倒车或看起来「不动」。
   */
  current_position.y = 0;
  sync_plan_position();

  SERIAL_ECHO_MSG("Belt ejected. Total Y: ", conveyor_belt.total_y_traveled, " mm");
  SERIAL_ECHO_MSG("Batch count: ", conveyor_belt.batch_count);
  belt_log_state("eject end");
}

/**
 * Start batch production mode
 */
void belt_start_batch() {
  #if HAS_FILAMENT_SENSOR
    if (filament_block_if_empty()) return;
  #endif

  if (conveyor_belt.batch_mode_active) {
    SERIAL_ECHO_MSG("Batch production already active.");
    return;
  }

  conveyor_belt.batch_mode_active = true;
  conveyor_belt.batch_count = 0;
  conveyor_belt.batch_complete = false;
  batch_was_printing = false;

  // Save current SD filename for auto-restart
  #if HAS_MEDIA
    if (card.isFileOpen())
      card.getAbsFilenameInCWD(batch_filename);
  #endif

  #if ENABLED(BATCH_PRODUCTION)
    run_gcode(BATCH_START_GCODE);
  #endif

  SERIAL_ECHO_MSG("Batch production started. Max batches: ",
    conveyor_belt.batch_max == 0 ? -1 : (int32_t)conveyor_belt.batch_max);
  belt_log_state("batch start");
}

/**
 * Stop batch production mode
 *
 * Always clear restart state, even if batch was already marked inactive,
 * so a late M753 during eject cannot still reopen the file.
 */
void belt_stop_batch() {
  const bool was_active = conveyor_belt.batch_mode_active;

  conveyor_belt.batch_mode_active = false;
  conveyor_belt.batch_complete = true;
  batch_was_printing = false;
  batch_filename[0] = '\0';

  if (was_active) {
    thermalManager.zero_fan_speeds();
    #if HAS_HOTEND
      HOTEND_LOOP() thermalManager.setTargetHotend(0, e);
    #endif
    TERN_(HAS_HEATED_BED, thermalManager.setTargetBed(0));
    belt_log("heaters/fans off");
  }

  #if ENABLED(BATCH_PRODUCTION)
    if (was_active)
      run_gcode(BATCH_END_GCODE);
  #endif

  if (was_active)
    SERIAL_ECHO_MSG("Batch stopped. Completed: ", conveyor_belt.batch_count);
  else
    SERIAL_ECHO_MSG("Batch production not active.");
  belt_log_state("batch stop");
}

/**
 * Reset Y cumulative position tracking
 */
void belt_reset_position() {
  conveyor_belt.total_y_traveled = 0;

  current_position.y = 0;
  sync_plan_position();

  SERIAL_ECHO_MSG("Belt position reset. Y=0.");
}

/**
 * Report conveyor belt status
 */
void belt_report(const bool forReplay/*=false*/) {
  TERN_(HOST_PROMPT_SUPPORT, if (!forReplay) SERIAL_ECHOPGM("  "));
  SERIAL_ECHOLNPGM("Conveyor Belt Status:");
  SERIAL_ECHOLNPGM("  Eject distance: ", conveyor_belt.eject_distance, " mm");
  SERIAL_ECHOLNPGM("  Eject feedrate: ", conveyor_belt.eject_feedrate, " mm/s");
  SERIAL_ECHOLNPGM("  Eject accel:    ", conveyor_belt.eject_accel, " mm/s^2");
  SERIAL_ECHOLNPGM("  Z lift:         ", conveyor_belt.eject_z_lift, " mm");
  SERIAL_ECHOLNPGM("  Print window Y: ", conveyor_belt.print_window_y, " mm");
  SERIAL_ECHOLNPGM("  Max Y travel:   ", conveyor_belt.y_max_travel, " mm");
  SERIAL_ECHOLNPGM("  Total traveled: ", conveyor_belt.total_y_traveled, " mm");
  SERIAL_ECHOLNPGM("  Batch mode:     ", conveyor_belt.batch_mode_active ? "ON" : "OFF");
  SERIAL_ECHOLNPGM("  Batch count:    ", conveyor_belt.batch_count);
  SERIAL_ECHOLNPGM("  Batch max:      ", conveyor_belt.batch_max == 0 ? -1L : (int32_t)conveyor_belt.batch_max);
}

/**
 * Check and handle batch production auto-repeat
 * Called from MarlinCore::loop()
 */
void belt_batch_check() {
  if (!conveyor_belt.batch_mode_active || conveyor_belt.ejecting) return;

  // Stop if batch limit reached
  if (conveyor_belt.batch_max > 0 && conveyor_belt.batch_count >= conveyor_belt.batch_max) {
    SERIAL_ECHO_MSG("Batch limit reached.");
    belt_log_state("limit");
    belt_stop_batch();
    belt_enqueue_m1001();
    return;
  }

  #if HAS_MEDIA
    static uint8_t belt_dbg_phase = 0; /* 1=print 2=pause 3=idle，只在跳变时打日志 */

    if (card.isPaused() && !card.flag.sdprintdone) {
      if (belt_dbg_phase != 2) {
        belt_log_state("hold pause");
        belt_dbg_phase = 2;
      }
      return; /* 原地暂停中：不是打完，禁止弹出/续打 */
    }

    // Detect SD print completion: was printing, now not printing
    // 注意：打印结束时 fileHasFinished() 只置 sdprintdone，不清 sdprinting（那是 M1001 的活）
    const bool is_printing = card.isPrinting() && !card.flag.sdprintdone;

    // 打印过程中记下文件名，供结束后重启
    if (is_printing && !batch_filename[0]) {
      if (card.isFileOpen())
        card.getAbsFilenameInCWD(batch_filename);
      else if (card.filename[0]) {
        strncpy(batch_filename, card.filename, sizeof(batch_filename) - 1);
        batch_filename[sizeof(batch_filename) - 1] = '\0';
      }
      belt_log_state("got filename");
    }

    if (is_printing && belt_dbg_phase != 1) {
      belt_log_state("printing");
      belt_dbg_phase = 1;
    }

    if (batch_was_printing && !is_printing) {
      belt_log_state("print done -> eject");
      belt_dbg_phase = 0;
      // Print just finished — eject the part
      belt_eject();

      /*
       * belt_eject() is blocking (moves + pause). M753 may arrive via idle()
       * during that window. Must re-check before auto-restart, otherwise
       * "stop after current" / mid-eject stop still reopens the file forever.
       */
      if (!conveyor_belt.batch_mode_active || conveyor_belt.batch_complete) {
        SERIAL_ECHO_MSG("Batch stop during eject — not restarting.");
        belt_log_state("stop during eject");
        batch_was_printing = false;
        belt_enqueue_m1001();
        return;
      }

      #if HAS_FILAMENT_SENSOR
        if (filament_block_if_empty()) {
          belt_log_state("filament empty");
          belt_stop_batch();
          batch_was_printing = false;
          belt_enqueue_m1001();
          return;
        }
      #endif

      // Re-open and restart the same file
      if (batch_filename[0]
          && !(conveyor_belt.batch_max > 0 && conveyor_belt.batch_count >= conveyor_belt.batch_max)
      ) {
        marlin_state = MarlinState::MF_RUNNING;
        belt_log_state("reopen");
        card.openFileRead(batch_filename);
        card.startOrResumeFilePrinting();
        startOrResumeJob();
        if (!card.isFileOpen() || !card.isPrinting()) {
          belt_log_state("restart failed");
          batch_was_printing = false;
          belt_stop_batch();
          belt_enqueue_m1001();
          return;
        }
        batch_was_printing = true; /* 不能用上面的旧 is_printing（仍是 false）覆盖 */
        belt_log_state("restarted");
        belt_dbg_phase = 1;
        return;
      }

      /* 本件已弹出且不再续打：补上被跳过的 M1001（关步进/Done printing） */
      belt_log_state("no restart");
      belt_stop_batch();
      belt_enqueue_m1001();
    }
    else if (!is_printing && belt_dbg_phase != 3) {
      belt_log_state("idle not printing");
      belt_dbg_phase = 3;
    }

    batch_was_printing = is_printing;
  #endif
}

#endif // CONVEYOR_BELT
