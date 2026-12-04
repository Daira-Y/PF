#include "history.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>

#include "esp_log.h"
#include "esp_timer.h"
#include "esp_spiffs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "history";

#define HIST_SAMPLES_MAX 96
#define HIST_EVENTS_MAX  32
#define HIST_ALARMS_MAX  32

#define HIST_MOUNT_POINT "/spiffs"
#define HIST_PARTITION   "storage"
#define HIST_FILE_MAGIC  0x48495354u /* HIST */
#define HIST_FILE_VER    1
#define HIST_MAX_FILES   8
#define HIST_MAX_BYTES   (2u * 1024u * 1024u)
#define HIST_BATCH       8
#define HIST_FLUSH_MS    2000

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint16_t version;
    uint16_t rec_size;
} hist_file_hdr_t;

typedef struct __attribute__((packed)) {
    uint8_t  type;      /* 1 muestra, 2 evento, 3 alarma */
    uint8_t  sensor;
    uint8_t  level;
    uint8_t  prev_state;
    uint8_t  state;
    uint8_t  valid;
    uint8_t  reserved[2];
    uint32_t epoch;
    float    value;
    int32_t  ivalue;
    char     id[HISTORY_ID_MAX];
    char     name[HISTORY_NAME_MAX];
    char     text[HISTORY_TEXT_MAX];
} hist_disk_t;

typedef struct {
    uint32_t seq;
    history_sample_t rec;
} sample_slot_t;

typedef struct {
    uint32_t seq;
    history_event_t rec;
} event_slot_t;

typedef struct {
    uint32_t seq;
    history_alarm_t rec;
} alarm_slot_t;

typedef struct {
    uint32_t day;
    uint32_t size;
    char path[40];
} hist_file_t;

static sample_slot_t s_samples[HIST_SAMPLES_MAX];
static size_t s_sample_head;
static size_t s_sample_count;

static event_slot_t s_events[HIST_EVENTS_MAX];
static size_t s_event_head;
static size_t s_event_count;

static alarm_slot_t s_alarms[HIST_ALARMS_MAX];
static size_t s_alarm_head;
static size_t s_alarm_count;

static SemaphoreHandle_t s_lock;
static TaskHandle_t s_writer;
static bool s_inited;
static bool s_storage;
static uint32_t s_next_seq = 1;
static uint32_t s_flushed_seq;
static uint32_t s_version;

static hist_disk_t s_batch[HIST_BATCH];

static void insert_sample_locked(const history_sample_t *r)
{
    sample_slot_t *slot = &s_samples[s_sample_head];
    slot->seq = s_next_seq++;
    slot->rec = *r;
    s_sample_head = (s_sample_head + 1) % HIST_SAMPLES_MAX;
    if (s_sample_count < HIST_SAMPLES_MAX) {
        s_sample_count++;
    }
    s_version++;
}

static void insert_event_locked(const history_event_t *r)
{
    event_slot_t *slot = &s_events[s_event_head];
    slot->seq = s_next_seq++;
    slot->rec = *r;
    s_event_head = (s_event_head + 1) % HIST_EVENTS_MAX;
    if (s_event_count < HIST_EVENTS_MAX) {
        s_event_count++;
    }
    s_version++;
}

static void insert_alarm_locked(const history_alarm_t *r)
{
    alarm_slot_t *slot = &s_alarms[s_alarm_head];
    slot->seq = s_next_seq++;
    slot->rec = *r;
    s_alarm_head = (s_alarm_head + 1) % HIST_ALARMS_MAX;
    if (s_alarm_count < HIST_ALARMS_MAX) {
        s_alarm_count++;
    }
    s_version++;
}

static void lock(void)
{
    if (s_lock) {
        xSemaphoreTake(s_lock, portMAX_DELAY);
    }
}

static void unlock(void)
{
    if (s_lock) {
        xSemaphoreGive(s_lock);
    }
}

static void file_path_for_day(uint32_t day, char *out, size_t len)
{
    snprintf(out, len, HIST_MOUNT_POINT "/h%05lu.bin", (unsigned long)day);
}

static bool parse_day(const char *name, uint32_t *day)
{
    if (!name || name[0] != 'h') {
        return false;
    }
    char *end = NULL;
    unsigned long v = strtoul(name + 1, &end, 10);
    if (end == name + 1 || strcmp(end, ".bin") != 0) {
        return false;
    }
    *day = (uint32_t)v;
    return true;
}

static int collect_files(hist_file_t *out, int max)
{
    DIR *dir = opendir(HIST_MOUNT_POINT);
    if (!dir) {
        return 0;
    }

    int n = 0;
    struct dirent *ent;
    while ((ent = readdir(dir)) != NULL && n < max) {
        uint32_t day;
        if (!parse_day(ent->d_name, &day)) {
            continue;
        }
        snprintf(out[n].path, sizeof(out[n].path), HIST_MOUNT_POINT "/%.31s", ent->d_name);
        out[n].day = day;
        struct stat st;
        out[n].size = (stat(out[n].path, &st) == 0) ? (uint32_t)st.st_size : 0;
        n++;
    }
    closedir(dir);

    for (int i = 1; i < n; i++) {
        hist_file_t key = out[i];
        int j = i - 1;
        while (j >= 0 && out[j].day > key.day) {
            out[j + 1] = out[j];
            j--;
        }
        out[j + 1] = key;
    }
    return n;
}

static void purge_files(void)
{
    hist_file_t files[HIST_MAX_FILES * 2];
    int n = collect_files(files, (int)(sizeof(files) / sizeof(files[0])));

    time_t now = time(NULL);
    uint32_t today = now > 0 ? (uint32_t)((uint64_t)now / 86400ULL) : 0;

    /* Retencion de 7 dias. Los ficheros sin hora (dia 0) se conservan. */
    if (today > 0) {
        for (int i = 0; i < n; i++) {
            if (files[i].day != 0 && files[i].day + 7 <= today) {
                remove(files[i].path);
                files[i].size = 0;
            }
        }
    }

    int count = 0;
    uint64_t total = 0;
    for (int i = 0; i < n; i++) {
        if (files[i].size > 0) {
            count++;
            total += files[i].size;
        }
    }

    for (int i = 0; i < n && (count > HIST_MAX_FILES || total > HIST_MAX_BYTES); i++) {
        if (files[i].size == 0 || files[i].day == today) {
            continue;
        }
        remove(files[i].path);
        total -= files[i].size;
        files[i].size = 0;
        count--;
    }
}

static void load_files(void)
{
    hist_file_t files[HIST_MAX_FILES * 2];
    int n = collect_files(files, (int)(sizeof(files) / sizeof(files[0])));

    for (int i = 0; i < n; i++) {
        FILE *f = fopen(files[i].path, "rb");
        if (!f) {
            continue;
        }
        hist_file_hdr_t hdr;
        if (fread(&hdr, sizeof(hdr), 1, f) != 1 ||
            hdr.magic != HIST_FILE_MAGIC || hdr.version != HIST_FILE_VER ||
            hdr.rec_size != sizeof(hist_disk_t)) {
            fclose(f);
            continue;
        }

        hist_disk_t d;
        while (fread(&d, sizeof(d), 1, f) == 1) {
            if (d.type == 1) {
                history_sample_t r = {
                    .epoch = d.epoch, .sensor = d.sensor, .valid = d.valid != 0,
                    .value = d.value,
                };
                insert_sample_locked(&r);
            } else if (d.type == 2) {
                history_event_t r;
                memset(&r, 0, sizeof(r));
                r.epoch = d.epoch;
                r.kind = d.sensor;
                r.level = d.level;
                r.value = d.ivalue;
                memcpy(r.text, d.text, sizeof(r.text));
                r.text[sizeof(r.text) - 1] = '\0';
                insert_event_locked(&r);
            } else if (d.type == 3) {
                history_alarm_t r;
                memset(&r, 0, sizeof(r));
                r.epoch = d.epoch;
                r.sensor = d.sensor;
                r.prev_state = d.prev_state;
                r.state = d.state;
                r.valid = d.valid != 0;
                r.value = d.value;
                memcpy(r.id, d.id, sizeof(r.id));
                memcpy(r.name, d.name, sizeof(r.name));
                r.id[sizeof(r.id) - 1] = '\0';
                r.name[sizeof(r.name) - 1] = '\0';
                insert_alarm_locked(&r);
            }
        }
        fclose(f);
    }

    s_flushed_seq = s_next_seq > 0 ? s_next_seq - 1 : 0;
}

static void write_batch(void)
{
    if (!s_storage) {
        return;
    }

    size_t n = 0;
    lock();
    for (size_t k = 0; k < HIST_BATCH; k++) {
        uint32_t best_seq = 0;
        int best_type = 0;
        size_t best_idx = 0;

        for (size_t i = 0; i < s_sample_count; i++) {
            size_t idx = (s_sample_head + HIST_SAMPLES_MAX - 1 - i) % HIST_SAMPLES_MAX;
            uint32_t seq = s_samples[idx].seq;
            if (seq > s_flushed_seq && (best_seq == 0 || seq < best_seq)) {
                best_seq = seq;
                best_type = 1;
                best_idx = idx;
            }
        }
        for (size_t i = 0; i < s_event_count; i++) {
            size_t idx = (s_event_head + HIST_EVENTS_MAX - 1 - i) % HIST_EVENTS_MAX;
            uint32_t seq = s_events[idx].seq;
            if (seq > s_flushed_seq && (best_seq == 0 || seq < best_seq)) {
                best_seq = seq;
                best_type = 2;
                best_idx = idx;
            }
        }
        for (size_t i = 0; i < s_alarm_count; i++) {
            size_t idx = (s_alarm_head + HIST_ALARMS_MAX - 1 - i) % HIST_ALARMS_MAX;
            uint32_t seq = s_alarms[idx].seq;
            if (seq > s_flushed_seq && (best_seq == 0 || seq < best_seq)) {
                best_seq = seq;
                best_type = 3;
                best_idx = idx;
            }
        }

        if (best_seq == 0) {
            break;
        }

        hist_disk_t *d = &s_batch[n++];
        memset(d, 0, sizeof(*d));
        if (best_type == 1) {
            const history_sample_t *r = &s_samples[best_idx].rec;
            d->type = 1;
            d->sensor = r->sensor;
            d->valid = r->valid ? 1 : 0;
            d->epoch = r->epoch;
            d->value = r->value;
        } else if (best_type == 2) {
            const history_event_t *r = &s_events[best_idx].rec;
            d->type = 2;
            d->sensor = r->kind;
            d->level = r->level;
            d->epoch = r->epoch;
            d->ivalue = r->value;
            memcpy(d->text, r->text, sizeof(d->text));
        } else {
            const history_alarm_t *r = &s_alarms[best_idx].rec;
            d->type = 3;
            d->sensor = r->sensor;
            d->prev_state = r->prev_state;
            d->state = r->state;
            d->valid = r->valid ? 1 : 0;
            d->epoch = r->epoch;
            d->value = r->value;
            memcpy(d->id, r->id, sizeof(d->id));
            memcpy(d->name, r->name, sizeof(d->name));
        }
        s_flushed_seq = best_seq;
    }
    unlock();

    if (n == 0) {
        return;
    }

    FILE *f = NULL;
    uint32_t cur_day = UINT32_MAX;
    for (size_t i = 0; i < n; i++) {
        uint32_t day = s_batch[i].epoch / 86400u;
        if (f == NULL || day != cur_day) {
            if (f) {
                fclose(f);
            }
            char path[40];
            file_path_for_day(day, path, sizeof(path));
            struct stat st;
            if (stat(path, &st) == 0 && st.st_size > (off_t)(HIST_MAX_BYTES / 2)) {
                /* No dejar crecer sin limite un fichero (p. ej. sin hora). */
                return;
            }
            f = fopen(path, "ab");
            if (!f) {
                ESP_LOGW(TAG, "No se pudo abrir %s", path);
                return;
            }
            fseek(f, 0, SEEK_END);
            if (ftell(f) <= 0) {
                hist_file_hdr_t hdr = {
                    .magic = HIST_FILE_MAGIC,
                    .version = HIST_FILE_VER,
                    .rec_size = sizeof(hist_disk_t),
                };
                fwrite(&hdr, sizeof(hdr), 1, f);
            }
            cur_day = day;
        }
        fwrite(&s_batch[i], sizeof(s_batch[i]), 1, f);
    }
    if (f) {
        fclose(f);
    }
}

static void writer_task(void *arg)
{
    (void)arg;
    uint32_t cycles = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(HIST_FLUSH_MS));
        write_batch();
        if (++cycles >= 300) { /* cada ~10 min */
            cycles = 0;
            purge_files();
        }
    }
}

esp_err_t history_init(void)
{
    if (s_inited) {
        return ESP_OK;
    }
    s_inited = true;

    s_lock = xSemaphoreCreateMutex();

    esp_vfs_spiffs_conf_t conf = {
        .base_path = HIST_MOUNT_POINT,
        .partition_label = HIST_PARTITION,
        .max_files = 3,
        .format_if_mount_failed = true,
    };
    esp_err_t err = esp_vfs_spiffs_register(&conf);
    if (err == ESP_OK) {
        s_storage = true;
        size_t total_bytes = 0;
        size_t used_bytes = 0;
        if (esp_spiffs_info(HIST_PARTITION, &total_bytes, &used_bytes) == ESP_OK) {
            ESP_LOGI(TAG, "storage montado: %u/%u KB usados",
                     (unsigned)(used_bytes / 1024), (unsigned)(total_bytes / 1024));
        } else {
            ESP_LOGI(TAG, "storage montado");
        }
    } else {
        s_storage = false;
        ESP_LOGW(TAG, "storage no disponible (%s); historial solo en RAM", esp_err_to_name(err));
    }

    if (s_storage) {
        purge_files();
        load_files();
    }

    if (xTaskCreate(writer_task, "hist_writer", 4096, NULL, 1, &s_writer) != pdPASS) {
        ESP_LOGW(TAG, "No se pudo crear la tarea de persistencia");
    }
    return ESP_OK;
}

static void ensure_ready(void)
{
    if (!s_inited) {
        history_init();
    }
}

void history_record_sample(uint8_t sensor, float value, bool valid)
{
    ensure_ready();
    history_sample_t r = {
        .epoch = (uint32_t)time(NULL),
        .sensor = sensor,
        .valid = valid,
        .value = value,
    };
    lock();
    insert_sample_locked(&r);
    unlock();
}

void history_record_event(uint8_t kind, uint8_t level, const char *text, int32_t value)
{
    ensure_ready();
    history_event_t r;
    memset(&r, 0, sizeof(r));
    r.epoch = (uint32_t)time(NULL);
    r.kind = kind;
    r.level = level;
    r.value = value;
    if (text) {
        snprintf(r.text, sizeof(r.text), "%s", text);
    }
    lock();
    insert_event_locked(&r);
    unlock();
}

void history_record_alarm(const char *id, const char *name, uint8_t sensor,
                          uint8_t prev_state, uint8_t state, float value,
                          bool valid, uint32_t epoch)
{
    ensure_ready();
    history_alarm_t r;
    memset(&r, 0, sizeof(r));
    r.epoch = epoch ? epoch : (uint32_t)time(NULL);
    r.sensor = sensor;
    r.prev_state = prev_state;
    r.state = state;
    r.valid = valid;
    r.value = value;
    if (id) {
        snprintf(r.id, sizeof(r.id), "%s", id);
    }
    if (name) {
        snprintf(r.name, sizeof(r.name), "%s", name);
    }
    lock();
    insert_alarm_locked(&r);
    unlock();
}

typedef struct {
    char source[16];
    int  last_level;
    bool used;
} diag_note_t;

static diag_note_t s_diag_notes[8];

void history_note_diag(const char *source, int level, const char *text)
{
    if (!source || !source[0]) {
        return;
    }

    bool record = false;
    lock();
    diag_note_t *slot = NULL;
    for (size_t i = 0; i < sizeof(s_diag_notes) / sizeof(s_diag_notes[0]); i++) {
        if (s_diag_notes[i].used && strcmp(s_diag_notes[i].source, source) == 0) {
            slot = &s_diag_notes[i];
            break;
        }
    }
    if (!slot) {
        for (size_t i = 0; i < sizeof(s_diag_notes) / sizeof(s_diag_notes[0]); i++) {
            if (!s_diag_notes[i].used) {
                slot = &s_diag_notes[i];
                slot->used = true;
                snprintf(slot->source, sizeof(slot->source), "%s", source);
                slot->last_level = -1;
                break;
            }
        }
    }
    if (slot && slot->last_level != level) {
        record = (level >= HISTORY_LEVEL_WARN);
        slot->last_level = level;
    }
    unlock();

    if (record) {
        history_record_event(0 /* EVENT_KIND_SYSTEM */, (uint8_t)level, text, 0);
    }
}

static bool epoch_matches(uint32_t epoch, const history_filter_t *f)
{
    if (!f) {
        return true;
    }
    if (f->since_epoch == 0) {
        return true;
    }
    return epoch != 0 && epoch >= f->since_epoch;
}

size_t history_samples_query(const history_filter_t *filter, history_sample_t *out, size_t max)
{
    if (!out || max == 0) {
        return 0;
    }
    size_t n = 0;
    lock();
    for (size_t i = 0; i < s_sample_count && n < max; i++) {
        size_t idx = (s_sample_head + HIST_SAMPLES_MAX - 1 - i) % HIST_SAMPLES_MAX;
        const history_sample_t *r = &s_samples[idx].rec;
        if (filter && filter->sensor >= 0 && r->sensor != (uint8_t)filter->sensor) {
            continue;
        }
        if (!epoch_matches(r->epoch, filter)) {
            continue;
        }
        out[n++] = *r;
    }
    unlock();
    return n;
}

size_t history_events_query(const history_filter_t *filter, history_event_t *out, size_t max)
{
    if (!out || max == 0) {
        return 0;
    }
    size_t n = 0;
    lock();
    for (size_t i = 0; i < s_event_count && n < max; i++) {
        size_t idx = (s_event_head + HIST_EVENTS_MAX - 1 - i) % HIST_EVENTS_MAX;
        const history_event_t *r = &s_events[idx].rec;
        if (!epoch_matches(r->epoch, filter)) {
            continue;
        }
        out[n++] = *r;
    }
    unlock();
    return n;
}

size_t history_alarms_query(const history_filter_t *filter, history_alarm_t *out, size_t max)
{
    if (!out || max == 0) {
        return 0;
    }
    size_t n = 0;
    lock();
    for (size_t i = 0; i < s_alarm_count && n < max; i++) {
        size_t idx = (s_alarm_head + HIST_ALARMS_MAX - 1 - i) % HIST_ALARMS_MAX;
        const history_alarm_t *r = &s_alarms[idx].rec;
        if (filter && filter->sensor >= 0 && r->sensor != (uint8_t)filter->sensor) {
            continue;
        }
        if (!epoch_matches(r->epoch, filter)) {
            continue;
        }
        out[n++] = *r;
    }
    unlock();
    return n;
}

uint32_t history_version(void)
{
    return s_version;
}

bool history_storage_ready(void)
{
    return s_storage;
}
