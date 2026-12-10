#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_HISTORY 50


typedef enum {
    MODE_STANDBY,
    MODE_TOASTING,
    MODE_FINISHED,
    MODE_CANCELLED,
    MODE_SAFETY_HALT
} ToasterMode;

typedef enum {
    PROG_NORMAL,
    PROG_DEFROST,
    PROG_REHEAT
} ToastProgram;

typedef struct {
    char name[32];
    int power_watts;
    ToasterMode mode;
    ToastProgram program;
    char program_name[20];
    int browning_level;
    int remaining_time;
    int initial_duration;
    int bread_present;     
    int crumb_tray_full;  
    int is_safe;       
    char safety_message[80];
    int cycles_since_clean;
} ToasterState;

typedef struct {
    char mode_name[20];
    int browning_level;
    int duration_seconds;
} UsageRecord;

static const char PROGRAM_NAMES[3][20] = {
    "Normal",
    "Defrost",
    "Reheat"
};

UsageRecord history[MAX_HISTORY];
int history_count = 0;
void cancelToasting(ToasterState *t, UsageRecord history[], int *historyCount, int maxHistory);
void displayUsageHistory(const UsageRecord history[], int historyCount, int powerWatts);

int calculateDuration(const ToasterState *t);
void initToaster(ToasterState *t, const char *name, int watts);
int checkSafetyConditions(ToasterState *t);
void pressLeverDown(ToasterState *t);
void setBrowningLevel(ToasterState *t, int level);
void setToastProgram(ToasterState *t, ToastProgram prog, const char programNames[][20]);
void simulateOneSecond(ToasterState *t, UsageRecord hist[], int *histCount, int maxHist);
void cancelToasting(ToasterState *t, UsageRecord history[], int *historyCount, int maxHistory);
void displayUsageHistory(const UsageRecord history[], int historyCount, int powerWatts);
void displayControlPanel(const ToasterState *t);
int getValidatedChoice(int min, int max);

int calculateDuration(const ToasterState *t) {
    if (t == NULL) return 0;

    if (t->program == PROG_REHEAT) {
        return 20;
    }

    int base = 45 + (t->browning_level - 1) * 25;
    if (t->program == PROG_DEFROST) {
        return (int)(base * 1.30 + 0.5);
    }
    return base;
}

void initToaster(ToasterState *t, const char *name, int watts){
    // Need to set name, power_watts, default mode (MODE_STANDBY), and program (PROG_NORMAL)
    // Set the default browning_level (1-6), initial_duration, and remaining_time
    // Set the bread_present = 0, crumb_tray_full = 0, cycles_since_cloean = 0, is_safe = 1, empy safety_message
    strcpy(t->name, name);
    t->power_watts = watts;
    t->mode = MODE_STANDBY;
    t->program = PROG_NORMAL;
    strcpy(t->program_name, "Normal");
    t->browning_level = 3;
    t->initial_duration = 95;
    t->remaining_time = 95;
    t->bread_present = 0;
    t->crumb_tray_full = 0;
    t->cycles_since_clean = 0;
    t->is_safe = 1;
    t->safety_message[0] = '\0';
}

int checkSafetyConditions(ToasterState *t){
    // If cycles_since_clean >= 5, set crumb_tray_full = 1
    // If crumb_tray_full == 1, set is_safe = 0, copy message to the safety_message
    // If bread_present == 0, then set is_safe = 0, copy "Cannot start: No bread loaded in slots" to safety_message
    // Default case -> set is_safe = 1, clear safety_message, return 1
    if (t->cycles_since_clean >= 5) {
        t->crumb_tray_full = 1;
    }

    if (t->crumb_tray_full == 1) {
        t->is_safe = 0;
        strcpy(t->safety_message, "Cannot start: Crumb tray full! Empty tray first.");
        return 0;
    }

    if (t->bread_present == 0) {
        t->is_safe = 0;
        strcpy(t->safety_message, "Cannot start: No bread loaded in slots!");
        return 0;
    }

    t->is_safe = 1;
    t->safety_message[0] = '\0';
    return 1;
}

void pressLeverDown(ToasterState *t) {
    if (!checkSafetyConditions(t)) {
        t->mode = MODE_SAFETY_HALT;
        printf("[SAFETY HALT] %s\n", t->safety_message);
        return;
    }

    t->mode = MODE_TOASTING;
    t->remaining_time = t->initial_duration;
    t->cycles_since_clean++;
    if (t->cycles_since_clean >= 5) {
        t->crumb_tray_full = 1;
    }
    printf("Toasting Started... (%s, Level %d, %ds)\n",
           t->program_name, t->browning_level, t->remaining_time);
}

void setBrowningLevel(ToasterState *t, int level) {
    if (level < 1 || level > 6) {
        printf("Invalid Browning input! Range: 1-6\n");
        return;
    }
    t->browning_level = level;
    t->initial_duration = calculateDuration(t);
    t->remaining_time = t->initial_duration;
    printf("Browning level set to %d (%ds)\n", t->browning_level, t->initial_duration);
}

void setToastProgram(ToasterState *t, ToastProgram prog, const char programNames[][20]) {
    if (prog < PROG_NORMAL || prog > PROG_REHEAT) {
        printf("Invalid program! Range: 0-2\n");
        return;
    }
    t->program = prog;
    strcpy(t->program_name, programNames[prog]);
    t->initial_duration = calculateDuration(t);
    t->remaining_time = t->initial_duration;
    printf("Program set to %s (%ds)\n", t->program_name, t->initial_duration);
}

void simulateOneSecond(ToasterState *t, UsageRecord hist[], int *histCount, int maxHist) {
    if (t->mode != MODE_TOASTING) {
        printf("Not currently toasting.\n");
        return;
    }

    t->remaining_time--;
    if (t->remaining_time <= 0) {
        t->remaining_time = 0;
        t->mode = MODE_FINISHED;
        if (*histCount < maxHist) {
            strcpy(hist[*histCount].mode_name, t->program_name);
            hist[*histCount].browning_level = t->browning_level;
            hist[*histCount].duration_seconds = t->initial_duration;
            (*histCount)++;
        }
        printf("Pop-Up! Toast Ready!\n");
    } else {
        printf("Remaining time: %d seconds\n", t->remaining_time);
    }
}

// =====================================================
// Function: cancelToasting
// Purpose:  Stop toasting when cancelled and save record
// =====================================================
void cancelToasting(ToasterState *t, UsageRecord history[], int *historyCount, int maxHistory) {
    // Only allow cancellation while toasting
    if (t->mode != MODE_TOASTING) {
        printf("[INFO] No active toasting process to cancel.\n");
        return;
    }

    int elapsed_time = t->initial_duration - t->remaining_time;
    if (elapsed_time < 0) {
        elapsed_time = 0;
    }

    // Update state and reset remaining time
    t->mode = MODE_CANCELLED;
    t->remaining_time = 0;

    // Save to history if valid and there is space
    if (elapsed_time > 0 && *historyCount < maxHistory) {
        strcpy(history[*historyCount].mode_name, t->program_name);
        history[*historyCount].browning_level = t->browning_level;
        history[*historyCount].duration_seconds = elapsed_time;
        (*historyCount)++;
    }

    printf("\n  Cycle Cancelled by User! Toast Popped Up.\n\n");
}

void displayUsageHistory(const UsageRecord history[], int historyCount, int powerWatts) {
    printf("\n\n");
    printf("=================================================================\n");
    printf("                   USAGE HISTORY & STATISTICS                    \n");
    printf("=================================================================\n");

    if (historyCount == 0) {
        printf("         No records found. Complete a toasting cycle first.\n");
        printf("=================================================================\n\n");
        return;
    }

    printf("  No.   Program Name        Level    Duration (seconds)\n");
    printf("-----------------------------------------------------------------\n");

    long long total_seconds = 0;
    for (int i = 0; i < historyCount; i++) {
        printf("  %-3d   %-18s   %3d         %4d\n",
               i + 1,
               history[i].mode_name,
               history[i].browning_level,
               history[i].duration_seconds);
        total_seconds += history[i].duration_seconds;
    }

    // Calculate energy consumption
    double watt_hours = (powerWatts * total_seconds) / 3600.0;
    double kilowatt_hours = watt_hours / 1000.0;

    printf("-----------------------------------------------------------------\n");
    printf("  Total Time:      %lld seconds\n", total_seconds);
    printf("  Total Energy:    %.2f Wh / %.5f kWh\n", watt_hours, kilowatt_hours);
    printf("=================================================================\n\n");
}

void displayControlPanel(const ToasterState *t) {
    if (t == NULL) return;

    const char *mode_str = "UNKNOWN";
    switch (t->mode) {
        case MODE_STANDBY:     mode_str = "STANDBY";     break;
        case MODE_TOASTING:    mode_str = "TOASTING";    break;
        case MODE_FINISHED:    mode_str = "FINISHED";    break;
        case MODE_CANCELLED:   mode_str = "CANCELLED";   break;
        case MODE_SAFETY_HALT: mode_str = "SAFETY_HALT"; break;
        default:               mode_str = "UNKNOWN";     break;
    }

    printf("\n=================================================================\n");
    printf("  %s (%d W)  |  MODE: %-11s\n", t->name, t->power_watts, mode_str);
    printf("=================================================================\n");
    printf("  Program        : %s\n", t->program_name);
    printf("  Browning Level : %d / 6\n", t->browning_level);
    printf("  Duration       : %d s  (Remaining: %d s)\n", t->initial_duration, t->remaining_time);
    printf("  Bread Loaded   : %s\n", t->bread_present ? "Yes" : "No");
    printf("  Crumb Tray     : %s (Cycles since clean: %d)\n",
           t->crumb_tray_full ? "FULL" : "OK", t->cycles_since_clean);
    printf("  Safety Status  : %s", t->is_safe ? "SAFE" : "HALTED");
    if (!t->is_safe && t->safety_message[0] != '\0') {
        printf(" - %s", t->safety_message);
    }
    printf("\n=================================================================\n");
}

int getValidatedChoice(int min, int max) {
    int choice = 0;
    while (1) {
        printf("Enter choice (%d-%d): ", min, max);
        if (scanf("%d", &choice) == 1) {
            int ch;
            int has_extra = 0;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                if (!isspace(ch)) {
                    has_extra = 1;
                }
            }
            if (!has_extra && choice >= min && choice <= max) {
                return choice;
            }
        } else {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {}
        }
        printf("Invalid input! Range: %d-%d\n", min, max);
    }
}

int main(void) {
    ToasterState toaster;
    initToaster(&toaster, "SmartToast Pro", 900);

    int running = 1;
    while (running) {
        displayControlPanel(&toaster);

        if (toaster.mode == MODE_TOASTING) {
            printf("\n1. Simulate 1 second\n2. Run full countdown\n3. Cancel toasting\n");
            int act = getValidatedChoice(1, 3);
            if (act == 1) {
                simulateOneSecond(&toaster, history, &history_count, MAX_HISTORY);
            } else if (act == 2) {
                while (toaster.mode == MODE_TOASTING && toaster.remaining_time > 0) {
                    simulateOneSecond(&toaster, history, &history_count, MAX_HISTORY);
                }
            } else if (act == 3) {
                cancelToasting(&toaster, history, &history_count, MAX_HISTORY);
            }
        } else {
            printf("\n1. Toggle bread\n2. Set browning (1-6)\n3. Set program\n4. Press lever down\n5. Clean crumb tray\n6. Usage history\n7. Exit\n");
            int choice = getValidatedChoice(1, 7);

            switch (choice) {
                case 1:
                    toaster.bread_present = !toaster.bread_present;
                    if (toaster.mode == MODE_FINISHED || toaster.mode == MODE_CANCELLED || toaster.mode == MODE_SAFETY_HALT) {
                        toaster.mode = MODE_STANDBY;
                    }
                    printf("Bread present: %s\n", toaster.bread_present ? "Yes" : "No");
                    break;
                case 2: {
                    int lvl = getValidatedChoice(1, 6);
                    setBrowningLevel(&toaster, lvl);
                    break;
                }
                case 3: {
                    printf("0: Normal, 1: Defrost, 2: Reheat\n");
                    int p = getValidatedChoice(0, 2);
                    setToastProgram(&toaster, (ToastProgram)p, PROGRAM_NAMES);
                    break;
                }
                case 4:
                    pressLeverDown(&toaster);
                    break;
                case 5:
                    toaster.cycles_since_clean = 0;
                    toaster.crumb_tray_full = 0;
                    toaster.is_safe = 1;
                    toaster.safety_message[0] = '\0';
                    if (toaster.mode == MODE_SAFETY_HALT) {
                        toaster.mode = MODE_STANDBY;
                    }
                    printf("Crumb tray cleaned.\n");
                    break;
                case 6:
                    displayUsageHistory(history, history_count, toaster.power_watts);
                    break;
                case 7:
                    running = 0;
                    break;
                default:
                    break;
            }
        }
    }

    return 0;
}
