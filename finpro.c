#include <stdio.h>
#include <string.h>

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

// ==========================================
// UI Interface - Mairysya Pradiptah Puteri Wildan
// ==========================================

int getValidatedChoice(int min, int max) {
    int choice;
    char extra;
    while (1) {
        printf("Enter choice (%d-%d): ", min, max);
        if (scanf("%d%c", &choice, &extra) != 2 || extra != '\n') {
            while (getchar() != '\n');
            printf("Invalid input! Range: %d-%d\n", min, max);
        } else if (choice < min || choice > max) {
            printf("Invalid input! Range: %d-%d\n", min, max);
        } else {
            return choice;
        }
    }
}

void displayControlPanel(const ToasterState *t) {
    const char *modeStr;
    switch (t->mode) {
        case MODE_STANDBY:     modeStr = "STANDBY"; break;
        case MODE_TOASTING:    modeStr = "TOASTING"; break;
        case MODE_FINISHED:    modeStr = "FINISHED"; break;
        case MODE_CANCELLED:   modeStr = "CANCELLED"; break;
        case MODE_SAFETY_HALT: modeStr = "SAFETY HALT"; break;
        default:               modeStr = "UNKNOWN"; break;
    }

    printf("\n========================================\n");
    printf(" %s (%dW) | State: [%s]\n", t->name, t->power_watts, modeStr);
    printf("========================================\n");
    printf(" Bread Status  : %s\n", t->bread_present ? "[YES]" : "[NO]");
    printf(" Crumb Tray    : %s (Cycles: %d/5)\n", t->crumb_tray_full ? "[FULL]" : "[CLEAN]", t->cycles_since_clean);
    printf(" Program       : %s\n", t->program_name);
    printf(" Browning Lvl  : %d / 6\n", t->browning_level);
    printf(" Duration      : %ds (Remaining: %ds)\n", t->initial_duration, t->remaining_time);
    printf("----------------------------------------\n");

    if (t->mode == MODE_SAFETY_HALT) {
        printf(" [SAFETY HALT] %s\n", t->safety_message);
        printf("----------------------------------------\n");
    }

    printf(" Available Actions:\n");
    switch (t->mode) {
        case MODE_STANDBY:
            printf(" 1. Insert / Remove Bread\n");
            printf(" 2. Empty Crumb Tray\n");
            printf(" 3. Set Browning Level (1-6)\n");
            printf(" 4. Select Mode (Normal / Defrost / Reheat)\n");
            printf(" 5. Press Lever Down (Start)\n");
            printf(" 6. View Usage History\n");
            printf(" 7. Turn Off Appliance\n");
            break;

        case MODE_TOASTING:
            printf(" 1. Run One Second (Step)\n");
            printf(" 2. Press Cancel Button\n");
            break;

        case MODE_FINISHED:
        case MODE_CANCELLED:
            printf(" 1. Acknowledge & Return to Standby\n");
            break;

        case MODE_SAFETY_HALT:
            printf(" 1. Empty Crumb Tray\n");
            printf(" 2. Acknowledge & Return to Standby\n");
            break;
    }
    printf("========================================\n");
}

int main() {
    ToasterState toaster;
    UsageRecord history[MAX_HISTORY];
    int history_count = 0;
    const char programNames[3][20] = {"Normal", "Defrost", "Reheat"};
    int running = 1;

    initToaster(&toaster, "Smart Electronic Toaster", 900);

    while (running) {
        displayControlPanel(&toaster);

        if (toaster.mode == MODE_STANDBY) {
            int choice = getValidatedChoice(1, 7);
            switch (choice) {
                case 1:
                    toaster.bread_present = !toaster.bread_present;
                    printf("Bread status updated: %s\n", toaster.bread_present ? "[YES]" : "[NO]");
                    break;
                case 2:
                    toaster.crumb_tray_full = 0;
                    toaster.cycles_since_clean = 0;
                    printf("Crumb tray emptied: [CLEAN]\n");
                    break;
                case 3: {
                    printf("Select Browning Level:\n");
                    int lvl = getValidatedChoice(1, 6);
                    setBrowningLevel(&toaster, lvl);
                    break;
                }
                case 4: {
                    printf("1. Normal | 2. Defrost | 3. Reheat\n");
                    int prog = getValidatedChoice(1, 3);
                    setToastProgram(&toaster, (ToastProgram)(prog - 1), programNames);
                    break;
                }
                case 5:
                    pressLeverDown(&toaster);
                    break;
                case 6:
                    displayUsageHistory(history, history_count, toaster.power_watts);
                    break;
                case 7:
                    printf("Powering off. Goodbye!\n");
                    running = 0;
                    break;
            }
        } else if (toaster.mode == MODE_TOASTING) {
            int choice = getValidatedChoice(1, 2);
            if (choice == 1) {
                simulateOneSecond(&toaster, history, &history_count, MAX_HISTORY);
            } else {
                cancelToasting(&toaster, history, &history_count, MAX_HISTORY);
            }
        } else if (toaster.mode == MODE_SAFETY_HALT) {
            int choice = getValidatedChoice(1, 2);
            if (choice == 1) {
                toaster.crumb_tray_full = 0;
                toaster.cycles_since_clean = 0;
                printf("Crumb tray emptied: [CLEAN]\n");
            }
            toaster.mode = MODE_STANDBY;
            toaster.safety_message[0] = '\0';
        } else {
            getValidatedChoice(1, 1);
            toaster.mode = MODE_STANDBY;
        }
    }

    return 0;
}
