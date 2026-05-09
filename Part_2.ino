// Filename: Part_2.ino
// Authors: Daniel Lee, Shreedhaarini Balamurugan
// Date: May 2026
// Description: Lab 3 Part 2. Implements a non-preemptive priority scheduler
//              using Task Control Blocks. The scheduler runs LED blinking,
//              LCD counting, buzzer music, alphabet printing, and priority
//              scheme updates.

// ==================== Includes ====================
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==================== Global Objects ====================
// LCD object using I2C address 0x27 with 16 columns and 2 rows.
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// ==================== Macros ====================
#define NUM_TASKS 5

// Task states used by the scheduler.
#define READY 0
#define RUNNING 1
#define SLEEPING 2
#define HALTED 3

// Hardware pins.
#define LED_PIN 1
#define BUZZER_PIN 5

// PWM settings for buzzer output.
#define PWM_RESOLUTION 8
#define DUTY_CYCLE 128

// ==================== Struct Definition ====================
// Task Control Block.
// Each task has a function pointer, priority, state, wakeup time, and name.
typedef struct TCBstruct {
  void (*taskPtr)();          // Function pointer to the task function
  int priority;               // Lower number means higher priority
  int state;                  // Current task state
  unsigned long wakeupTime;   // Time when a sleeping task becomes ready again
  String name;                // Task name used for Serial output
};

// ==================== Global Variables ====================
TCBstruct tasks[5];           // Array holding all task control blocks
int currentTask = -1;         // Index of the task currently being run
bool ledState = false;        // Stores current LED state for blinking

// ==================== Function Prototypes ====================
void scheduler();
void taskA();
void taskB();
void taskC();
void taskD();
void taskE();
void halt_me();
void sleepTask(unsigned long ms);

// ==================== Setup ====================
void setup() {
  Serial.begin(115200);

  // Initialize the LCD.
  lcd.init();
  lcd.backlight();

  // Configure LED output pin.
  pinMode(LED_PIN, OUTPUT);

  // Attach PWM output to buzzer pin.
  ledcAttach(BUZZER_PIN, 300, PWM_RESOLUTION);
  ledcWrite(BUZZER_PIN, DUTY_CYCLE);

  // Initialize TCBs using Priority Scheme 1.
  tasks[0] = {taskA, 2, READY, 0, "LED Blinker"};
  tasks[1] = {taskB, 3, READY, 0, "LCD Counter"};
  tasks[2] = {taskC, 4, READY, 0, "Music Player"};
  tasks[3] = {taskD, 5, READY, 0, "Alphabet Printer"};
  tasks[4] = {taskE, 1, READY, 0, "Priority Updater"};

  // Display starting priority scheme for 2 seconds.
  lcd.setCursor(0, 0);
  lcd.print("Priority Scheme1");

  delay(2000);
  lcd.clear();
}

// ==================== Main Loop ====================
void loop() {
  // Continuously run the scheduler.
  scheduler();
}

/*
 * Name: scheduler
 * Description: Selects and runs the highest-priority READY task.
 *              Sleeping tasks are changed back to READY once their wakeup
 *              time has passed. If tasks have equal priority, the search
 *              starts after the previous task to support round-robin behavior.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void scheduler() {
  unsigned long timeNow = millis();

  // Wake up any sleeping task whose sleep time has expired.
  for (int i = 0; i < NUM_TASKS; i++) {
    if (tasks[i].state == SLEEPING && timeNow >= tasks[i].wakeupTime) {
      tasks[i].state = READY;
    }
  }

  int bestTask = -1;
  int bestPriority = 6;

  // Search through all tasks, starting after the most recently run task.
  for (int offset = 1; offset <= NUM_TASKS; offset++) {
    int i = (currentTask + offset) % NUM_TASKS;

    if (tasks[i].state == READY) {
      // Lower priority number means the task should run first.
      if (tasks[i].priority < bestPriority) {
        bestPriority = tasks[i].priority;
        bestTask = i;
      }
    }
  }

  // Run the selected task if at least one task is READY.
  if (bestTask != -1) {
    currentTask = bestTask;
    tasks[bestTask].state = RUNNING;

    // Call the selected task function through its function pointer.
    tasks[bestTask].taskPtr();
  }
}

/*
 * Name: taskA
 * Description: LED blinker task. Toggles the external LED at about 8 Hz.
 *              This task runs forever and never calls halt_me().
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void taskA() {
  ledState = !ledState;
  digitalWrite(LED_PIN, ledState);

  // Half-period delay for an 8 Hz blink rate.
  // 8 Hz period = 125 ms, so each toggle is about 62.5 ms.
  sleepTask(62);
  return;
}

/*
 * Name: taskB
 * Description: LCD counter task. Counts from 1 to 10 on LCD row 0
 *              once every 2 seconds. The task halts after two full rounds.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void taskB() {
  static int count = 1;
  static int rounds = 0;

  // Clear only the small number area before printing the new count.
  lcd.setCursor(0, 0);
  lcd.print("  ");     
  lcd.setCursor(0, 0);   
  lcd.print(count); 

  count++;

  // One round is complete after counting past 10.
  if (count > 10) {
    count = 1;
    rounds++;
  }

  // Stop this task after two complete count cycles.
  if (rounds == 2) {
    rounds = 0;
    halt_me();
    return;
  }

  sleepTask(2000);
}

/*
 * Name: taskC
 * Description: Music player task. Changes the buzzer frequency and displays
 *              the current frequency on LCD row 1. The task halts after
 *              two full note sequences.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void taskC() {
  static int note = 300;
  static int rounds = 0;

  // Change PWM frequency to play the current note.
  ledcChangeFrequency(BUZZER_PIN, note, PWM_RESOLUTION);
  ledcWrite(BUZZER_PIN, DUTY_CYCLE);

  // Display the current note frequency on the second LCD row.
  lcd.setCursor(0, 1);
  lcd.print("    ");    
  lcd.setCursor(0, 1);   
  lcd.print(note); 

  note += 200;

  // Restart note sequence after reaching the final frequency.
  if (note > 2100) {
    note = 300;
    rounds++;
  }

  // Stop this task after two full note sequences.
  if (rounds == 2) {
    rounds = 0;
    ledcWrite(BUZZER_PIN, 0);
    halt_me();
    return;
  }

  sleepTask(500);
}

/*
 * Name: taskD
 * Description: Alphabet printer task. Prints A through Z to the Serial Monitor
 *              at a rate of two letters per second. The task halts after
 *              printing the alphabet twice.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void taskD() {
  static char letter = 'A';
  static int rounds = 0;

  Serial.println(letter);

  letter++;

  // One round is complete after Z is printed.
  if (letter > 'Z') {
    letter = 'A';
    rounds++;
  }

  // Stop this task after two alphabet cycles.
  if (rounds == 2) {
    rounds = 0;
    halt_me();
    return;
  }

  sleepTask(500);
}

/*
 * Name: taskE
 * Description: Priority updater task. Every 30 seconds, switches to the next
 *              priority scheme, updates the TCB priorities, prints the scheme
 *              number to Serial, and re-enables tasks A through D.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void taskE() {
  static int scheme = 1;

  // Wait 30 seconds before changing priority schemes.
  sleepTask(30000);

  scheme++;

  // Cycle back to Scheme 1 after Scheme 3.
  if (scheme > 3) {
    scheme = 1;
  }

  Serial.print("Priority Scheme ");
  Serial.println(scheme);

  // Apply Scheme 1 priorities.
  if (scheme == 1) {
    tasks[0].priority = 2;
    tasks[1].priority = 3;
    tasks[2].priority = 4;
    tasks[3].priority = 5;
  }

  // Apply Scheme 2 priorities.
  else if (scheme == 2) {
    tasks[0].priority = 5;
    tasks[1].priority = 4;
    tasks[2].priority = 2;
    tasks[3].priority = 3;
  }

  // Apply Scheme 3 priorities.
  else {
    tasks[0].priority = 2;
    tasks[1].priority = 2;
    tasks[2].priority = 2;
    tasks[3].priority = 2;
  }

  // Re-enable tasks A through D when a new scheme starts.
  for (int i = 0; i < 4; i++) {
    tasks[i].state = READY;
  }
}

/*
 * Name: halt_me
 * Description: Halts the currently running task and prints its completion
 *              message and priority level to the Serial Monitor.
 * Parameters:
 *   None.
 * Returns:
 *   None.
 */
void halt_me() {
  tasks[currentTask].state = HALTED;

  Serial.print("Completed: ");
  Serial.print(tasks[currentTask].name);
  Serial.print(": ");
  Serial.println(tasks[currentTask].priority);
}

/*
 * Name: sleepTask
 * Description: Puts the currently running task into the SLEEPING state
 *              until the requested number of milliseconds has passed.
 * Parameters:
 *   ms - Number of milliseconds for the task to sleep.
 * Returns:
 *   None.
 */
void sleepTask(unsigned long ms) {
  tasks[currentTask].wakeupTime = millis() + ms;
  tasks[currentTask].state = SLEEPING;
}