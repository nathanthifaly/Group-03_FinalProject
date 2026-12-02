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

UsageRecord history[MAX_HISTORY];
int history_count = 0;

void initToaster(ToasterState *t, const char *name, int watts){
    // Need to set name, power_watts, default mode (MODE_STANDBY), and program (PROG_NORMAL)
    // Set the default browning_level (1-6), initial_duration, and remaining_time
    // Set the bread_present = 0, crumb_tray_full = 0, cycles_since_cloean = 0, is_safe = 1, empy safety_message
}

init checkSafetyConditions(ToasterState *t){
    // If cycles_since_clean >= 5, set crumb_tray_full = 1
    // If crumb_tray_full == 1, set is_safe = 0, copy message to the safety_message
    // If bread_present == 0, then set is_safe = 0, copy "Cannot start: No bread loaded in slots" to safety_message
    // Default case -> set is_safe = 1, clear safety_message, return 1
    return 0;
}