#include <Arduino.h>
#include <time.h>
#include <sys/time.h>

#define RELAY_PIN   15
#define BUTTON_PIN  4
#define LED_PIN     2
#define ALARM_HOUR  7
#define ALARM_MIN   0

typedef struct {
    int on_ms;
    int off_ms;
    int duration_s;
} shock_stage_t;

static const shock_stage_t stages[] = {
    {.on_ms = 10, .off_ms = 990, .duration_s = 30},
    {.on_ms = 10, .off_ms = 490, .duration_s = 30},
    {.on_ms = 10, .off_ms = 240, .duration_s = 30},
    {.on_ms = 10, .off_ms = 115, .duration_s = 30},
    {.on_ms = 10, .off_ms = 40,  .duration_s = 60},
};

static void set_time(int hour, int min, int sec) {
    struct tm timeinfo;
    timeinfo.tm_year  = 124;
    timeinfo.tm_mon   = 0;
    timeinfo.tm_mday  = 1;
    timeinfo.tm_hour  = hour;
    timeinfo.tm_min   = min;
    timeinfo.tm_sec   = sec;
    timeinfo.tm_isdst = -1;
    time_t t = mktime(&timeinfo);
    struct timeval tv = { .tv_sec = t };
    settimeofday(&tv, NULL);
}

static bool is_alarm_time(void) {
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    return (t->tm_hour == ALARM_HOUR && t->tm_min == ALARM_MIN);
}

static bool button_pressed(void) {
    return digitalRead(BUTTON_PIN) == LOW;
}

static void relay_set(bool on) {
    digitalWrite(RELAY_PIN, on ? HIGH : LOW);
    digitalWrite(LED_PIN,   on ? HIGH : LOW);
}

static void startup_burst(void) {
    Serial.println("Startup burst!");
    for (int i = 0; i < 3; i++) {
        relay_set(true);
        delay(10);
        relay_set(false);
        delay(300);
    }
}

static void run_alarm(void) {
    int num_stages = sizeof(stages) / sizeof(stages[0]);
    for (int i = 0; i < num_stages; i++) {
        const shock_stage_t *stage = &stages[i];
        int elapsed_ms = 0;

        Serial.print("Stage ");
        Serial.println(i + 1);

        while (elapsed_ms < stage->duration_s * 1000) {
            if (button_pressed()) {
                relay_set(false);
                Serial.println("Alarm stopped!");
                return;
            }
            relay_set(true);
            delay(stage->on_ms);
            relay_set(false);
            delay(stage->off_ms);
            elapsed_ms += stage->on_ms + stage->off_ms;
        }
    }
    relay_set(false);
    Serial.println("All stages done!");
}

void setup() {
    Serial.begin(115200);
    pinMode(RELAY_PIN, OUTPUT);
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
    relay_set(false);
    set_time(0, 0, 0);
    Serial.println("Shock alarm ready");
    startup_burst();
}

void loop() {
    if (is_alarm_time()) {
        Serial.println("Alarm triggering!");
        run_alarm();
        delay(60000);
    }
    // LED heartbeat so you know the ESP32 is running
    digitalWrite(LED_PIN, HIGH);
    delay(50);
    digitalWrite(LED_PIN, LOW);
    delay(950);
}