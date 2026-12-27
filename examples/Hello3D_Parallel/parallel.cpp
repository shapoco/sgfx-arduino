#include "parallel.hpp"

#include <Arduino.h>

#include <atomic>

using namespace shapoco;

// Both cores draw strips until all buffers are full. Then the second core, and it
// alone, sends them, while the first one draws into the buffers that come free. When
// all strips are drawn, run() returns and the first core can prepare the next
// frame while the last strips are still being sent.

static void (*currentJob)(int core) = nullptr;
static std::atomic<bool> jobStarted{false};

static void workerStep();

// ---------------------------------------------------------------------------
// What depends on the board:
//   lock(), unlock()      a critical section between the cores
//   allocatePixels()      memory for the strips
//   startWorker()         have the second core call workerStep() again and again
//   onWorker()            is this the second core?
//   wakeWorker(), sleepWorker()  for the second core: there may be work / wait
//                         for that
//   wakeMain(), sleepMain()      the same for the first core
//
// A sleep may end early, but a wake just before it must not be lost.

#if defined(ARDUINO_ARCH_ESP32)

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static void lock(void *) { portENTER_CRITICAL(&mux); }
static void unlock(void *) { portEXIT_CRITICAL(&mux); }

// Internal RAM: malloc() may return the slower PSRAM
static void *allocatePixels(size_t bytes) {
  return heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA | MALLOC_CAP_8BIT);
}

static SemaphoreHandle_t mainSignal = nullptr;
static void wakeMain() { xSemaphoreGive(mainSignal); }
static void sleepMain() { xSemaphoreTake(mainSignal, portMAX_DELAY); }

#if defined(CONFIG_FREERTOS_UNICORE)
static bool startWorker() { return (mainSignal = xSemaphoreCreateBinary()) != nullptr; }
static bool onWorker() { return true; }
static void wakeWorker() {}
static void sleepWorker() {}
#else
static TaskHandle_t worker = nullptr;

static void workerTask(void *) {
  uint32_t rested = millis();
  for (;;) {
    workerStep();
    // With a slow display this core never waits. Its idle task must run now and
    // then all the same, or the watchdog resets the chip
    if (millis() - rested >= 1000) {
      vTaskDelay(1);
      rested = millis();
    }
  }
}

static bool startWorker() {
  mainSignal = xSemaphoreCreateBinary();
  return mainSignal &&
         xTaskCreatePinnedToCore(workerTask, "parallel", 8192, nullptr, 1, &worker, 1 - xPortGetCoreID()) == pdPASS;
}
static bool onWorker() { return xTaskGetCurrentTaskHandle() == worker; }
static void wakeWorker() { xTaskNotifyGive(worker); }
static void sleepWorker() { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }
#endif

#elif defined(ARDUINO_ARCH_RP2040)

#include <hardware/sync.h>
#include <pico/critical_section.h>

static critical_section_t section;
static void lock(void *) { critical_section_enter_blocking(&section); }
static void unlock(void *) { critical_section_exit(&section); }

static void *allocatePixels(size_t bytes) { return malloc(bytes); }

static std::atomic<bool> workerStarted{false};

// 8 KB of stack for each core instead of 4 KB
bool core1_separate_stack = true;

// arduino-pico runs loop1() on the second core, from the start
void loop1() {
  if (workerStarted.load()) workerStep();
}

static bool startWorker() {
  critical_section_init(&section);
  workerStarted.store(true);
  return true;
}
static bool onWorker() { return get_core_num() == 1; }
static void wakeWorker() { __sev(); }
static void sleepWorker() { __wfe(); }
static void wakeMain() { __sev(); }
static void sleepMain() { __wfe(); }

#else  // one core

static void lock(void *) {}
static void unlock(void *) {}
static void *allocatePixels(size_t bytes) { return malloc(bytes); }
static bool startWorker() { return true; }
static bool onWorker() { return true; }
static void wakeWorker() {}
static void sleepWorker() {}
static void wakeMain() {}
static void sleepMain() {}

#endif

// ---------------------------------------------------------------------------
// The same on every board

static gfx2d::StripQueue queue;
static parallel::WriteFunction writeRows = nullptr;

// The strips to send, in order
static gfx2d::Strip toSend[parallel::STRIPS];
static std::atomic<uint32_t> addedCount{0}, sentCount{0};
static std::atomic<bool> frameDrawn{false};  // the last strip of the frame is among them

static void sendStrips() {
  for (uint32_t i; (i = sentCount.load()) != addedCount.load();) {
    // Finish the job first, for which run() waits; workerStep() sends the rest
    if (jobStarted.load() && frameDrawn.load()) return;
    const gfx2d::Strip strip = toSend[i % parallel::STRIPS];
    writeRows(strip.y, strip.target.height, (uint16_t *)strip.target.pixels);
    sentCount.store(i + 1);
    queue.sent();  // its buffer can be drawn into again
    wakeMain();
  }
}

// Called by the queue, on either core, when the next strip in order is drawn. It
// must return at once: the queue passes on no other strip until then
static void addStrip(void *, const gfx2d::Strip &strip) {
  const uint32_t i = addedCount.load();
  toSend[i % parallel::STRIPS] = strip;
  addedCount.store(i + 1);
  if (strip.last) frameDrawn.store(true);
  if (!onWorker()) wakeWorker();
}

// Called by the queue when a core has no strip to draw into
static void waitFree(void *) {
  if (!onWorker()) {
    sleepMain();
  } else if (sentCount.load() != addedCount.load()) {
    sendStrips();
  } else {
    sleepWorker();
  }
}

// The second core
static void workerStep() {
  if (jobStarted.load()) {
    currentJob(1);
    jobStarted.store(false);
    wakeMain();
  }
  sendStrips();
  if (!jobStarted.load() && sentCount.load() == addedCount.load()) sleepWorker();
}

bool parallel::begin(int width, WriteFunction write) {
  constexpr gfx2d::PixelFormat FORMAT = gfx2d::PixelFormat::RGB565_SWAPPED;
  writeRows = write;

  gfx2d::StripQueue::Config config = {};
  config.format = FORMAT;
  config.width = width;
  config.rows = STRIP_ROWS;
  config.strips = STRIPS;
  config.pixels = allocatePixels(gfx2d::StripQueue::pixelBytes(FORMAT, width, STRIP_ROWS, STRIPS));
  config.port.lock = lock;
  config.port.unlock = unlock;
  config.port.send = addStrip;
  config.port.wait = waitFree;
  config.port.maxInFlight = STRIPS;
  return config.pixels && queue.init(config) && startWorker();
}

gfx2d::StripQueue &parallel::strips() { return queue; }

void parallel::run(void (*job)(int core)) {
  if (CORES > 1) {
    currentJob = job;
    frameDrawn.store(false);
    jobStarted.store(true);
    wakeWorker();
  }
  job(0);
  while (jobStarted.load()) sleepMain();
  if (CORES == 1) sendStrips();
}
