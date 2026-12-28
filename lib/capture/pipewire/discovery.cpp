// Private PipeWire discovery implementation. The coordinator must agree the
// shared API before other modules consume this translation unit.
#include "beatglass/capture/detail/pipewire_discovery.hpp"
#include <pipewire/extensions/metadata.h>
#include <pipewire/pipewire.h>
#include <spa/utils/result.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace beatglass::pipewire {
namespace {
std::mutex& runtime_mutex() {
  static std::mutex mutex;
  return mutex;
}

std::size_t& runtime_refcount() {
  static std::size_t count = 0;
  return count;
}

std::uint32_t parse_positive_u32(const char* text, std::uint32_t fallback,
                                 std::uint32_t min_val, std::uint32_t max_val) noexcept {
  if (!text || !*text) return fallback;
  char* end = nullptr;
  const unsigned long parsed = std::strtoul(text, &end, 10);
  if (!end || *end != '\0' || parsed < min_val || parsed > max_val) return fallback;
  return static_cast<std::uint32_t>(parsed);
}
} // namespace

namespace detail {
void acquire_runtime() noexcept {
  std::lock_guard<std::mutex> lock(runtime_mutex());
  if (runtime_refcount()++ == 0) {
    pw_init(nullptr, nullptr);
  }
}

void release_runtime() noexcept {
  std::lock_guard<std::mutex> lock(runtime_mutex());
  if (runtime_refcount() > 0 && --runtime_refcount() == 0) {
    pw_deinit();
  }
}
} // namespace detail

std::optional<std::string> parse_default_sink_metadata(const char* value) {
  if (!value || !*value) return std::nullopt;
  const std::string text(value);
  const auto key_pos = text.find("\"name\"");
  if (key_pos == std::string::npos) return std::nullopt;
  const auto colon_pos = text.find(':', key_pos + 6);
  if (colon_pos == std::string::npos) return std::nullopt;
  const auto open_quote = text.find('"', colon_pos + 1);
  if (open_quote == std::string::npos) return std::nullopt;
  std::string result;
  bool escaped = false;
  for (std::size_t i = open_quote + 1; i < text.size(); ++i) {
    const char ch = text[i];
    if (escaped) {
      result.push_back(ch);
      escaped = false;
      continue;
    }
    if (ch == '\\') {
      escaped = true;
      continue;
    }
    if (ch == '"') {
      if (result.empty() || result.find_first_not_of(" \t\r\n") == std::string::npos) {
        return std::nullopt;
      }
      return result;
    }
    result.push_back(ch);
  }
  return std::nullopt;
}

const Sink* find_reidentified_sink(const std::vector<Sink>& sinks,
                                   const std::string& last_serial,
                                   const std::string& last_name) noexcept {
  if (!last_serial.empty()) {
    for (const auto& sink : sinks) {
      if (sink.serial == last_serial) return &sink;
    }
  }
  if (!last_name.empty()) {
    const Sink* matched = nullptr;
    for (const auto& sink : sinks) {
      if (sink.name == last_name) {
        if (matched != nullptr) return nullptr;
        matched = &sink;
      }
    }
    return matched;
  }
  return nullptr;
}

void RegistrySnapshot::add(std::uint32_t id, const char* type, const char* cls, const char* serial,
                           const char* name, const char* desc,
                           const char* rate, const char* channels) {
  constexpr std::size_t max_identity_length = 4096;
  if (!type || std::strcmp(type, PW_TYPE_INTERFACE_Node) || !cls || std::strcmp(cls, "Audio/Sink") ||
      !serial || !*serial || std::string(serial).find('\0') != std::string::npos ||
      std::string(serial).size() > max_identity_length || std::string(serial).find_first_not_of(" \t\r\n") == std::string::npos ||
      !name || !*name || std::string(name).find('\0') != std::string::npos ||
      std::string(name).size() > max_identity_length || std::string(name).find_first_not_of(" \t\r\n") == std::string::npos) return;
  const std::string description = desc && *desc ? desc : "";
  Sink sink;
  sink.serial = serial;
  sink.name = name;
  sink.description = (description.size() > max_identity_length || description.find('\0') != std::string::npos ||
                      description.find_first_not_of(" \t\r\n") == std::string::npos) ? name : description;
  sink.sample_rate = parse_positive_u32(rate, 48000, 8000, 384000);
  sink.channels = parse_positive_u32(channels, 2, 1, 32);
  nodes_[id] = std::move(sink);
}

void RegistrySnapshot::remove(std::uint32_t id) { nodes_.erase(id); }

void RegistrySnapshot::set_default_sink_name(std::string name) {
  default_sink_name_ = std::move(name);
}

std::vector<Sink> RegistrySnapshot::sinks() const {
  std::map<std::string, Sink> latest;
  for (const auto& [id, sink] : nodes_) latest[sink.serial] = sink;
  std::vector<Sink> result;
  result.reserve(latest.size());
  for (auto& [serial, sink] : latest) {
    sink.is_default = !default_sink_name_.empty() && sink.name == default_sink_name_;
    result.push_back(sink);
  }
  std::sort(result.begin(), result.end(), [](const Sink& a, const Sink& b) {
    return a.serial == b.serial ? a.name < b.name : a.serial < b.serial;
  });
  return result;
}

struct RegistryState {
  Discovery result;
  RegistrySnapshot nodes;
  pw_registry* registry{};
  pw_core* core{};
  pw_metadata* metadata{};
  spa_hook metadata_hook{};
  bool metadata_bound = false;
  bool configured_default_only = true;
  bool done = false;
  int sequence = -1;
};

static int metadata_property(void* data, uint32_t, const char* key, const char*, const char* value) {
  auto& state = *static_cast<RegistryState*>(data);
  if (!key) return 0;
  if (std::strcmp(key, "default.audio.sink") == 0) {
    if (auto parsed = parse_default_sink_metadata(value)) {
      state.nodes.set_default_sink_name(std::move(*parsed));
      state.configured_default_only = false;
    }
  } else if (std::strcmp(key, "default.configured.audio.sink") == 0 && state.configured_default_only) {
    if (auto parsed = parse_default_sink_metadata(value)) {
      state.nodes.set_default_sink_name(std::move(*parsed));
    }
  }
  return 0;
}

static const pw_metadata_events kMetadataEvents = {
    PW_VERSION_METADATA_EVENTS,
    metadata_property,
};

static void global(void* data, uint32_t id, uint32_t, const char* type, uint32_t version, const spa_dict* props) {
  if (!props || !type) return;
  auto& state = *static_cast<RegistryState*>(data);
  if (std::strcmp(type, PW_TYPE_INTERFACE_Node) == 0) {
    const char* rate = spa_dict_lookup(props, "audio.rate");
    if (!rate) rate = spa_dict_lookup(props, "node.rate");
    const char* channels = spa_dict_lookup(props, "audio.channels");
    state.nodes.add(id, type, spa_dict_lookup(props, PW_KEY_MEDIA_CLASS),
                    spa_dict_lookup(props, PW_KEY_OBJECT_SERIAL),
                    spa_dict_lookup(props, PW_KEY_NODE_NAME),
                    spa_dict_lookup(props, PW_KEY_NODE_DESCRIPTION),
                    rate, channels);
  } else if (!state.metadata_bound && std::strcmp(type, PW_TYPE_INTERFACE_Metadata) == 0) {
    const char* meta_name = spa_dict_lookup(props, "metadata.name");
    if (meta_name && std::strcmp(meta_name, "default") == 0 && state.registry && state.core) {
      state.metadata = static_cast<pw_metadata*>(
          pw_registry_bind(state.registry, id, type, std::min<uint32_t>(version, PW_VERSION_METADATA), 0));
      if (state.metadata) {
        pw_metadata_add_listener(state.metadata, &state.metadata_hook, &kMetadataEvents, &state);
        state.metadata_bound = true;
        // Re-sync so the metadata properties arrive before the barrier completes.
        const int next_seq = pw_core_sync(state.core, PW_ID_CORE, 0);
        if (next_seq >= 0) state.sequence = next_seq;
      }
    }
  }
}

static void global_remove(void* data, uint32_t id) {
  static_cast<RegistryState*>(data)->nodes.remove(id);
}

static void done(void* data, uint32_t id, int seq) {
  auto& state = *static_cast<RegistryState*>(data);
  if (id == PW_ID_CORE && seq == state.sequence) state.done = true;
}

static void error(void* data, uint32_t, int, int res, const char* message) {
  auto& state = *static_cast<RegistryState*>(data);
  state.result.error_code = res;
  state.result.error = message ? message : spa_strerror(res);
}

// Runs on a control thread only. A sync barrier gives a consistent initial
// registry view; timeout and daemon errors never masquerade as an empty list.
Discovery discover_sinks(std::chrono::milliseconds timeout) {
  if (timeout <= std::chrono::milliseconds::zero()) return {{}, -EINVAL, "PipeWire discovery timeout must be positive"};
  if (timeout.count() > std::numeric_limits<int>::max()) return {{}, -EINVAL, "PipeWire discovery timeout is too large"};
  RegistryState state;
  struct PwShutdown {
    PwShutdown() noexcept { detail::acquire_runtime(); }
    ~PwShutdown() noexcept { detail::release_runtime(); }
  } pw_shutdown;
  auto* loop = pw_loop_new(nullptr);
  if (!loop) return {{}, -ENOMEM, "Could not create PipeWire loop"};
  auto* context = pw_context_new(loop, nullptr, 0);
  if (!context) { pw_loop_destroy(loop); return {{}, -ENOMEM, "Could not create PipeWire context"}; }
  auto* core = pw_context_connect(context, nullptr, 0);
  if (!core) { pw_context_destroy(context); pw_loop_destroy(loop); return {{}, -ECONNREFUSED, "Could not connect to PipeWire"}; }
  auto* registry = pw_core_get_registry(core, PW_VERSION_REGISTRY, 0);
  if (!registry) { pw_core_disconnect(core); pw_context_destroy(context); pw_loop_destroy(loop); return {{}, -ENODEV, "Could not get PipeWire registry"}; }
  state.registry = registry;
  state.core = core;
  spa_hook core_hook{}, registry_hook{};
  pw_core_events core_events{};
  core_events.version = PW_VERSION_CORE_EVENTS;
  core_events.done = done;
  core_events.error = error;
  pw_registry_events registry_events{};
  registry_events.version = PW_VERSION_REGISTRY_EVENTS;
  registry_events.global = global;
  registry_events.global_remove = global_remove;
  pw_core_add_listener(core, &core_hook, &core_events, &state);
  pw_registry_add_listener(registry, &registry_hook, &registry_events, &state);
  state.sequence = pw_core_sync(core, PW_ID_CORE, 0);
  if (state.sequence < 0) state.result.error = "Could not request PipeWire registry sync";
  const auto deadline = std::chrono::steady_clock::now() + timeout;
  pw_loop_enter(loop);
  while (!state.done && state.result.error.empty()) {
    const auto now = std::chrono::steady_clock::now();
    if (now >= deadline) { state.result.error_code = -ETIMEDOUT; state.result.error = "PipeWire registry discovery timed out"; break; }
    const auto wait = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - now).count();
    const int rc = pw_loop_iterate(loop, static_cast<int>(wait > 100 ? 100 : wait + 1));
    if (rc < 0 && rc != -EINTR) state.result.error = spa_strerror(rc);
  }
  pw_loop_leave(loop);
  if (state.metadata_bound && state.metadata) {
    spa_hook_remove(&state.metadata_hook);
    pw_proxy_destroy(reinterpret_cast<pw_proxy*>(state.metadata));
    state.metadata = nullptr;
  }
  spa_hook_remove(&registry_hook);
  spa_hook_remove(&core_hook);
  pw_proxy_destroy(reinterpret_cast<pw_proxy*>(registry));
  pw_core_disconnect(core);
  pw_context_destroy(context);
  pw_loop_destroy(loop);
  if (state.result.error.empty())
    state.result.sinks = state.nodes.sinks();
  return state.result;
}

struct RegistryWatcher::Impl {
  pw_thread_loop* loop{};
  pw_context* context{};
  pw_core* core{};
  pw_registry* registry{};
  pw_metadata* metadata{};
  spa_hook registry_hook{};
  spa_hook metadata_hook{};
  bool loop_started{false};
  bool runtime_acquired{false};
  std::atomic<bool> running{false};
  std::function<void()> on_change;

  static int on_metadata(void* data, uint32_t, const char* key, const char*, const char*) {
    auto& self = *static_cast<Impl*>(data);
    if (!self.running.load(std::memory_order_acquire) || !key) return 0;
    if (std::strcmp(key, "default.audio.sink") == 0 ||
        std::strcmp(key, "default.configured.audio.sink") == 0) {
      if (self.on_change) self.on_change();
    }
    return 0;
  }

  static void on_global(void* data, uint32_t id, uint32_t, const char* type, uint32_t version, const spa_dict* props) {
    auto& self = *static_cast<Impl*>(data);
    if (!self.running.load(std::memory_order_acquire) || !type || !props) return;
    if (std::strcmp(type, PW_TYPE_INTERFACE_Node) == 0) {
      const char* media_class = spa_dict_lookup(props, PW_KEY_MEDIA_CLASS);
      if (media_class && std::strcmp(media_class, "Audio/Sink") == 0) {
        if (self.on_change) self.on_change();
      }
    } else if (!self.metadata && std::strcmp(type, PW_TYPE_INTERFACE_Metadata) == 0) {
      const char* meta_name = spa_dict_lookup(props, "metadata.name");
      if (meta_name && std::strcmp(meta_name, "default") == 0 && self.registry) {
        static const pw_metadata_events kEvents = {PW_VERSION_METADATA_EVENTS, on_metadata};
        self.metadata = static_cast<pw_metadata*>(
            pw_registry_bind(self.registry, id, type, std::min<uint32_t>(version, PW_VERSION_METADATA), 0));
        if (self.metadata) {
          pw_metadata_add_listener(self.metadata, &self.metadata_hook, &kEvents, &self);
        }
      }
    }
  }

  static void on_global_remove(void* data, uint32_t) {
    auto& self = *static_cast<Impl*>(data);
    if (self.running.load(std::memory_order_acquire) && self.on_change) self.on_change();
  }

  void stop() noexcept {
    running.store(false, std::memory_order_release);
    if (loop && loop_started) pw_thread_loop_lock(loop);
    if (metadata) {
      spa_hook_remove(&metadata_hook);
      pw_proxy_destroy(reinterpret_cast<pw_proxy*>(metadata));
      metadata = nullptr;
    }
    if (registry) {
      spa_hook_remove(&registry_hook);
      pw_proxy_destroy(reinterpret_cast<pw_proxy*>(registry));
      registry = nullptr;
    }
    if (loop && loop_started) pw_thread_loop_unlock(loop);
    if (loop && loop_started) {
      pw_thread_loop_stop(loop);
      loop_started = false;
    }
    if (core) { pw_core_disconnect(core); core = nullptr; }
    if (context) { pw_context_destroy(context); context = nullptr; }
    if (loop) { pw_thread_loop_destroy(loop); loop = nullptr; }
    on_change = {};
    if (runtime_acquired) {
      detail::release_runtime();
      runtime_acquired = false;
    }
  }
};

RegistryWatcher::RegistryWatcher() : impl_(std::make_unique<Impl>()) {}
RegistryWatcher::~RegistryWatcher() { stop(); }

bool RegistryWatcher::start(std::function<void()> on_change) {
  stop();
  detail::acquire_runtime();
  impl_->runtime_acquired = true;
  impl_->on_change = std::move(on_change);
  impl_->loop = pw_thread_loop_new("beatglass-pw-watch", nullptr);
  if (!impl_->loop) { stop(); return false; }
  impl_->context = pw_context_new(pw_thread_loop_get_loop(impl_->loop), nullptr, 0);
  if (!impl_->context) { stop(); return false; }
  impl_->core = pw_context_connect(impl_->context, nullptr, 0);
  if (!impl_->core) { stop(); return false; }
  impl_->registry = pw_core_get_registry(impl_->core, PW_VERSION_REGISTRY, 0);
  if (!impl_->registry) { stop(); return false; }
  static const pw_registry_events kRegistryEvents = {
      PW_VERSION_REGISTRY_EVENTS,
      Impl::on_global,
      Impl::on_global_remove,
  };
  impl_->running.store(true, std::memory_order_release);
  pw_registry_add_listener(impl_->registry, &impl_->registry_hook, &kRegistryEvents, impl_.get());
  if (pw_thread_loop_start(impl_->loop) < 0) {
    stop();
    return false;
  }
  impl_->loop_started = true;
  return true;
}

void RegistryWatcher::stop() noexcept {
  if (impl_) impl_->stop();
}

bool RegistryWatcher::running() const noexcept {
  return impl_ && impl_->running.load(std::memory_order_acquire);
}
} // namespace beatglass::pipewire
