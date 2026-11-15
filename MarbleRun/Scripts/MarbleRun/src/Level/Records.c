#include "Records.h"

#include <PandaScript.h>

#include <stdio.h>

enum { LEVELS = 16 };

// The file of the records in the folder the system gives the game for what it keeps: a line for a
// level, its number, seconds and gems.
static FILE *open_records(const char *mode) {
    BBString folder = bamboo_application_api_get_persistent_data_path();
    char path[1024];
    snprintf(path, sizeof(path), "%s/records.txt", folder.bytes);
    bamboo_string_release(folder);
    return fopen(path, mode);
}

static void read_records(Run records[LEVELS]) {
    FILE *file = open_records("r");
    if (file == NULL) {
        return; // the game was never finished here
    }
    int level;
    Run run = {0};
    while (fscanf(file, "%d %f %d %d", &level, &run.seconds, &run.gems, &run.allGems) == 4) {
        if (level >= 0 && level < LEVELS) {
            records[level] = run;
        }
    }
    fclose(file);
}

static void write_records(const Run records[LEVELS]) {
    FILE *file = open_records("w");
    if (file == NULL) {
        panda_log_warning("The records are not kept: the folder of the game cannot be written to.");
        return;
    }
    for (int level = 0; level < LEVELS; level++) {
        const Run run = records[level];
        if (run.seconds > 0) {
            fprintf(file, "%d %.3f %d %d\n", level, run.seconds, run.gems, run.allGems);
        }
    }
    fclose(file);
}

// More gems are better than less time.
static bool is_better(Run run, Run than) {
    if (than.seconds <= 0) {
        return true;
    }
    return run.gems != than.gems ? run.gems > than.gems : run.seconds < than.seconds;
}

Run records_better(int32_t level, Run run) {
    Run records[LEVELS] = {0};
    if (level < 0 || level >= LEVELS) {
        return run;
    }
    read_records(records);
    if (is_better(run, records[level])) {
        records[level] = run;
        write_records(records);
    }
    return records[level];
}
