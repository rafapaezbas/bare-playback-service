#include <android/api-level.h>
#include <android/native_activity.h>
#include <assert.h>
#include <bare.h>
#include <jni.h>
#include <js.h>
#include <stdlib.h>
#include <string.h>

// The activity of the Bare runtime, which bare-ndk's runtime exports. JavaScript runs on its
// main thread, which is attached to the Java VM.
extern ANativeActivity *bare_native_activity;

static const char *bare_playback__service = "to.holepunch.bare.playback.PlaybackService";

// The runtime fills in only the activity's env, clazz and assetManager, not its vm, so the VM
// is taken from the env it was set up with
static JavaVM *bare_playback__vm = nullptr;

static JNIEnv *
bare_playback__env() {
  int err;

  if (bare_playback__vm == nullptr) {
    err = bare_native_activity->env->GetJavaVM(&bare_playback__vm);
    assert(err == JNI_OK);
  }

  JNIEnv *env;
  err = bare_playback__vm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
  assert(err == JNI_OK);
  return env;
}

// A Java exception becomes a JavaScript error with its message, rather than aborting the app,
// as starting a foreground service from the background throws
static bool
bare_playback__rethrow(js_env_t *env, JNIEnv *jni) {
  jthrowable exception = jni->ExceptionOccurred();
  if (exception == nullptr) return false;
  jni->ExceptionClear();

  char message[512] = "Java exception";

  jclass throwable = jni->FindClass("java/lang/Throwable");
  jmethodID to_string = jni->GetMethodID(throwable, "toString", "()Ljava/lang/String;");
  auto text = static_cast<jstring>(jni->CallObjectMethod(exception, to_string));

  if (text != nullptr && !jni->ExceptionCheck()) {
    const char *chars = jni->GetStringUTFChars(text, nullptr);
    strncpy(message, chars, sizeof(message) - 1);
    message[sizeof(message) - 1] = '\0';
    jni->ReleaseStringUTFChars(text, chars);
  }

  jni->ExceptionClear();
  jni->DeleteLocalRef(throwable);
  jni->DeleteLocalRef(exception);

  js_throw_error(env, nullptr, message);
  return true;
}

// A JavaScript string as a new UTF-8 C string, empty for anything else. The caller frees it
static char *
bare_playback__string(js_env_t *env, js_value_t *value) {
  js_value_type_t type;
  int err = js_typeof(env, value, &type);
  assert(err == 0);

  size_t len = 0;
  if (type == js_string) {
    err = js_get_value_string_utf8(env, value, nullptr, 0, &len);
    assert(err == 0);
  }

  char *result = static_cast<char *>(calloc(len + 1, 1));
  if (len > 0) {
    err = js_get_value_string_utf8(env, value, reinterpret_cast<utf8_t *>(result), len + 1, nullptr);
    assert(err == 0);
  }

  return result;
}

// An intent for the service, by name: the class lives in the app's own class loader, which
// native code cannot search
static jobject
bare_playback__intent(JNIEnv *jni) {
  jobject context = bare_native_activity->clazz;

  jclass intent_class = jni->FindClass("android/content/Intent");
  jmethodID init = jni->GetMethodID(intent_class, "<init>", "()V");
  jobject intent = jni->NewObject(intent_class, init);

  jmethodID set_class_name = jni->GetMethodID(intent_class, "setClassName", "(Landroid/content/Context;Ljava/lang/String;)Landroid/content/Intent;");
  jstring name = jni->NewStringUTF(bare_playback__service);
  jobject same = jni->CallObjectMethod(intent, set_class_name, context, name);

  jni->DeleteLocalRef(same);
  jni->DeleteLocalRef(name);
  jni->DeleteLocalRef(intent_class);

  return intent;
}

static void
bare_playback__put(JNIEnv *jni, jobject intent, const char *key, const char *value) {
  jclass intent_class = jni->GetObjectClass(intent);
  jmethodID put_extra = jni->GetMethodID(intent_class, "putExtra", "(Ljava/lang/String;Ljava/lang/String;)Landroid/content/Intent;");

  jstring k = jni->NewStringUTF(key);
  jstring v = jni->NewStringUTF(value);
  jobject same = jni->CallObjectMethod(intent, put_extra, k, v);

  jni->DeleteLocalRef(same);
  jni->DeleteLocalRef(v);
  jni->DeleteLocalRef(k);
  jni->DeleteLocalRef(intent_class);
}

// start(title, text): starts the service, or shows another song in its notification
static js_value_t *
bare_playback_start(js_env_t *env, js_callback_info_t *info) {
  int err;

  size_t argc = 2;
  js_value_t *argv[2];
  err = js_get_callback_info(env, info, &argc, argv, nullptr, nullptr);
  assert(err == 0);

  char *title = argc > 0 ? bare_playback__string(env, argv[0]) : strdup("");
  char *text = argc > 1 ? bare_playback__string(env, argv[1]) : strdup("");

  JNIEnv *jni = bare_playback__env();
  jni->PushLocalFrame(16);

  jobject intent = bare_playback__intent(jni);
  bare_playback__put(jni, intent, "title", title);
  bare_playback__put(jni, intent, "text", text);

  free(title);
  free(text);

  jobject context = bare_native_activity->clazz;
  jclass context_class = jni->GetObjectClass(context);
  jmethodID start = jni->GetMethodID(context_class, "startForegroundService", "(Landroid/content/Intent;)Landroid/content/ComponentName;");
  jni->CallObjectMethod(context, start, intent);

  bare_playback__rethrow(env, jni);

  jni->PopLocalFrame(nullptr);
  return nullptr;
}

static js_value_t *
bare_playback_stop(js_env_t *env, js_callback_info_t *info) {
  JNIEnv *jni = bare_playback__env();
  jni->PushLocalFrame(16);

  jobject intent = bare_playback__intent(jni);

  jobject context = bare_native_activity->clazz;
  jclass context_class = jni->GetObjectClass(context);
  jmethodID stop = jni->GetMethodID(context_class, "stopService", "(Landroid/content/Intent;)Z");
  jni->CallBooleanMethod(context, stop, intent);

  bare_playback__rethrow(env, jni);

  jni->PopLocalFrame(nullptr);
  return nullptr;
}

// Since Android 13 the notification only shows once the user allows it. The service runs
// either way; without it the song is only listed in the shade's active apps
static js_value_t *
bare_playback_request_notifications(js_env_t *env, js_callback_info_t *info) {
  int err;

  bool asked = false;

  if (android_get_device_api_level() >= 33) {
    JNIEnv *jni = bare_playback__env();
    jni->PushLocalFrame(16);

    jobject activity = bare_native_activity->clazz;
    jclass activity_class = jni->GetObjectClass(activity);
    jstring permission = jni->NewStringUTF("android.permission.POST_NOTIFICATIONS");

    jmethodID check = jni->GetMethodID(activity_class, "checkSelfPermission", "(Ljava/lang/String;)I");
    jint granted = jni->CallIntMethod(activity, check, permission);

    if (granted != 0) {
      jclass string_class = jni->FindClass("java/lang/String");
      jobjectArray permissions = jni->NewObjectArray(1, string_class, permission);

      jmethodID request = jni->GetMethodID(activity_class, "requestPermissions", "([Ljava/lang/String;I)V");
      jni->CallVoidMethod(activity, request, permissions, 1);
      asked = true;
    }

    bool threw = bare_playback__rethrow(env, jni);

    jni->PopLocalFrame(nullptr);
    if (threw) return nullptr;
  }

  js_value_t *result;
  err = js_get_boolean(env, asked, &result);
  assert(err == 0);

  return result;
}

static js_value_t *
bare_playback_exports(js_env_t *env, js_value_t *exports) {
  int err;

#define V(name, fn) \
  { \
    js_value_t *val; \
    err = js_create_function(env, name, -1, fn, nullptr, &val); \
    assert(err == 0); \
    err = js_set_named_property(env, exports, name, val); \
    assert(err == 0); \
  }

  V("start", bare_playback_start)
  V("stop", bare_playback_stop)
  V("requestNotifications", bare_playback_request_notifications)

#undef V

  return exports;
}

BARE_MODULE(bare_playback_service, bare_playback_exports)
