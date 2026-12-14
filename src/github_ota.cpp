#include "github_ota.h"
#include "board_crowpanel21.h"
#include "config.h"
#include "servo42c.h"

#include <ArduinoJson.h>
#include <Preferences.h>
#include <Update.h>
#include <WiFi.h>
#include <esp_crt_bundle.h>
#include <esp_http_client.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <mbedtls/sha256.h>

namespace {

constexpr size_t MIN_FIRMWARE_BYTES = 100000U;
constexpr size_t MAX_FIRMWARE_BYTES = 6291456U;
constexpr size_t MAX_MANIFEST_BYTES = 4096U;
constexpr uint32_t OTA_TASK_STACK_BYTES = 10240U;

struct ManifestData {
  String version;
  String tag;
  String sha256;
  String url;
  String notes;
  String builtAt;
  size_t size = 0;
};

struct ManifestFetchCtx {
  String body;
  bool tooLarge = false;
};

struct FirmwareStreamCtx {
  size_t expectedSize = 0;
  size_t bytesWritten = 0;
  size_t lastYieldBytes = 0;
  uint8_t lastPct = 0;
  mbedtls_sha256_context shaCtx;
  String error;
  bool aborted = false;
};

SemaphoreHandle_t gMutex = nullptr;
GithubOta::Status gStatus;
bool gDisplayStopped = false;
Preferences gOtaPrefs;

void lockState() {
  if (gMutex != nullptr) {
    xSemaphoreTake(gMutex, portMAX_DELAY);
  }
}

void unlockState() {
  if (gMutex != nullptr) {
    xSemaphoreGive(gMutex);
  }
}

bool isValidRepoChar(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
}

bool isValidHex64(const String &s) {
  if (s.length() != 64U) {
    return false;
  }
  for (size_t i = 0; i < s.length(); ++i) {
    const char c = s.charAt(i);
    const bool ok = (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
    if (!ok) {
      return false;
    }
  }
  return true;
}

String buildManifestUrl(const String &repo, const String &channel) {
  if (channel == "nightly") {
    return "https://github.com/" + repo + "/releases/download/nightly/manifest.json";
  }
  return "https://github.com/" + repo + "/releases/latest/download/manifest.json";
}

esp_err_t manifestEventHandler(esp_http_client_event_t *evt) {
  if (evt == nullptr || evt->user_data == nullptr) {
    return ESP_OK;
  }
  auto *ctx = static_cast<ManifestFetchCtx *>(evt->user_data);
  if (evt->event_id == HTTP_EVENT_REDIRECT) {
    ctx->body = "";
    ctx->tooLarge = false;
  } else if (evt->event_id == HTTP_EVENT_ON_DATA) {
    const int code = esp_http_client_get_status_code(evt->client);
    if (code != 200) {
      return ESP_OK;
    }
    if (evt->data == nullptr || evt->data_len <= 0) {
      return ESP_OK;
    }
    const size_t addLen = static_cast<size_t>(evt->data_len);
    if (ctx->body.length() + addLen > MAX_MANIFEST_BYTES) {
      ctx->tooLarge = true;
      return ESP_FAIL;
    }
    ctx->body.concat(static_cast<const char *>(evt->data), evt->data_len);
  }
  return ESP_OK;
}

bool fetchManifest(const String &repo, const String &channel, ManifestData &out, String &errOut) {
  const String manifestUrl = buildManifestUrl(repo, channel);
  Serial.printf("[GH-OTA] Fetching manifest (%s): %s\n", channel.c_str(), manifestUrl.c_str());

  ManifestFetchCtx ctx;
  ctx.body.reserve(1024);

  esp_http_client_config_t cfg = {};
  cfg.url = manifestUrl.c_str();
  cfg.method = HTTP_METHOD_GET;
  cfg.timeout_ms = 12000;
  cfg.buffer_size = 2048;
  cfg.buffer_size_tx = 1024;
  cfg.max_redirection_count = 6;
  cfg.user_agent = "GrindControl-OTA";
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.event_handler = manifestEventHandler;
  cfg.user_data = &ctx;

  esp_http_client_handle_t client = esp_http_client_init(&cfg);
  if (client == nullptr) {
    errOut = "http_init_failed";
    return false;
  }

  const esp_err_t err = esp_http_client_perform(client);
  const int statusCode = esp_http_client_get_status_code(client);
  esp_http_client_cleanup(client);

  if (ctx.tooLarge) {
    errOut = "manifest_too_large";
    return false;
  }
  if (err != ESP_OK) {
    Serial.printf("[GH-OTA] Manifest request failed: %s\n", esp_err_to_name(err));
    errOut = "tls_or_net_error";
    return false;
  }
  if (statusCode != 200) {
    errOut = (statusCode == 404) ? String("no_release_found") : ("http_" + String(statusCode));
    return false;
  }

  JsonDocument doc;
  const DeserializationError jsonErr = deserializeJson(doc, ctx.body);
  if (jsonErr) {
    errOut = "manifest_invalid_json";
    return false;
  }

  String ver = doc["version"] | "";
  ver.trim();
  if (ver.isEmpty() || ver.length() > 48U) {
    errOut = "manifest_invalid_version";
    return false;
  }

  String sha = doc["sha256"] | "";
  sha.trim();
  sha.toLowerCase();
  if (!isValidHex64(sha)) {
    errOut = "manifest_invalid_sha256";
    return false;
  }

  const uint64_t rawSize = doc["size"] | 0ULL;
  if (rawSize < MIN_FIRMWARE_BYTES || rawSize > MAX_FIRMWARE_BYTES) {
    errOut = "manifest_invalid_size";
    return false;
  }

  String tag = doc["tag"] | "";
  tag.trim();
  if (tag.length() > 48U) {
    tag = tag.substring(0, 48U);
  }

  String notes = doc["notes"] | "";
  notes.trim();
  if (notes.length() > 240U) {
    notes = notes.substring(0, 240U);
  }

  String builtAt = doc["built_at"] | "";
  builtAt.trim();
  if (builtAt.length() > 40U) {
    builtAt = builtAt.substring(0, 40U);
  }

  String url = doc["url"] | "";
  url.trim();
  if (url.isEmpty() && !tag.isEmpty()) {
    url = "https://github.com/" + repo + "/releases/download/" + tag + "/firmware.bin";
  }
  if (!GithubOta::isTrustedDownloadUrl(url)) {
    errOut = "url_untrusted";
    return false;
  }

  out.version = ver;
  out.tag = tag;
  out.sha256 = sha;
  out.url = url;
  out.notes = notes;
  out.builtAt = builtAt;
  out.size = static_cast<size_t>(rawSize);
  errOut = "";
  return true;
}

esp_err_t firmwareEventHandler(esp_http_client_event_t *evt) {
  if (evt == nullptr || evt->user_data == nullptr) {
    return ESP_OK;
  }
  auto *ctx = static_cast<FirmwareStreamCtx *>(evt->user_data);
  if (evt->event_id != HTTP_EVENT_ON_DATA) {
    return ESP_OK;
  }
  const int code = esp_http_client_get_status_code(evt->client);
  if (code != 200) {
    return ESP_OK;
  }
  if (ctx->aborted || evt->data == nullptr || evt->data_len <= 0) {
    return ctx->aborted ? ESP_FAIL : ESP_OK;
  }

  const uint8_t *bytes = static_cast<const uint8_t *>(evt->data);
  const size_t len = static_cast<size_t>(evt->data_len);

  if (ctx->bytesWritten == 0 && bytes[0] != 0xE9) {
    ctx->error = "invalid_esp_image";
    ctx->aborted = true;
    return ESP_FAIL;
  }
  if (ctx->bytesWritten + len > MAX_FIRMWARE_BYTES) {
    ctx->error = "too_large";
    ctx->aborted = true;
    return ESP_FAIL;
  }

  // Update::write expects a non-const uint8_t* even though it only reads from it
  const size_t written = Update.write(const_cast<uint8_t *>(bytes), len);
  if (written != len) {
    ctx->error = "flash_write_failed";
    ctx->aborted = true;
    return ESP_FAIL;
  }

  mbedtls_sha256_update(&ctx->shaCtx, bytes, len);
  ctx->bytesWritten += written;

  const uint8_t pct = static_cast<uint8_t>(
      min<uint64_t>(98ULL, (static_cast<uint64_t>(ctx->bytesWritten) * 98ULL) / ctx->expectedSize));
  if (pct != ctx->lastPct) {
    ctx->lastPct = pct;
    lockState();
    gStatus.progress = pct;
    unlockState();
  }

  if (ctx->bytesWritten - ctx->lastYieldBytes >= 16384U) {
    ctx->lastYieldBytes = ctx->bytesWritten;
    vTaskDelay(1);
  }
  return ESP_OK;
}

void checkTask(void * /*param*/) {
  lockState();
  const String repo = gStatus.repo;
  const String channel = gStatus.channel;
  unlockState();

  ManifestData manifest;
  String err;
  const bool ok = fetchManifest(repo, channel, manifest, err);

  lockState();
  gStatus.checking = false;
  if (ok) {
    gStatus.stage = "idle";
    gStatus.error = "";
    gStatus.checked = true;
    gStatus.latestVersion = manifest.version;
    gStatus.latestTag = manifest.tag;
    gStatus.latestSha256 = manifest.sha256;
    gStatus.latestUrl = manifest.url;
    gStatus.latestNotes = manifest.notes;
    gStatus.latestBuiltAt = manifest.builtAt;
    gStatus.latestSize = manifest.size;
    gStatus.updateAvailable = (manifest.version != FirmwareInfo::VERSION);
    Serial.printf("[GH-OTA] Check OK: latest=%s current=%s update=%s\n",
                  manifest.version.c_str(),
                  FirmwareInfo::VERSION,
                  gStatus.updateAvailable ? "yes" : "no");
  } else {
    gStatus.stage = "error";
    gStatus.error = err;
    gStatus.checked = true;
    gStatus.updateAvailable = false;
    gStatus.latestVersion = "";
    gStatus.latestTag = "";
    gStatus.latestSha256 = "";
    gStatus.latestUrl = "";
    gStatus.latestNotes = "";
    gStatus.latestBuiltAt = "";
    gStatus.latestSize = 0;
    Serial.printf("[GH-OTA] Check failed: %s\n", err.c_str());
  }
  unlockState();

  vTaskDelete(nullptr);
}

void installTask(void * /*param*/) {
  lockState();
  const String repo = gStatus.repo;
  const String channel = gStatus.channel;
  unlockState();

  ManifestData manifest;
  String err;
  if (!fetchManifest(repo, channel, manifest, err)) {
    lockState();
    gStatus.stage = "error";
    gStatus.error = err;
    gStatus.installing = false;
    gStatus.progress = 0;
    unlockState();
    vTaskDelete(nullptr);
    return;
  }

  if (Servo42C::isMoving()) {
    lockState();
    gStatus.stage = "error";
    gStatus.error = "motor_moving";
    gStatus.installing = false;
    gStatus.progress = 0;
    unlockState();
    vTaskDelete(nullptr);
    return;
  }

  lockState();
  gStatus.checked = true;
  gStatus.latestVersion = manifest.version;
  gStatus.latestTag = manifest.tag;
  gStatus.latestSha256 = manifest.sha256;
  gStatus.latestUrl = manifest.url;
  gStatus.latestNotes = manifest.notes;
  gStatus.latestBuiltAt = manifest.builtAt;
  gStatus.latestSize = manifest.size;
  gStatus.updateAvailable = (manifest.version != FirmwareInfo::VERSION);
  gStatus.stage = "downloading";
  gStatus.progress = 0;
  gStatus.error = "";
  unlockState();

  Serial.printf("[GH-OTA] Installing %s (%u bytes)...\n",
                manifest.version.c_str(),
                static_cast<unsigned>(manifest.size));
  Serial.flush();

  // Stop RGB LCD DMA and persist dial state before erasing flash
  lockState();
  gDisplayStopped = true;
  unlockState();
  BoardCrowPanel::stopForOta();
  Servo42C::savePositionNow();

  bool updateStarted = false;
  bool shaInit = false;
  bool installOk = false;
  String finalErr;
  FirmwareStreamCtx streamCtx;
  streamCtx.expectedSize = manifest.size;

  mbedtls_sha256_init(&streamCtx.shaCtx);
  shaInit = (mbedtls_sha256_starts(&streamCtx.shaCtx, 0) == 0);

  if (!shaInit) {
    finalErr = "sha256_init_failed";
  } else if (!Update.begin(manifest.size, U_FLASH)) {
    finalErr = Update.errorString();
    if (finalErr.isEmpty()) {
      finalErr = "update_begin_failed";
    }
  } else {
    updateStarted = true;

    esp_http_client_config_t cfg = {};
    cfg.url = manifest.url.c_str();
    cfg.method = HTTP_METHOD_GET;
    cfg.timeout_ms = 25000;
    cfg.buffer_size = 4096;
    cfg.buffer_size_tx = 1024;
    cfg.max_redirection_count = 6;
    cfg.keep_alive_enable = false;
    cfg.user_agent = "GrindControl-OTA";
    cfg.crt_bundle_attach = esp_crt_bundle_attach;
    cfg.event_handler = firmwareEventHandler;
    cfg.user_data = &streamCtx;

    esp_http_client_handle_t client = esp_http_client_init(&cfg);
    if (client == nullptr) {
      finalErr = "http_init_failed";
    } else {
      const esp_err_t performErr = esp_http_client_perform(client);
      const int httpCode = esp_http_client_get_status_code(client);
      esp_http_client_cleanup(client);

      lockState();
      gStatus.stage = "verifying";
      gStatus.progress = 99;
      unlockState();

      if (!streamCtx.error.isEmpty()) {
        finalErr = streamCtx.error;
      } else if (performErr != ESP_OK) {
        Serial.printf("[GH-OTA] Download failed: %s\n", esp_err_to_name(performErr));
        finalErr = "download_failed";
      } else if (httpCode != 200) {
        finalErr = "http_" + String(httpCode);
      } else if (streamCtx.bytesWritten < MIN_FIRMWARE_BYTES || streamCtx.bytesWritten != manifest.size) {
        finalErr = "size_mismatch";
      } else {
        uint8_t digest[32] = {0};
        if (mbedtls_sha256_finish(&streamCtx.shaCtx, digest) != 0) {
          finalErr = "sha256_finish_failed";
        } else {
          char hexBuf[65] = {0};
          for (size_t i = 0; i < 32; ++i) {
            snprintf(hexBuf + (i * 2), 3, "%02x", digest[i]);
          }
          if (!manifest.sha256.equalsIgnoreCase(hexBuf)) {
            Serial.printf("[GH-OTA] SHA-256 mismatch: got=%s expected=%s\n",
                          hexBuf, manifest.sha256.c_str());
            finalErr = "sha256_mismatch";
          } else if (!Update.end(true)) {
            finalErr = Update.errorString();
            if (finalErr.isEmpty()) {
              finalErr = "update_end_failed";
            }
          } else {
            installOk = true;
          }
        }
      }
    }
  }

  mbedtls_sha256_free(&streamCtx.shaCtx);

  if (!installOk && updateStarted) {
    Update.abort();
  }

  lockState();
  if (installOk) {
    gStatus.progress = 100;
    gStatus.stage = "rebooting";
    gStatus.error = "";
    Serial.printf("[GH-OTA] Verified & installed (%u bytes). Rebooting...\n",
                  static_cast<unsigned>(streamCtx.bytesWritten));
  } else {
    gStatus.stage = "error";
    gStatus.error = finalErr.isEmpty() ? String("update_failed") : finalErr;
    Serial.printf("[GH-OTA] Install failed: %s -> rebooting to restore display\n",
                  gStatus.error.c_str());
  }
  gStatus.installing = false;
  unlockState();

  // Give Web-UI polling time to read "rebooting" or the error before ESP restarts
  vTaskDelay(pdMS_TO_TICKS(1500));
  ESP.restart();
}

} // namespace

namespace GithubOta {

bool sanitizeRepo(const String &raw, String &out) {
  String s = raw;
  s.trim();
  if (s.startsWith("https://github.com/")) {
    s = s.substring(19);
  } else if (s.startsWith("http://github.com/")) {
    s = s.substring(18);
  }
  while (s.endsWith("/")) {
    s.remove(s.length() - 1);
  }
  if (s.endsWith(".git")) {
    s.remove(s.length() - 4);
  }
  while (s.endsWith("/")) {
    s.remove(s.length() - 1);
  }
  if (s.length() < 3U || s.length() > 80U || s.indexOf("..") >= 0) {
    return false;
  }

  const int slash = s.indexOf('/');
  if (slash <= 0 || slash >= static_cast<int>(s.length()) - 1) {
    return false;
  }
  if (s.indexOf('/', slash + 1) >= 0) {
    return false;
  }

  for (size_t i = 0; i < s.length(); ++i) {
    if (static_cast<int>(i) == slash) {
      continue;
    }
    if (!isValidRepoChar(s.charAt(i))) {
      return false;
    }
  }
  out = s;
  return true;
}

bool isTrustedDownloadUrl(const String &url) {
  if (url.isEmpty() || url.length() > 512U) {
    return false;
  }
  for (size_t i = 0; i < url.length(); ++i) {
    const char c = url.charAt(i);
    if (c <= ' ' || c == '"' || c == '\'') {
      return false;
    }
  }
  return url.startsWith("https://github.com/") ||
         url.startsWith("https://objects.githubusercontent.com/") ||
         url.startsWith("https://release-assets.githubusercontent.com/");
}

void begin() {
  if (gMutex == nullptr) {
    gMutex = xSemaphoreCreateMutex();
  }

  String ch = FirmwareInfo::DEFAULT_OTA_CHANNEL;
  String repo = FirmwareInfo::DEFAULT_GITHUB_REPO;
  if (gOtaPrefs.begin("cf64v-net", true)) {
    const String savedCh = gOtaPrefs.getString("ota_ch", "");
    const String savedRepo = gOtaPrefs.getString("ota_repo", "");
    gOtaPrefs.end();
    if (savedCh == "stable" || savedCh == "nightly") {
      ch = savedCh;
    }
    String cleanRepo;
    if (sanitizeRepo(savedRepo, cleanRepo)) {
      repo = cleanRepo;
    }
  }

  lockState();
  gStatus = Status();
  gStatus.channel = ch;
  gStatus.repo = repo;
  gStatus.stage = "idle";
  unlockState();
}

Status getStatus() {
  lockState();
  Status copy = gStatus;
  unlockState();
  return copy;
}

bool isInstalling() {
  lockState();
  const bool val = gStatus.installing;
  unlockState();
  return val;
}

bool isChecking() {
  lockState();
  const bool val = gStatus.checking;
  unlockState();
  return val;
}

bool isHardwareFrozen() {
  lockState();
  const bool val = gStatus.installing || gDisplayStopped;
  unlockState();
  return val;
}

uint8_t getProgress() {
  lockState();
  const uint8_t pct = gStatus.progress;
  unlockState();
  return pct;
}

bool setConfig(const String &channel, const String &repo, String *errOut) {
  lockState();
  const bool busy = gStatus.checking || gStatus.installing;
  String nextCh = gStatus.channel;
  String nextRepo = gStatus.repo;
  unlockState();

  if (busy) {
    if (errOut != nullptr) *errOut = "ota_busy";
    return false;
  }

  String ch = channel;
  ch.trim();
  ch.toLowerCase();
  if (!ch.isEmpty()) {
    if (ch != "stable" && ch != "nightly") {
      if (errOut != nullptr) *errOut = "invalid_channel";
      return false;
    }
    nextCh = ch;
  }

  String rp = repo;
  rp.trim();
  if (!rp.isEmpty()) {
    if (!sanitizeRepo(rp, nextRepo)) {
      if (errOut != nullptr) *errOut = "invalid_repo";
      return false;
    }
  }

  BoardCrowPanel::beginFlashWrite();
  if (gOtaPrefs.begin("cf64v-net", false)) {
    gOtaPrefs.putString("ota_ch", nextCh);
    gOtaPrefs.putString("ota_repo", nextRepo);
    gOtaPrefs.end();
  }
  BoardCrowPanel::endFlashWrite();

  lockState();
  gStatus.channel = nextCh;
  gStatus.repo = nextRepo;
  gStatus.checked = false;
  gStatus.updateAvailable = false;
  gStatus.stage = "idle";
  gStatus.error = "";
  gStatus.progress = 0;
  gStatus.latestVersion = "";
  gStatus.latestTag = "";
  gStatus.latestSha256 = "";
  gStatus.latestUrl = "";
  gStatus.latestNotes = "";
  gStatus.latestBuiltAt = "";
  gStatus.latestSize = 0;
  unlockState();
  return true;
}

bool startCheck(String *errOut) {
  if (WiFi.status() != WL_CONNECTED) {
    if (errOut != nullptr) *errOut = "wifi_offline";
    return false;
  }

  lockState();
  if (gStatus.checking || gStatus.installing) {
    unlockState();
    if (errOut != nullptr) *errOut = "ota_busy";
    return false;
  }
  gStatus.checking = true;
  gStatus.stage = "checking";
  gStatus.error = "";
  gStatus.progress = 0;
  unlockState();

  const BaseType_t created = xTaskCreatePinnedToCore(
      checkTask, "gh_check", OTA_TASK_STACK_BYTES, nullptr, 1, nullptr, 0);
  if (created != pdPASS) {
    lockState();
    gStatus.checking = false;
    gStatus.stage = "error";
    gStatus.error = "task_create_failed";
    unlockState();
    if (errOut != nullptr) *errOut = "task_create_failed";
    return false;
  }
  return true;
}

bool startInstall(String *errOut) {
  if (WiFi.status() != WL_CONNECTED) {
    if (errOut != nullptr) *errOut = "wifi_offline";
    return false;
  }
  if (Servo42C::isMoving()) {
    if (errOut != nullptr) *errOut = "motor_moving";
    return false;
  }

  lockState();
  if (gStatus.checking || gStatus.installing) {
    unlockState();
    if (errOut != nullptr) *errOut = "ota_busy";
    return false;
  }
  gStatus.installing = true;
  gStatus.stage = "checking";
  gStatus.error = "";
  gStatus.progress = 0;
  unlockState();

  const BaseType_t created = xTaskCreatePinnedToCore(
      installTask, "gh_install", OTA_TASK_STACK_BYTES, nullptr, 1, nullptr, 0);
  if (created != pdPASS) {
    lockState();
    gStatus.installing = false;
    gStatus.stage = "error";
    gStatus.error = "task_create_failed";
    unlockState();
    if (errOut != nullptr) *errOut = "task_create_failed";
    return false;
  }
  return true;
}

} // namespace GithubOta
